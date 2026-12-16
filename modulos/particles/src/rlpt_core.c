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
    Acc = 0.0f;
}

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
    p->pos[0] = e->pos[0] + e->area[0] * rlpt_sym();
    p->pos[1] = e->pos[1] + e->area[1] * rlpt_sym();
    p->pos[2] = e->pos[2] + e->area[2] * rlpt_sym();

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
        p->vel[0] *= k; p->vel[1] *= k; p->vel[2] *= k;
        p->pos[0] += p->vel[0] * RLPT_FIXED_DT;
        p->pos[1] += p->vel[1] * RLPT_FIXED_DT;
        p->pos[2] += p->vel[2] * RLPT_FIXED_DT;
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

#endif // RLPT_DISABLED
