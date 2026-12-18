// rlc_core.c — nucleo de Camara: tomas, blends, trauma y handheld.
// Sin raylib, sin malloc, determinista (ruido de tablas de seno).
// Fusion en docs/MOTOR.md (Cinemachine/Unreal x Resident Evil/tablas de la epoca).

#include "rlc.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#ifndef RLC_DISABLED

static const RLC_Env *rlc_env_defecto(void);   // v0.3.0: Init aplica el entorno por defecto
static void rlc_copy_shot(const RLC_Shot *s, float *pos, float *tgt, float *fov,
                          float *zoom, float *rot);
static void rlc_copy_off(const RLC_Shot *s, float *ox, float *oy);

static RLC_Shot S[RLC_MAX_SHOTS];
static int S_n;
static int S_active, S_prev;
static float S_blendT, S_blendDur;      // blendT crece hasta blendDur
static int   S_blending;
static float S_trauma;
static float S_shakeDecay, S_shakeMaxOff, S_shakeMaxRot;
static float S_time;
static RLC_Env S_env;                 // v0.3.0: entorno (niebla/cielo/tonemap)
// transformada final
static float F_pos[3], F_target[3], F_fov, F_zoom, F_rotDeg;
static float F_offX, F_offY;
// v0.4.0: follow 3D + stacking
static int   S_followId;
static float S_followT[3], S_followSpeed;
static RLC_StackEntry S_stack[RLC_MAX_STACK];
static int   S_stackN;

// ruido determinista de tablas de seno (la epoca): [-1, 1], coste ~0
static float rlc_noise(float t)
{
    return 0.55f * sinf(t * 1.7f + 1.3f)
         + 0.35f * sinf(t * 2.9f + 0.6f)
         + 0.10f * sinf(t * 4.3f + 2.1f);
}

static float rlc_smooth(float t)   // smoothstep de la época (sin dependencias)
{
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

void RLC_Init(void)
{
    memset(S, 0, sizeof S);
    S_n = 0;
    S_active = S_prev = -1;
    S_blendT = S_blendDur = 0.0f;
    S_blending = 0;
    S_trauma = 0.0f;
    S_env = *rlc_env_defecto();
    S_shakeDecay = 1.0f;
    S_shakeMaxOff = 10.0f;
    S_shakeMaxRot = 2.0f;
    S_time = 0.0f;
    S_followId = -1;
    S_followT[0] = S_followT[1] = S_followT[2] = 0.0f;
    S_followSpeed = 0.0f;
    S_stackN = 0;
    memset(F_pos, 0, sizeof F_pos);
    memset(F_target, 0, sizeof F_target);
    F_fov = 60.0f;
    F_zoom = 1.0f;
    F_rotDeg = 0.0f;
}

void RLC_Shutdown(void) { RLC_Init(); }

static RLC_Shot *rlc_at(int id)
{
    if (id < 0 || id >= S_n) return NULL;
    return &S[id];
}

int RLC_AddShot2D(const char *name, float x, float y, float zoom, float rotDeg)
{
    if (S_n >= RLC_MAX_SHOTS) return -1;
    RLC_Shot *s = &S[S_n];
    memset(s, 0, sizeof *s);
    snprintf(s->name, sizeof s->name, "%s", name ? name : "");
    s->dim = RLC_DIM_2D;
    s->pos[0] = x; s->pos[1] = y;
    s->zoom = zoom > 0.0f ? zoom : 1.0f;
    s->rotDeg = rotDeg;
    s->present = 1;
    return S_n++;
}

int RLC_AddShot3D(const char *name, const float pos[3], const float target[3], float fov)
{
    if (S_n >= RLC_MAX_SHOTS) return -1;
    RLC_Shot *s = &S[S_n];
    memset(s, 0, sizeof *s);
    snprintf(s->name, sizeof s->name, "%s", name ? name : "");
    s->dim = RLC_DIM_3D;
    s->pos[0] = pos[0]; s->pos[1] = pos[1]; s->pos[2] = pos[2];
    s->target[0] = target[0]; s->target[1] = target[1]; s->target[2] = target[2];
    s->fov = fov;
    s->zoom = 1.0f;
    s->present = 1;
    return S_n++;
}

void RLC_MoveShot(int id, float x, float y, float z)
{
    RLC_Shot *s = rlc_at(id);
    if (!s) return;
    s->pos[0] = x; s->pos[1] = y; s->pos[2] = z;
}

void RLC_SetHandheld(int id, float amp, float freq)
{
    RLC_Shot *s = rlc_at(id);
    if (!s) return;
    s->hhAmp = amp > 0.0f ? amp : 0.0f;
    s->hhFreq = freq > 0.0f ? freq : 1.0f;
}

void RLC_Handheld(int id, int on)
{
    RLC_Shot *s = rlc_at(id);
    if (!s) return;
    s->hhAmp = on ? (s->hhAmp > 0.0f ? s->hhAmp : 1.0f) : 0.0f;
}

void RLC_Go(int id, float blendSeconds)
{
    RLC_Shot *s = rlc_at(id);
    if (!s || id == S_active) return;
    if (S_active < 0 || blendSeconds <= 0.0f) {
        S_active = id;                 // corte seco (Resident Evil)
        S_blending = 0;
        // publicar YA: Get2D/Get3D deben ser validos antes del primer Tick
        rlc_copy_shot(s, F_pos, F_target, &F_fov, &F_zoom, &F_rotDeg);
        rlc_copy_off(s, &F_offX, &F_offY);
        return;
    }
    S_prev = S_active;                 // blend Cinemachine
    S_active = id;
    S_blendDur = blendSeconds;
    S_blendT = 0.0f;
    S_blending = 1;
    // el blend arranca en la toma previa: publicar su transformada para
    // que una consulta antes del primer Tick no vea basura de la anterior
    RLC_Shot *p = rlc_at(S_prev);
    if (p) {
        rlc_copy_shot(p, F_pos, F_target, &F_fov, &F_zoom, &F_rotDeg);
        rlc_copy_off(p, &F_offX, &F_offY);
    }
}

void RLC_Trauma(float amount)
{
    S_trauma += amount;
    if (S_trauma < 0.0f) S_trauma = 0.0f;
    if (S_trauma > 1.0f) S_trauma = 1.0f;
}

void RLC_SetShake(float decayPerSec, float maxOffset, float maxRotDeg)
{
    S_shakeDecay = decayPerSec > 0.0f ? decayPerSec : 1.0f;
    S_shakeMaxOff = maxOffset > 0.0f ? maxOffset : 0.0f;
    S_shakeMaxRot = maxRotDeg > 0.0f ? maxRotDeg : 0.0f;
}

static void rlc_copy_shot(const RLC_Shot *s, float *pos, float *tgt, float *fov,
                          float *zoom, float *rot)
{
    pos[0] = s->pos[0]; pos[1] = s->pos[1]; pos[2] = s->pos[2];
    tgt[0] = s->target[0]; tgt[1] = s->target[1]; tgt[2] = s->target[2];
    *fov = s->dim == RLC_DIM_3D ? s->fov : 0.0f;
    *zoom = s->zoom;
    *rot = s->rotDeg;
}

static void rlc_copy_off(const RLC_Shot *s, float *ox, float *oy)
{
    *ox = s->offX;
    *oy = s->offY;
}

void RLC_Tick(float dt)
{
    if (dt < 0.0f) dt = 0.0f;
    S_time += dt;

    // v0.4.0: follow 3D exponencial sobre la POSICION de la toma activa
    // (S3/G4, estilo Cinemachine Body): corre ANTES del blend/shake, y
    // no-op en shots 2D (RLC_DIM_3D check). id -1 = follow apagado.
    if (S_followId >= 0 && S_followId == S_active) {
        RLC_Shot *fa = rlc_at(S_active);
        if (fa && fa->dim == RLC_DIM_3D && S_followSpeed > 0.0f) {
            float k = 1.0f - expf(-S_followSpeed * dt);
            for (int i = 0; i < 3; i++) {
                fa->pos[i] += (S_followT[i] - fa->pos[i]) * k;
                if (fabsf(S_followT[i] - fa->pos[i]) < 1e-6f)
                    fa->pos[i] = S_followT[i];
            }
        }
    }

    // blend activo: interpola prev -> active con smoothstep
    float e = 1.0f;
    if (S_blending) {
        S_blendT += dt;
        if (S_blendT >= S_blendDur) { S_blending = 0; S_blendT = S_blendDur; }
        e = rlc_smooth(S_blendT / S_blendDur);
    }
    RLC_Shot *a = rlc_at(S_active);
    if (!a) return;
    rlc_copy_shot(a, F_pos, F_target, &F_fov, &F_zoom, &F_rotDeg);
    rlc_copy_off(a, &F_offX, &F_offY);
    if (S_blending) {
        RLC_Shot *p = rlc_at(S_prev);
        if (p) {
            float ppos[3], ptgt[3], pfov, pzoom, prot, pox, poy;
            rlc_copy_shot(p, ppos, ptgt, &pfov, &pzoom, &prot);
            rlc_copy_off(p, &pox, &poy);
            for (int i = 0; i < 3; i++) {
                F_pos[i] = ppos[i] + (F_pos[i] - ppos[i]) * e;
                F_target[i] = ptgt[i] + (F_target[i] - ptgt[i]) * e;
            }
            F_fov = pfov + (F_fov - pfov) * e;
            F_zoom = pzoom + (F_zoom - pzoom) * e;
            F_rotDeg = prot + (F_rotDeg - prot) * e;
            F_offX = pox + (F_offX - pox) * e;
            F_offY = poy + (F_offY - poy) * e;
        }
    }

    // shake por trauma^2 (Cinemachine): decae lineal con la tasa declarada
    if (S_trauma > 0.0f) {
        S_trauma -= dt * S_shakeDecay;
        if (S_trauma < 0.0f) S_trauma = 0.0f;
        float amp = S_shakeMaxOff * S_trauma * S_trauma;
        F_pos[0] += amp * rlc_noise(S_time * 11.0f);
        F_pos[1] += amp * rlc_noise(S_time * 13.0f + 5.0f);
        F_rotDeg += S_shakeMaxRot * S_trauma * S_trauma * rlc_noise(S_time * 9.0f + 2.0f);
        if (a->dim == RLC_DIM_3D) {
            F_pos[2] += amp * 0.5f * rlc_noise(S_time * 15.0f + 1.0f);
            F_target[0] += amp * 0.6f * rlc_noise(S_time * 8.0f + 3.0f);
        }
    }

    // handheld de la toma activa: ruido de tablas, determinista
    if (a->hhAmp > 0.0f) {
        float w = S_time * a->hhFreq;
        F_pos[0] += a->hhAmp * rlc_noise(w);
        F_pos[1] += a->hhAmp * 0.7f * rlc_noise(w + 7.0f);
        F_rotDeg += a->hhAmp * 0.25f * rlc_noise(w + 11.0f);
    }
}

void RLC_Get2D(float *x, float *y, float *zoom, float *rotDeg)
{
    if (x) *x = F_pos[0];
    if (y) *y = F_pos[1];
    if (zoom) *zoom = F_zoom;
    if (rotDeg) *rotDeg = F_rotDeg;
}

void RLC_Get3D(float pos[3], float target[3], float *fov)
{
    if (pos) { pos[0] = F_pos[0]; pos[1] = F_pos[1]; pos[2] = F_pos[2]; }
    if (target) { target[0] = F_target[0]; target[1] = F_target[1]; target[2] = F_target[2]; }
    if (fov) *fov = F_fov;
}

void RLC_SetFrustumOffset(int id, float offX, float offY)
{
    RLC_Shot *s = rlc_at(id);
    if (!s) return;
    if (offX > 1.0f) offX = 1.0f;
    if (offX < -1.0f) offX = -1.0f;
    if (offY > 1.0f) offY = 1.0f;
    if (offY < -1.0f) offY = -1.0f;
    s->offX = offX;
    s->offY = offY;
}

void RLC_Get3DExt(float pos[3], float target[3], float *fov, float *offX, float *offY)
{
    RLC_Get3D(pos, target, fov);
    if (offX) *offX = F_offX;
    if (offY) *offY = F_offY;
}

float RLC_TraumaLevel(void) { return S_trauma; }
int RLC_ActiveShot(void) { return S_active; }


// --- v0.4.0 (pase F0): follow 3D + frustum + stacking ------------------------

void RLC_Follow3D(int id, const float t[3], float speed)
{
    if (id < 0) { S_followId = -1; return; }
    RLC_Shot *s = rlc_at(id);
    if (!s || s->dim != RLC_DIM_3D) return;
    if (!(speed > 0.0f)) return;
    S_followId = id;
    S_followSpeed = speed;
    if (t) {
        S_followT[0] = t[0]; S_followT[1] = t[1]; S_followT[2] = t[2];
    } else {
        S_followT[0] = S_followT[1] = S_followT[2] = 0.0f;
    }
}

int RLC_Frustum(float out[6][4])
{
    if (!out) return 0;
    RLC_Shot *a = rlc_at(S_active);
    if (!a || a->dim != RLC_DIM_3D) return 0;
    float fx = F_target[0] - F_pos[0];
    float fy = F_target[1] - F_pos[1];
    float fz = F_target[2] - F_pos[2];
    float fl = sqrtf(fx * fx + fy * fy + fz * fz);
    if (fl < 1e-6f) return 0;
    fx /= fl; fy /= fl; fz /= fl;
    // right = forward x world-up, up = right x forward (lookAt de la época)
    float rx = fz, ry = 0.0f, rz = -fx;
    float rl = sqrtf(rx * rx + ry * ry + rz * rz);
    if (rl < 1e-6f) return 0;                 // mirando vertical puro
    rx /= rl; ry /= rl; rz /= rl;
    float ux = ry * fz - rz * fy;
    float uy = rz * fx - rx * fz;
    float uz = rx * fy - ry * fx;
    float fovr = F_fov * 3.14159265f / 180.0f;
    float hv = tanf(fovr * 0.5f);
    float hh = hv * 0.75f;                    // aspecto 4:3 (1280x960 lógico)
    // planos laterales: n = right ± hh*forward; arriba/abajo: up ± hv*forward
    // d = -n·pos (distancia firmada d = n·p + d, normalizada |n|=1)
    const float px = F_pos[0], py = F_pos[1], pz = F_pos[2];
    // izq: n = -(hh*f) - right  ... der: n = -(hh*f) + right
    float l = 1.0f / sqrtf(1.0f + hh * hh);
    out[0][0] = (-hh * fx - rx) * l; out[0][1] = (-hh * fy - ry) * l;
    out[0][2] = (-hh * fz - rz) * l;
    out[1][0] = (-hh * fx + rx) * l; out[1][1] = (-hh * fy + ry) * l;
    out[1][2] = (-hh * fz + rz) * l;
    float v = 1.0f / sqrtf(1.0f + hv * hv);
    out[2][0] = (-hv * fy - ux) * v; out[2][1] = (-hv * fy - uy) * v;
    out[2][2] = (-hv * fz - uz) * v;
    out[3][0] = (-hv * fy + ux) * v; out[3][1] = (-hv * fy + uy) * v;
    out[3][2] = (-hv * fz + uz) * v;
    // normalizar |n| de laterales (sqrt(hh^2+1) ya dividido l/v arriba? no:
    // laterales llevan l, arriba/abajo v) — falta el |up|=1 implicito, ok.
    // near/far: n = ±forward, d = -n·pos ∓ dist
    out[4][0] = fx; out[4][1] = fy; out[4][2] = fz;
    out[4][3] = -(fx * px + fy * py + fz * pz) - RLC_NEAR;
    out[5][0] = -fx; out[5][1] = -fy; out[5][2] = -fz;
    out[5][3] = (fx * px + fy * py + fz * pz) + RLC_FAR;
    for (int i = 0; i < 4; i++)
        out[i][3] = -(out[i][0] * px + out[i][1] * py + out[i][2] * pz);
    return 6;
}

int RLC_FrustumSphere(float x, float y, float z, float r)
{
    float fr[6][4];
    if (RLC_Frustum(fr) != 6) return 1;
    if (r < 0.0f) r = 0.0f;
    int inside = 1;
    for (int i = 0; i < 6; i++) {
        float d = fr[i][0] * x + fr[i][1] * y + fr[i][2] * z + fr[i][3];
        if (d < -r) return -1;
        if (d <= r) inside = 0;
    }
    return inside;
}

int RLC_StackPush(int id, int orden, unsigned char vx8, unsigned char vy8,
                  unsigned char vw8, unsigned char vh8)
{
    if (S_stackN >= RLC_MAX_STACK) return 0;
    if (!rlc_at(id)) return 0;
    if (vw8 == 0 || vh8 == 0) return 0;
    int i = S_stackN;
    // insercion estable: el nuevo entra DESPUES de los empates
    while (i > 0 && S_stack[i - 1].orden > orden) {
        S_stack[i] = S_stack[i - 1];
        i--;
    }
    S_stack[i].id = id;
    S_stack[i].orden = orden;
    S_stack[i].vx8 = vx8; S_stack[i].vy8 = vy8;
    S_stack[i].vw8 = vw8; S_stack[i].vh8 = vh8;
    S_stackN++;
    return 1;
}

int RLC_StackCount(void) { return S_stackN; }

int RLC_StackAt(int i, RLC_StackEntry *out)
{
    if (i < 0 || i >= S_stackN || !out) return 0;
    *out = S_stack[i];
    return 1;
}

void RLC_StackClear(void) { S_stackN = 0; }


// --- v0.3.0 (R4): órbita + entorno -------------------------------------------

static const RLC_Env *rlc_env_defecto(void)
{
    static RLC_Env d;
    static int init;
    if (!init) {
        memset(&d, 0, sizeof d);
        d.fogColor[0] = d.fogColor[1] = d.fogColor[2] = 0.6f;
        d.fogColor[3] = 1.0f;
        d.fogNear = 10.0f; d.fogFar = 100.0f;
        d.skyTop[0] = 0.35f; d.skyTop[1] = 0.55f; d.skyTop[2] = 0.85f; d.skyTop[3] = 1.0f;
        d.skyBottom[0] = 0.85f; d.skyBottom[1] = 0.90f; d.skyBottom[2] = 0.95f; d.skyBottom[3] = 1.0f;
        d.tonemap = 0; d.exposure = 1.0f;
        init = 1;
    }
    return &d;
}

void RLC_SetEnv(const RLC_Env *e)
{
    if (!e) { S_env = *rlc_env_defecto(); return; }
    S_env = *e;
    if (S_env.exposure <= 0.0f) S_env.exposure = 1.0f;
    if (S_env.tonemap < 0) S_env.tonemap = 0;
    if (S_env.tonemap > 2) S_env.tonemap = 2;
}

const RLC_Env *RLC_GetEnv(void) { return &S_env; }

static float rlc_clamp01(float x)
{
    return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x);
}

int RLC_SetOrbitShot(const char *name, const RLC_Orbit *o)
{
    if (!o || !(o->radius > 0.0f)) return -1;
    float el = o->elevationDeg;
    if (el > 89.0f) el = 89.0f;
    if (el < -89.0f) el = -89.0f;
    float az = o->azimuthDeg * 3.14159265f / 180.0f;
    float elr = el * 3.14159265f / 180.0f;
    float ce = cosf(elr);
    float pos[3] = {
        o->target[0] + o->radius * ce * cosf(az),
        o->target[1] + o->radius * sinf(elr),
        o->target[2] + o->radius * ce * sinf(az)
    };
    // reutiliza la toma si ya existe con ese nombre
    for (int i = 0; i < S_n; i++) {
        if (S[i].present && strncmp(S[i].name, name ? name : "", sizeof S[i].name) == 0) {
            S[i].dim = RLC_DIM_3D;
            S[i].pos[0] = pos[0]; S[i].pos[1] = pos[1]; S[i].pos[2] = pos[2];
            S[i].target[0] = o->target[0];
            S[i].target[1] = o->target[1];
            S[i].target[2] = o->target[2];
            S[i].fov = o->fov;
            RLC_Go(i, 0.0f);
            return i;
        }
    }
    int id = RLC_AddShot3D(name, pos, o->target, o->fov);
    if (id >= 0) RLC_Go(id, 0.0f);
    return id;
}

float RLC_FogFactor(float dist)
{
    float range = S_env.fogFar - S_env.fogNear;
    if (range <= 0.0f) return 0.0f;
    return rlc_clamp01((dist - S_env.fogNear) / range);
}

void RLC_FogColor(const float rgba[4], float dist, float out[4])
{
    if (!out) return;
    float f = RLC_FogFactor(dist);
    for (int i = 0; i < 4; i++)
        out[i] = rgba[i] * (1.0f - f) + S_env.fogColor[i] * f;
}

void RLC_SkyColor(const float rayDir[3], float out[4])
{
    if (!out) return;
    float len = sqrtf(rayDir[0] * rayDir[0] + rayDir[1] * rayDir[1] + rayDir[2] * rayDir[2]);
    float up = len > 1e-6f ? rayDir[1] / len : 0.0f;   // -1..1
    float t = rlc_clamp01((up + 1.0f) * 0.5f);          // 0 = abajo, 1 = cenit
    for (int i = 0; i < 4; i++)
        out[i] = S_env.skyBottom[i] * (1.0f - t) + S_env.skyTop[i] * t;
}

void RLC_ToneColor(const float rgba[4], float out[4])
{
    if (!out) return;
    for (int i = 0; i < 3; i++) {
        float c = rgba[i] * S_env.exposure;
        if (S_env.tonemap == 1) {
            c = c / (1.0f + c);                                  // reinhard
        } else if (S_env.tonemap == 2) {
            c = (c * (2.51f * c + 0.03f)) /
                (c * (2.43f * c + 0.59f) + 0.14f);               // aces aprox
            if (c < 0.0f) c = 0.0f;
            if (c > 1.0f) c = 1.0f;
        }
        out[i] = c;
    }
    out[3] = rgba[3];
}

#endif // RLC_DISABLED
