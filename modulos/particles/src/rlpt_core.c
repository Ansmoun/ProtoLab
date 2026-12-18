// rlpt_core.c — nucleo de particulas: emisores-como-dato sobre pool fijo.
// C99, sin raylib, sin malloc, determinista (xorshift32 + paso fijo).
// Fusion y descartes en docs/MOTOR.md.
#include "rlpt.h"
#include <string.h>
#include <math.h>

#ifndef RLPT_DISABLED

static RLPT_Particle P[RLPT_MAX_PARTICLES];
static int P_n;
static RLPT_Emitter E[RLPT_MAX_EMITTERS];
static int E_n;                       // -1 = hueco libre (removed)
static float E_acc[RLPT_MAX_EMITTERS]; // acumulador de caudal por emisor
static int E_used[RLPT_MAX_EMITTERS];
static unsigned RNG;
static int Q_quality, Q_dropped, Q_budgetSet;
static float Q_factors[4] = { 0.25f, 0.5f, 0.75f, 1.0f };
static float Acc;                      // acumulador de paso fijo
static RLPT_Attractor A[RLPT_MAX_ATTRACTORS];
static int A_used[RLPT_MAX_ATTRACTORS];
static int A_n;
static RLPT_Affector AF[RLPT_MAX_EMITTERS][RLPT_MAX_AFFECTORS];
static int AF_used[RLPT_MAX_EMITTERS][RLPT_MAX_AFFECTORS];
static RLPT_Plane PL[RLPT_MAX_PLANES];
static int PL_used[RLPT_MAX_PLANES];
static int PL_n;
static float PP[RLPT_MAX_EMITTERS][3];   // pos previa del emisor (interp)

static unsigned rlpt_rand(void)
{
    RNG ^= RNG << 13; RNG ^= RNG >> 17; RNG ^= RNG << 5;
    return RNG;
}
static float rlpt_rand01(void) { return (float)(rlpt_rand() & 0xFFFFFF) / 16777216.0f; }
static float rlpt_sym(void)    { return rlpt_rand01() * 2.0f - 1.0f; }
static float rlpt_lerp(float a, float b, float t) { return a + (b - a) * t; }

void RLPT_Init(unsigned seed)
{
    memset(P, 0, sizeof P); P_n = 0;
    memset(E, 0, sizeof E); E_n = 0;
    memset(E_used, 0, sizeof E_used);
    memset(E_acc, 0, sizeof E_acc);
    RNG = seed ? seed : 1u;
    Q_quality = 3; Q_dropped = 0; Q_budgetSet = RLPT_MAX_PARTICLES;
    memset(A, 0, sizeof A);
    memset(A_used, 0, sizeof A_used);
    A_n = 0;
    memset(AF, 0, sizeof AF);
    memset(AF_used, 0, sizeof AF_used);
    memset(PL, 0, sizeof PL);
    memset(PL_used, 0, sizeof PL_used);
    PL_n = 0;
    memset(PP, 0, sizeof PP);
    Acc = 0.0f;
}

int RLPT_SetAffector(int emitter, int slot, const RLPT_Affector *a)
{
    if (emitter < 0 || emitter >= E_n || !E_used[emitter]) return -1;
    if (slot < 0 || slot >= RLPT_MAX_AFFECTORS) return -1;
    if (!a || a->type == RLPT_AFF_NONE) {
        if (AF_used[emitter][slot]) {
            AF_used[emitter][slot] = 0;
            memset(&AF[emitter][slot], 0, sizeof(RLPT_Affector));
        }
        return 0;
    }
    AF_used[emitter][slot] = 1;
    AF[emitter][slot] = *a;
    AF[emitter][slot].type = a->type;
    return 0;
}

int RLPT_AffectorCount(int emitter)
{
    if (emitter < 0 || emitter >= E_n || !E_used[emitter]) return -1;
    int n = 0;
    for (int s = 0; s < RLPT_MAX_AFFECTORS; s++)
        if (AF_used[emitter][s]) n++;
    return n;
}

int RLPT_SetPlane(int slot, const RLPT_Plane *pl)
{
    if (slot < 0 || slot >= RLPT_MAX_PLANES) return -1;
    if (!pl) {
        if (PL_used[slot]) { PL_used[slot] = 0; PL_n--; }
        return 0;
    }
    float m = sqrtf(pl->n[0] * pl->n[0] + pl->n[1] * pl->n[1]
                  + pl->n[2] * pl->n[2]);
    if (m < 1e-6f) return -1;
    if (!PL_used[slot]) { PL_used[slot] = 1; PL_n++; }
    PL[slot] = *pl;
    PL[slot].n[0] = pl->n[0] / m;
    PL[slot].n[1] = pl->n[1] / m;
    PL[slot].n[2] = pl->n[2] / m;
    if (PL[slot].restitution < 0.0f) PL[slot].restitution = 0.0f;
    if (PL[slot].friction < 0.0f) PL[slot].friction = 0.0f;
    if (PL[slot].friction > 1.0f) PL[slot].friction = 1.0f;
    return 0;
}

int RLPT_PlaneCount(void) { return PL_n; }

int RLPT_SetAttractor(int slot, const RLPT_Attractor *a)
{
    if (slot < 0 || slot >= RLPT_MAX_ATTRACTORS) return -1;
    if (!a) {
        if (A_used[slot]) { A_used[slot] = 0; A_n--; }
        return 0;
    }
    if (!A_used[slot]) { A_used[slot] = 1; A_n++; }
    A[slot] = *a;
    return 0;
}
int RLPT_AttractorCount(void) { return A_n; }

void RLPT_Shutdown(void) { RLPT_Init(1u); }

void RLPT_ReSeed(unsigned seed) { RNG = seed ? seed : 1u; }

void RLPT_SetQuality(int q)
{
    if (q < 0) q = 0;
    if (q > 3) q = 3;
    Q_quality = q;
}
int RLPT_Quality(void) { return Q_quality; }
void RLPT_SetDropped(int on) { (void)on; Q_dropped = Q_dropped; }
int RLPT_Dropped(void) { return Q_dropped; }
void RLPT_SetGlobalBudget(int maxParticles)
{
    if (maxParticles < 0) maxParticles = 0;
    if (maxParticles > RLPT_MAX_PARTICLES) maxParticles = RLPT_MAX_PARTICLES;
    Q_budgetSet = maxParticles;
}
int RLPT_LiveCount(void) { return P_n; }

static int rlpt_budget(void)
{
    int b = (int)(Q_budgetSet * Q_factors[Q_quality]);
    return b < 0 ? 0 : b;
}

int RLPT_AddEmitter(const RLPT_Emitter *e)
{
    if (!e || E_n >= RLPT_MAX_EMITTERS) return -1;
    int id = E_n++;
    E[id] = *e;
    E_used[id] = 1;
    E_acc[id] = 0.0f;
    for (int s = 0; s < RLPT_MAX_AFFECTORS; s++) {
        AF_used[id][s] = 0;
        memset(&AF[id][s], 0, sizeof(RLPT_Affector));
    }
    PP[id][0] = E[id].pos[0]; PP[id][1] = E[id].pos[1]; PP[id][2] = E[id].pos[2];
    if (E[id].maxLive <= 0 || E[id].maxLive > RLPT_MAX_PARTICLES)
        E[id].maxLive = RLPT_MAX_PARTICLES;
    if (E[id].life1 < E[id].life0) E[id].life1 = E[id].life0;
    // normaliza la direccion base (si es cero, apunta arriba)
    float d = sqrtf(E[id].dir[0] * E[id].dir[0] + E[id].dir[1] * E[id].dir[1]
                  + E[id].dir[2] * E[id].dir[2]);
    if (d < 1e-6f) { E[id].dir[0] = 0; E[id].dir[1] = 1; E[id].dir[2] = 0; }
    else { E[id].dir[0] /= d; E[id].dir[1] /= d; E[id].dir[2] /= d; }
    return id;
}

void RLPT_RemoveEmitter(int id)
{
    if (id < 0 || id >= E_n || !E_used[id]) return;
    E_used[id] = 0;               // sus particulas viven lo que les queda
    E_acc[id] = 0.0f;
}
int RLPT_EmitterCount(void)
{
    int n = 0;
    for (int i = 0; i < E_n; i++) if (E_used[i]) n++;
    return n;
}
void RLPT_SetEmitterPos(int id, const float pos[3])
{
    if (id < 0 || id >= E_n || !E_used[id] || !pos) return;
    // interp de spawn: la posicion previa queda guardada; el spawn sale
    // entre prev y curr segun la fraccion del acumulador de caudal.
    PP[id][0] = E[id].pos[0]; PP[id][1] = E[id].pos[1]; PP[id][2] = E[id].pos[2];
    E[id].pos[0] = pos[0]; E[id].pos[1] = pos[1]; E[id].pos[2] = pos[2];
}

static void rlpt_perp(const float dir[3], float out[3])
{
    // perpendicular determinista de dir con un vector aleatorio (cono)
    float r[3] = { rlpt_sym(), rlpt_sym(), rlpt_sym() };
    float c[3] = {
        dir[1] * r[2] - dir[2] * r[1],
        dir[2] * r[0] - dir[0] * r[2],
        dir[0] * r[1] - dir[1] * r[0]
    };
    float m = sqrtf(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]);
    if (m < 1e-6f) { out[0] = 1; out[1] = 0; out[2] = 0; return; }
    out[0] = c[0] / m; out[1] = c[1] / m; out[2] = c[2] / m;
}

static void rlpt_spawn(int id)
{
    int budget = rlpt_budget();
    if (P_n >= budget) { Q_dropped++; return; }
    int own = 0;
    for (int i = 0; i < P_n; i++) if (P[i].emitter == id) own++;
    if (own >= E[id].maxLive) { Q_dropped++; return; }

    RLPT_Emitter *e = &E[id];
    RLPT_Particle *p = &P[P_n++];
    memset(p, 0, sizeof *p);
    p->emitter = id;

    // base interpolada prev->curr (t = fraccion del acumulador de caudal;
    // bursts y emisores quietos caen en t = 0, bit a bit como v0.3)
    float t = E_acc[id] - 1.0f;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float bx = PP[id][0] + (e->pos[0] - PP[id][0]) * t;
    float by = PP[id][1] + (e->pos[1] - PP[id][1]) * t;
    float bz = PP[id][2] + (e->pos[2] - PP[id][2]) * t;

    // offset por forma de emision (consumo de RNG en orden fijo)
    if (e->shape == RLPT_SHAPE_SPHERE && e->area[0] > 0.0f) {
        float z = rlpt_sym();
        float r = sqrtf(1.0f - z * z);
        float a = rlpt_rand01() * 6.2831853f;
        bx += e->area[0] * (r * cosf(a));
        by += e->area[0] * (r * sinf(a));
        bz += e->area[0] * z;
    } else if (e->shape == RLPT_SHAPE_RING && e->area[0] > 0.0f) {
        // base ortonormal del plano perpendicular a dir (determinista:
        // ref = eje menos alineado con dir)
        const float *d3 = e->dir;
        float ref[3] = { 1, 0, 0 };
        float ax = d3[0] < 0 ? -d3[0] : d3[0];
        float ay = d3[1] < 0 ? -d3[1] : d3[1];
        float az = d3[2] < 0 ? -d3[2] : d3[2];
        if (ay <= ax && ay <= az) { ref[0] = 0; ref[1] = 1; ref[2] = 0; }
        else if (az <= ax && az <= ay) { ref[0] = 0; ref[1] = 0; ref[2] = 1; }
        float u[3] = {
            d3[1] * ref[2] - d3[2] * ref[1],
            d3[2] * ref[0] - d3[0] * ref[2],
            d3[0] * ref[1] - d3[1] * ref[0]
        };
        float um = sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
        if (um > 1e-6f) { u[0] /= um; u[1] /= um; u[2] /= um; }
        else { u[0] = 1; u[1] = 0; u[2] = 0; }
        float v[3] = {
            d3[1] * u[2] - d3[2] * u[1],
            d3[2] * u[0] - d3[0] * u[2],
            d3[0] * u[1] - d3[1] * u[0]
        };
        float a = rlpt_rand01() * 6.2831853f;
        float ca = cosf(a), sa = sinf(a);
        bx += e->area[0] * (u[0] * ca + v[0] * sa);
        by += e->area[0] * (u[1] * ca + v[1] * sa);
        bz += e->area[0] * (u[2] * ca + v[2] * sa);
    } else {
        p->pos[0] = bx + e->area[0] * rlpt_sym();
        p->pos[1] = by + e->area[1] * rlpt_sym();
        p->pos[2] = bz + e->area[2] * rlpt_sym();
        bx = p->pos[0]; by = p->pos[1]; bz = p->pos[2];
    }
    p->pos[0] = bx; p->pos[1] = by; p->pos[2] = bz;

    float sp = e->speed * (1.0f + (e->speedJitter > 0.0f ? e->speedJitter * rlpt_sym() : 0.0f));
    if (e->spread > 0.0f) {
        float perp[3];
        rlpt_perp(e->dir, perp);
        float tilt = e->spread * sqrtf(rlpt_rand01());   // uniforme en el disco del cono
        float az = rlpt_rand01() * 6.2831853f;
        // perpendicular secundaria para girar el azimut
        float s = sinf(az), c = cosf(az);
        float px = perp[0] * c + (e->dir[1] * perp[2] - e->dir[2] * perp[1]) * s;
        float py = perp[1] * c + (e->dir[2] * perp[0] - e->dir[0] * perp[2]) * s;
        float pz = perp[2] * c + (e->dir[0] * perp[1] - e->dir[1] * perp[0]) * s;
        p->vel[0] = (e->dir[0] * cosf(tilt) + px * sinf(tilt)) * sp;
        p->vel[1] = (e->dir[1] * cosf(tilt) + py * sinf(tilt)) * sp;
        p->vel[2] = (e->dir[2] * cosf(tilt) + pz * sinf(tilt)) * sp;
    } else {
        p->vel[0] = e->dir[0] * sp;
        p->vel[1] = e->dir[1] * sp;
        p->vel[2] = e->dir[2] * sp;
    }
    p->life = rlpt_lerp(e->life0, e->life1, rlpt_rand01());
    p->size0 = e->size0; p->size1 = e->size1;
    memcpy(p->col0, e->col0, sizeof p->col0);
    memcpy(p->col1, e->col1, sizeof p->col1);
    p->drag = e->drag;
    p->age = 0.0f;
}

void RLPT_Burst(int id)
{
    if (id < 0 || id >= E_n || !E_used[id]) return;
    for (int i = 0; i < E[id].burst; i++) rlpt_spawn(id);
}

static void rlpt_step(void)
{
    // spawn por caudal (escalado por calidad)
    for (int id = 0; id < E_n; id++) {
        if (!E_used[id]) continue;
        float rate = E[id].rate * Q_factors[Q_quality];
        if (rate > 0.0f) {
            E_acc[id] += rate * RLPT_FIXED_DT;
            while (E_acc[id] >= 1.0f) { rlpt_spawn(id); E_acc[id] -= 1.0f; }
        }
    }
    // integracion barata (Doom/Quake): gravedad + friccion + vida
    for (int i = P_n - 1; i >= 0; i--) {
        RLPT_Particle *p = &P[i];
        p->age += RLPT_FIXED_DT;
        if (p->age >= p->life) {
            P[i] = P[--P_n];       // swap-remove: sin malloc, orden determinista
            continue;
        }
        // hook de Fisicas (8): no existe aun; cuando exista se llamara por API
        float k = 1.0f / (1.0f + p->drag * RLPT_FIXED_DT);
        const float *g = p->emitter >= 0 && p->emitter < E_n && E_used[p->emitter]
                       ? E[p->emitter].gravity : (const float *)0;
        if (g) { p->vel[0] += g[0] * RLPT_FIXED_DT;
                 p->vel[1] += g[1] * RLPT_FIXED_DT;
                 p->vel[2] += g[2] * RLPT_FIXED_DT; }
        // afectores (v0.3): atractor(es) como dato, orden de slot fijo
        for (int s = 0; s < RLPT_MAX_ATTRACTORS; s++) {
            if (!A_used[s]) continue;
            float dx = A[s].pos[0] - p->pos[0];
            float dy = A[s].pos[1] - p->pos[1];
            float dz = A[s].pos[2] - p->pos[2];
            float r = sqrtf(dx * dx + dy * dy + dz * dz);
            if (r < 1e-6f) continue;
            float acc = A[s].strength;
            if (A[s].radius > 0.0f) {
                if (r >= A[s].radius) continue;
                acc *= 1.0f - r / A[s].radius;   // caida lineal al borde
            }
            float inv = acc / r;
            p->vel[0] += dx * inv * RLPT_FIXED_DT;
            p->vel[1] += dy * inv * RLPT_FIXED_DT;
            p->vel[2] += dz * inv * RLPT_FIXED_DT;
        }
        // cadena de afectores DEL EMISOR (v0.4, alfa-AB: addAffector como
        // dato), orden de slot fijo
        if (p->emitter >= 0 && p->emitter < E_n && E_used[p->emitter]) {
            for (int s = 0; s < RLPT_MAX_AFFECTORS; s++) {
                if (!AF_used[p->emitter][s]) continue;
                const RLPT_Affector *af = &AF[p->emitter][s];
                if (af->type == RLPT_AFF_ATTRACT) {
                    float dx = af->pos[0] - p->pos[0];
                    float dy = af->pos[1] - p->pos[1];
                    float dz = af->pos[2] - p->pos[2];
                    float r = sqrtf(dx * dx + dy * dy + dz * dz);
                    if (r < 1e-6f) continue;
                    float acc = af->strength;
                    if (af->radius > 0.0f) {
                        if (r >= af->radius) continue;
                        acc *= 1.0f - r / af->radius;
                    }
                    float inv = acc / r;
                    p->vel[0] += dx * inv * RLPT_FIXED_DT;
                    p->vel[1] += dy * inv * RLPT_FIXED_DT;
                    p->vel[2] += dz * inv * RLPT_FIXED_DT;
                } else if (af->type == RLPT_AFF_VORTEX) {
                    // giro en el plano XY alrededor del eje Z por pos:
                    // tangencial = (-dy, dx, 0) / r
                    float dx = p->pos[0] - af->pos[0];
                    float dy = p->pos[1] - af->pos[1];
                    float r = sqrtf(dx * dx + dy * dy);
                    if (r < 1e-6f) continue;
                    float acc = af->strength;
                    if (af->radius > 0.0f) {
                        if (r >= af->radius) continue;
                        acc *= 1.0f - r / af->radius;
                    }
                    p->vel[0] += -dy / r * acc * RLPT_FIXED_DT;
                    p->vel[1] +=  dx / r * acc * RLPT_FIXED_DT;
                } else if (af->type == RLPT_AFF_DRAG) {
                    float kd = 1.0f / (1.0f + af->strength * RLPT_FIXED_DT);
                    p->vel[0] *= kd; p->vel[1] *= kd; p->vel[2] *= kd;
                }
            }
        }
        p->vel[0] *= k; p->vel[1] *= k; p->vel[2] *= k;
        p->pos[0] += p->vel[0] * RLPT_FIXED_DT;
        p->pos[1] += p->vel[1] * RLPT_FIXED_DT;
        p->pos[2] += p->vel[2] * RLPT_FIXED_DT;
        // colision con el mundo: planos como dato, orden de slot fijo
        // (Doom/Quake: punto contra solido, barato y determinista)
        for (int s = 0; s < RLPT_MAX_PLANES; s++) {
            if (!PL_used[s]) continue;
            const RLPT_Plane *pl = &PL[s];
            float dist = pl->n[0] * p->pos[0] + pl->n[1] * p->pos[1]
                       + pl->n[2] * p->pos[2] - pl->d;
            if (dist >= 1e-3f) continue;
            if (pl->kill) { P[i] = P[--P_n]; goto siguiente; }
            // proyeccion al plano y respuesta de velocidad
            p->pos[0] -= pl->n[0] * dist;
            p->pos[1] -= pl->n[1] * dist;
            p->pos[2] -= pl->n[2] * dist;
            float vn = pl->n[0] * p->vel[0] + pl->n[1] * p->vel[1]
                     + pl->n[2] * p->vel[2];
            float tx = p->vel[0] - pl->n[0] * vn;
            float ty = p->vel[1] - pl->n[1] * vn;
            float tz = p->vel[2] - pl->n[2] * vn;
            float ft = 1.0f - pl->friction;
            float rn = vn;                       // ya saliendo: se conserva
            if (vn < 0.0f) rn = -vn * pl->restitution;
            p->vel[0] = tx * ft + pl->n[0] * rn;
            p->vel[1] = ty * ft + pl->n[1] * rn;
            p->vel[2] = tz * ft + pl->n[2] * rn;
        }
siguiente: ;
    }
}

void RLPT_Tick(float dt)
{
    if (dt < 0.0f) dt = 0.0f;
    Acc += dt;
    while (Acc >= RLPT_FIXED_DT) { rlpt_step(); Acc -= RLPT_FIXED_DT; }
}

int RLPT_ParticleCount(void) { return P_n; }
const RLPT_Particle *RLPT_GetParticle(int i)
{
    if (i < 0 || i >= P_n) return NULL;
    return &P[i];
}

float RLPT_ParticleT(const RLPT_Particle *p)
{
    if (!p || p->life <= 0.0f) return 0.0f;
    float t = p->age / p->life;
    return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
}
void RLPT_ParticleSize(const RLPT_Particle *p, float *size)
{
    if (!size) return;
    *size = p ? rlpt_lerp(p->size0, p->size1, RLPT_ParticleT(p)) : 0.0f;
}
void RLPT_ParticleColor(const RLPT_Particle *p, float rgba[4])
{
    if (!rgba) return;
    float t = p ? RLPT_ParticleT(p) : 0.0f;
    for (int i = 0; i < 4; i++)
        rgba[i] = p ? rlpt_lerp(p->col0[i], p->col1[i], t) : 0.0f;
}

// ---- volcado canonico (solo verificacion: goldens byte a byte) ----------
#include <stdint.h>

static void rlpt_put32(unsigned char **b, unsigned v)
{
    (*b)[0] = (unsigned char)(v & 0xFF);
    (*b)[1] = (unsigned char)((v >> 8) & 0xFF);
    (*b)[2] = (unsigned char)((v >> 16) & 0xFF);
    (*b)[3] = (unsigned char)((v >> 24) & 0xFF);
    *b += 4;
}
static void rlpt_putf(unsigned char **b, float f)
{
    unsigned v;
    memcpy(&v, &f, 4);
    rlpt_put32(b, v);
}
static void rlpt_puti(unsigned char **b, int v) { rlpt_put32(b, (unsigned)v); }

int RLPT_DebugState(void *buf, int cap)
{
    if (!buf || cap < 0) return -1;
    unsigned char *b = (unsigned char *)buf;
    unsigned char *end = b + cap;
    if (b + 4 > end) return -1;
    rlpt_puti(&b, 0x54504C52);           // "RLPT" magic
    rlpt_puti(&b, 4);                    // version del formato de volcado
    if (b + 16 > end) return -1;
    rlpt_puti(&b, P_n);
    rlpt_puti(&b, E_n);
    rlpt_puti(&b, A_n);
    rlpt_puti(&b, PL_n);
    for (int i = 0; i < RLPT_MAX_PARTICLES; i++) {
        const RLPT_Particle *p = &P[i];
        for (int c = 0; c < 3; c++) rlpt_putf(&b, p->pos[c]);
        for (int c = 0; c < 3; c++) rlpt_putf(&b, p->vel[c]);
        rlpt_putf(&b, p->age);
        rlpt_putf(&b, p->life);
        rlpt_putf(&b, p->size0);
        rlpt_putf(&b, p->size1);
        for (int c = 0; c < 4; c++) rlpt_putf(&b, p->col0[c]);
        for (int c = 0; c < 4; c++) rlpt_putf(&b, p->col1[c]);
        rlpt_putf(&b, p->drag);
        rlpt_puti(&b, p->emitter);
    }
    for (int i = 0; i < RLPT_MAX_EMITTERS; i++) {
        const RLPT_Emitter *e = &E[i];
        for (int c = 0; c < 3; c++) rlpt_putf(&b, e->pos[c]);
        for (int c = 0; c < 3; c++) rlpt_putf(&b, PP[i][c]);
        for (int c = 0; c < 3; c++) rlpt_putf(&b, e->area[c]);
        for (int c = 0; c < 3; c++) rlpt_putf(&b, e->dir[c]);
        rlpt_putf(&b, e->spread);
        rlpt_putf(&b, e->speed);
        rlpt_putf(&b, e->speedJitter);
        rlpt_putf(&b, e->rate);
        rlpt_puti(&b, e->burst);
        rlpt_putf(&b, e->life0);
        rlpt_putf(&b, e->life1);
        rlpt_putf(&b, e->size0);
        rlpt_putf(&b, e->size1);
        for (int c = 0; c < 4; c++) rlpt_putf(&b, e->col0[c]);
        for (int c = 0; c < 4; c++) rlpt_putf(&b, e->col1[c]);
        for (int c = 0; c < 3; c++) rlpt_putf(&b, e->gravity[c]);
        rlpt_putf(&b, e->drag);
        rlpt_puti(&b, e->maxLive);
        rlpt_puti(&b, e->shape);
        rlpt_puti(&b, E_used[i]);
        rlpt_puti(&b, E_used[i] ? RLPT_AffectorCount(i) : 0);
        rlpt_putf(&b, E_acc[i]);
        for (int s = 0; s < RLPT_MAX_AFFECTORS; s++) {
            const RLPT_Affector *af = &AF[i][s];
            rlpt_puti(&b, AF_used[i][s] ? af->type : RLPT_AFF_NONE);
            for (int c = 0; c < 3; c++) rlpt_putf(&b, af->pos[c]);
            rlpt_putf(&b, af->strength);
            rlpt_putf(&b, af->radius);
        }
    }
    for (int s = 0; s < RLPT_MAX_ATTRACTORS; s++) {
        rlpt_puti(&b, A_used[s]);
        for (int c = 0; c < 3; c++) rlpt_putf(&b, A[s].pos[c]);
        rlpt_putf(&b, A[s].strength);
        rlpt_putf(&b, A[s].radius);
    }
    for (int s = 0; s < RLPT_MAX_PLANES; s++) {
        rlpt_puti(&b, PL_used[s]);
        for (int c = 0; c < 3; c++) rlpt_putf(&b, PL[s].n[c]);
        rlpt_putf(&b, PL[s].d);
        rlpt_putf(&b, PL[s].restitution);
        rlpt_putf(&b, PL[s].friction);
        rlpt_puti(&b, PL[s].kill);
    }
    rlpt_puti(&b, (unsigned)RNG);
    rlpt_puti(&b, Q_quality);
    rlpt_puti(&b, Q_dropped);
    rlpt_puti(&b, Q_budgetSet);
    rlpt_putf(&b, Acc);
    return (int)(b - (unsigned char *)buf);
}

#endif // RLPT_DISABLED
