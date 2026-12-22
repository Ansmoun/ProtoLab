/* rl_ai_core.c — nucleo de IA (11): percepcion + prioridades + steering.
 * Puro, determinista, sin malloc. Ver docs/ENGINE.md.
 *
 * Identidad del modulo:
 *   ID = ((uint32_t)'R'<<24)|((uint32_t)'L'<<16)|((uint32_t)'I'<<8)|'A'
 */
#include "rl_ai.h"

#include <math.h>
#include <string.h>

#ifndef RL_AI_DISABLED

#define RL_AI_ID_U32 0x524C4941u
#define RL_AI_MAGIC  0x524C4941u

#ifndef RL_AI_PI
#define RL_AI_PI 3.14159265358979f
#endif
#define RL_AI_TAU (RL_AI_PI * 2.0f)

static uint32_t rl_ai_rng = 1;
static int rl_ai_quality = 3;      /* decide cada 1 Tick (max) por defecto */
static int rl_ai_tick_count = 0;
static int rl_ai_count = 0;

typedef struct RL_AI_Agent {
    uint32_t magic;
    bool     used;
    float    pos[3];
    float    vel[3];
    float    target[3];
    float    threat[3];
    bool     threatActive;
    float    maxSpeed;
    float    turnRate;
    float    arriveRadius;
    float    seeRange;
    float    seeFovDeg;
    float    panicRange;
    float    wanderAmp;
    float    wanderFreq;
    float    heading;        /* rad, 2D: atan2 de vel */
    float    wanderPhase;
    RL_AI_State state;
    RL_AI_Plane plane;
    bool     seekEnabled, fleeEnabled, wanderEnabled;
    float    sepPush[3];     /* separacion acumulada (v0.3) */
    float    sepStrength;
    float    alarmTimer;     /* alarma propagada (v0.4): segs restantes */
    float    alarmThreat[3]; /* amenaza heredada del origin del grito */
} RL_AI_Agent;

static RL_AI_Agent g_agents[RL_AI_MAX_AGENTS];

static inline float rl_ai_fabsf(float v){ return v < 0 ? -v : v; }

static float rl_ai_wrapAngle(float a) {
    while (a >  RL_AI_PI) a -= RL_AI_TAU;
    while (a < -RL_AI_PI) a += RL_AI_TAU;
    return a;
}

/* ruido determinista de 3 senos (mismo generador que Camara) */
static float rl_ai_noise3(uint32_t seed, float t) {
    return 0.5f * sinf(t * 1.01f + (float)seed) +
           0.3f * sinf(t * 2.03f + (float)(seed * 7u)) +
           0.2f * sinf(t * 4.07f + (float)(seed * 13u));
}

/* ---------------------------------------------------------------- */
int RL_AI_Init(uint32_t seed) {
    rl_ai_rng = seed ? seed : 0x524C4941u;
    rl_ai_tick_count = 0;
    rl_ai_count = 0;
    rl_ai_quality = 3;
    memset(g_agents, 0, sizeof(g_agents));
    return 0;
}

void RL_AI_Shutdown(void) {
    memset(g_agents, 0, sizeof(g_agents));
    rl_ai_count = 0;
}

int RL_AI_AddAgent(const RL_AI_AgentCfg *cfg) {
    if (!cfg || rl_ai_count >= RL_AI_MAX_AGENTS) return -1;
    RL_AI_Agent *a = &g_agents[rl_ai_count];
    int id = rl_ai_count++;
    memset(a, 0, sizeof(*a));
    a->magic = RL_AI_MAGIC;
    a->used = true;
    memcpy(a->pos, cfg->pos, sizeof(a->pos));
    a->maxSpeed     = cfg->maxSpeed > 0 ? cfg->maxSpeed : 1.0f;
    a->turnRate     = cfg->turnRate  > 0 ? cfg->turnRate  : 3.0f;
    a->arriveRadius = cfg->arriveRadius;
    a->seeRange     = cfg->seeRange;
    a->seeFovDeg    = cfg->seeFovDeg;
    a->panicRange   = cfg->panicRange;
    a->wanderAmp    = cfg->wanderAmp;
    a->wanderFreq   = cfg->wanderFreq > 0 ? cfg->wanderFreq : 1.0f;
    a->plane        = cfg->plane;
    a->seekEnabled  = cfg->seekEnabled;
    a->fleeEnabled  = cfg->fleeEnabled;
    a->wanderEnabled= cfg->wanderEnabled;
    a->heading      = 0.0f;
    a->wanderPhase  = (float)(rl_ai_rng = rl_ai_rng * 1664525u + 1013904223u) * (1.0f/4294967296.0f) * RL_AI_TAU;
    a->state        = RL_AI_IDLE;
    return id;
}

int RL_AI_AgentCount(void) { return rl_ai_count; }

void RL_AI_SetTarget(int id, const float pos[3]) {
    if (id < 0 || id >= rl_ai_count || !pos) return;
    memcpy(g_agents[id].target, pos, sizeof(g_agents[id].target));
}

void RL_AI_SetThreat(int id, const float pos[3]) {
    if (id < 0 || id >= rl_ai_count || !pos) return;
    memcpy(g_agents[id].threat, pos, sizeof(g_agents[id].threat));
}

void RL_AI_SetThreatActive(int id, bool active) {
    if (id < 0 || id >= rl_ai_count) return;
    g_agents[id].threatActive = active;
}

void RL_AI_SetParams(int id, const RL_AI_AgentCfg *cfg) {
    if (id < 0 || id >= rl_ai_count || !cfg) return;
    RL_AI_Agent *a = &g_agents[id];
    a->maxSpeed     = cfg->maxSpeed > 0 ? cfg->maxSpeed : a->maxSpeed;
    a->turnRate     = cfg->turnRate  > 0 ? cfg->turnRate  : a->turnRate;
    a->arriveRadius = cfg->arriveRadius;
    a->seeRange     = cfg->seeRange;
    a->seeFovDeg    = cfg->seeFovDeg;
    a->panicRange   = cfg->panicRange;
    a->wanderAmp    = cfg->wanderAmp;
    a->wanderFreq   = cfg->wanderFreq > 0 ? cfg->wanderFreq : a->wanderFreq;
    a->plane        = cfg->plane;
    a->seekEnabled  = cfg->seekEnabled;
    a->fleeEnabled  = cfg->fleeEnabled;
    a->wanderEnabled= cfg->wanderEnabled;
}

void RL_AI_SetPos(int id, const float pos[3]) {
    if (id < 0 || id >= rl_ai_count || !pos) return;
    RL_AI_Agent *a = &g_agents[id];
    memcpy(a->pos, pos, sizeof(a->pos));
    a->vel[0] = a->vel[1] = a->vel[2] = 0.0f;
    a->sepPush[0] = a->sepPush[1] = a->sepPush[2] = 0.0f;
    a->sepStrength = 0.0f;
}

void RL_AI_SetQuality(int q) {
    if (q < 0) q = 0;
    if (q > 3) q = 3;
    rl_ai_quality = q;
}

static const char *k_stateNames[] = { "IDLE", "WANDER", "SEEK", "FLEE" };
RL_AI_State  RL_AI_GetState(int id) {
    if (id < 0 || id >= rl_ai_count) return RL_AI_IDLE;
    return g_agents[id].state;
}
const char *RL_AI_StateName(int id) {
    if (id < 0 || id >= rl_ai_count) return "IDLE";
    return k_stateNames[g_agents[id].state];
}
const float *RL_AI_GetPos(int id) {
    static const float zero[3] = {0,0,0};
    if (id < 0 || id >= rl_ai_count) return zero;
    return g_agents[id].pos;
}
const float *RL_AI_GetVel(int id) {
    static const float zero[3] = {0,0,0};
    if (id < 0 || id >= rl_ai_count) return zero;
    return g_agents[id].vel;
}

/* ------------------- percepcion pura ------------------------------ */
void RL_AI_Separate(int id, const int *otherIds, int n,
                   float radius, float strength) {
    if (id < 0 || id >= rl_ai_count) return;
    RL_AI_Agent *a = &g_agents[id];
    if (!otherIds || n <= 0 || radius <= 0.0f || strength <= 0.0f) {
        a->sepPush[0] = a->sepPush[1] = a->sepPush[2] = 0.0f;
        a->sepStrength = 0.0f;
        return;
    }
    a->sepPush[0] = a->sepPush[1] = a->sepPush[2] = 0.0f;
    a->sepStrength = strength;
    for (int k = 0; k < n; k++) {
        int o = otherIds[k];
        if (o < 0 || o >= rl_ai_count || o == id) continue;
        RL_AI_Agent *b = &g_agents[o];
        if (!b->used) continue;
        float dx = a->pos[0] - b->pos[0];
        float dy = a->pos[1] - b->pos[1];
        float dz = a->pos[2] - b->pos[2];
        float d = (a->plane == RL_AI_PLANE_3D)
                ? sqrtf(dx*dx + dy*dy + dz*dz)
                : sqrtf(dx*dx + dy*dy);
        if (d >= radius) continue;
        float k2;
        if (d < 1e-5f) {
            /* solapados: direccion determinista por ruido de 3 senos */
            float ang = rl_ai_noise3((uint32_t)(id * 131 + o), 0.0f) * RL_AI_TAU;
            dx = cosf(ang); dy = sinf(ang); dz = 0.0f;
            k2 = 1.0f;
        } else {
            k2 = 1.0f - d / radius;
            dx /= d; dy /= d; dz /= d;
        }
        a->sepPush[0] += dx * k2;
        a->sepPush[1] += dy * k2;
        a->sepPush[2] += dz * k2;
    }
}

void RL_AI_SetAlarm(int originId, const int *hearerIds, int n,
                   float radius, float seconds) {
    if (originId < 0 || originId >= rl_ai_count) return;
    const RL_AI_Agent *o = &g_agents[originId];
    if (!o->used || !o->threatActive) return;
    if (!hearerIds || n <= 0 || radius <= 0.0f || seconds <= 0.0f) return;
    for (int k = 0; k < n; k++) {
        int h = hearerIds[k];
        if (h < 0 || h >= rl_ai_count || h == originId) continue;
        RL_AI_Agent *a = &g_agents[h];
        if (!a->used) continue;
        float dx = o->pos[0] - a->pos[0];
        float dy = o->pos[1] - a->pos[1];
        float dz = o->pos[2] - a->pos[2];
        float d = (a->plane == RL_AI_PLANE_3D)
                ? sqrtf(dx*dx + dy*dy + dz*dz)
                : sqrtf(dx*dx + dy*dy);
        if (d >= radius) continue;
        if (!RL_AI_CanSee(h, o->pos, a->seeRange, a->seeFovDeg)) continue;
        a->alarmTimer = seconds;
        memcpy(a->alarmThreat, o->threat, sizeof(a->alarmThreat));
    }
}

int RL_AI_NearestVisible(int id, const float *positions, int n) {
    if (id < 0 || id >= rl_ai_count || !positions || n <= 0) return -1;
    const RL_AI_Agent *a = &g_agents[id];
    int best = -1;
    float bestD = 1e30f;
    for (int i = 0; i < n; i++) {
        const float *p = &positions[i * 3];
        if (!RL_AI_CanSee(id, p, a->seeRange, a->seeFovDeg)) continue;
        float dx = p[0] - a->pos[0];
        float dy = p[1] - a->pos[1];
        float dz = p[2] - a->pos[2];
        float dist = (a->plane == RL_AI_PLANE_3D)
                   ? sqrtf(dx*dx + dy*dy + dz*dz)
                   : sqrtf(dx*dx + dy*dy);
        if (dist < bestD) { bestD = dist; best = i; }
    }
    return best;
}

bool RL_AI_CanSee(int id, const float targetPos[3], float range, float fovDeg) {
    if (id < 0 || id >= rl_ai_count || !targetPos) return false;
    const RL_AI_Agent *a = &g_agents[id];
    float dx = targetPos[0] - a->pos[0];
    float dy = targetPos[1] - a->pos[1];
    float dz = targetPos[2] - a->pos[2];
    float dist = (a->plane == RL_AI_PLANE_3D)
               ? sqrtf(dx*dx + dy*dy + dz*dz)
               : sqrtf(dx*dx + dy*dy);
    if (dist > range || dist < 1e-6f) return false;
    if (fovDeg >= 180.0f) return true;
    float angTo = (a->plane == RL_AI_PLANE_3D)
                ? atan2f(dz, dx)
                : atan2f(dy, dx);
    float diff = rl_ai_fabsf(rl_ai_wrapAngle(angTo - a->heading));
    return diff <= fovDeg * (RL_AI_PI / 180.0f) * 0.5f;
}

/* ------------------- steering ------------------------------------- */
static void rl_ai_steer(RL_AI_Agent *a, float desiredDir, float dt, float speedScale) {
    float turn = rl_ai_wrapAngle(desiredDir - a->heading);
    float maxTurn = a->turnRate * dt;
    if (turn >  maxTurn) turn =  maxTurn;
    if (turn < -maxTurn) turn = -maxTurn;
    a->heading = rl_ai_wrapAngle(a->heading + turn);
    float speed = a->maxSpeed * speedScale;
    a->vel[0] = cosf(a->heading) * speed;
    if (a->plane == RL_AI_PLANE_2D) {
        a->vel[1] = sinf(a->heading) * speed;
        a->vel[2] = 0.0f;
    } else {
        /* 3D (convención raylib Y-arriba): heading mueve el plano del
         * suelo X,Z; la altura Y la fija el que llama (deriva
         * amortiguada hacia el objetivo). */
        a->vel[1] = 0.0f;
        a->vel[2] = sinf(a->heading) * speed;
    }
}

void RL_AI_Tick(float dt) {
    if (dt <= 0) return;
    rl_ai_tick_count++;
    bool think = (rl_ai_tick_count % (1 << (3 - rl_ai_quality))) == 0;
    for (int i = 0; i < rl_ai_count; i++) {
        RL_AI_Agent *a = &g_agents[i];
        if (a->alarmTimer > 0.0f) {
            a->alarmTimer -= dt;
            if (a->alarmTimer < 0.0f) a->alarmTimer = 0.0f;
        }
        if (think) {
            /* --- decision por prioridades: HUIR > PERSEGUIR > ERRAR --- */
            bool is3D = a->plane == RL_AI_PLANE_3D;
            float dThreat = -1.0f, dTarget = -1.0f;
            if (a->threatActive && a->fleeEnabled) {
                float dx = a->threat[0]-a->pos[0], dy = a->threat[1]-a->pos[1];
                float dz = a->threat[2]-a->pos[2];
                dThreat = is3D ? sqrtf(dx*dx+dy*dy+dz*dz)
                               : sqrtf(dx*dx+dy*dy);
            }
            if (a->seekEnabled) {
                float dx = a->target[0]-a->pos[0], dy = a->target[1]-a->pos[1];
                float dz = a->target[2]-a->pos[2];
                dTarget = is3D ? sqrtf(dx*dx+dy*dy+dz*dz)
                               : sqrtf(dx*dx+dy*dy);
            }
            bool alarmed = a->alarmTimer > 0.0f && a->fleeEnabled;
            if (alarmed)                                       a->state = RL_AI_FLEE;
            else if (dThreat >= 0 && dThreat <= a->panicRange) a->state = RL_AI_FLEE;
            else if (dTarget >= 0 && dTarget <= a->seeRange &&
                     RL_AI_CanSee(i, a->target, a->seeRange, a->seeFovDeg))
                                                               a->state = RL_AI_SEEK;
            else if (a->wanderEnabled)                          a->state = RL_AI_WANDER;
            else                                                a->state = RL_AI_IDLE;
        }
        switch (a->state) {
        case RL_AI_FLEE: {
            const float *tp = (a->alarmTimer > 0.0f) ? a->alarmThreat
                                                     : a->threat;
            if (a->plane == RL_AI_PLANE_3D) {
                float dir = atan2f(a->pos[2]-tp[2],
                                   a->pos[0]-tp[0]);
                rl_ai_steer(a, dir, dt, 1.0f);
                float vy = (a->pos[1]-tp[1]) * 3.0f;
                float vmax = a->maxSpeed * 0.6f;
                if (vy >  vmax) vy =  vmax;
                if (vy < -vmax) vy = -vmax;
                a->vel[1] = vy;
            } else {
                float dir = atan2f(a->pos[1]-tp[1],
                                   a->pos[0]-tp[0]);
                rl_ai_steer(a, dir, dt, 1.0f);
            }
            break;
        }
        case RL_AI_SEEK: {
            float dx = a->target[0]-a->pos[0], dy = a->target[1]-a->pos[1];
            float dist = sqrtf(dx*dx+dy*dy);
            float dist3 = dist;
            if (a->plane == RL_AI_PLANE_3D) {
                float dz = a->target[2]-a->pos[2];
                dist3 = sqrtf(dx*dx + dy*dy + dz*dz);
            }
            if (dist3 <= a->arriveRadius) {
                a->vel[0] = a->vel[1] = a->vel[2] = 0.0f;
                break;
            }
            if (a->plane == RL_AI_PLANE_3D) dy = a->target[2]-a->pos[2];
            float dir = atan2f(dy, dx);
            /* arrive: frena al acercarse */
            float scale = dist3 < (a->arriveRadius * 4.0f)
                        ? dist3 / (a->arriveRadius * 4.0f) : 1.0f;
            /* anti-orbita: dentro del radio de giro (v/w) el agente no
             * puede apuntar al objetivo y lo orbita para siempre; freno
             * cuadratico encoge el radio de giro por debajo de dist y
             * la orbita se vuelve espiral hacia dentro. */
            float turnR = (a->turnRate > 0.0f) ? a->maxSpeed / a->turnRate : 0.0f;
            if (turnR > 0.0f && dist3 < turnR) {
                float s2 = (dist3 / turnR) * (dist3 / turnR);
                if (s2 < scale) scale = s2;
            }
            rl_ai_steer(a, dir, dt, scale);
            if (a->plane == RL_AI_PLANE_3D) {
                /* deriva vertical amortiguada hacia la altura del objetivo */
                float vy = (a->target[1] - a->pos[1]) * 3.0f;
                float vmax = a->maxSpeed * 0.6f;
                if (vy >  vmax) vy =  vmax;
                if (vy < -vmax) vy = -vmax;
                a->vel[1] = vy;
            }
            break;
        }
        case RL_AI_WANDER: {
            a->wanderPhase += dt * a->wanderFreq * RL_AI_TAU;
            float jitter = rl_ai_noise3((uint32_t)(i + 1), a->wanderPhase) * a->wanderAmp;
            rl_ai_steer(a, a->heading + jitter, dt, 1.0f);
            break;
        }
        default: {
            /* IDLE: frenado exponencial. Sin esto el agente conserva la
             * ultima velocidad del estado anterior y sale disparado. */
            float d = 1.0f - 8.0f * dt;
            if (d < 0.0f) d = 0.0f;
            a->vel[0] *= d;
            a->vel[1] *= d;
            if (a->plane == RL_AI_PLANE_3D) a->vel[2] *= d;
            break;
        }
        }
        /* separacion: empuje de velocidad con clamp, luego se limpia */
        if (a->sepStrength > 0.0f) {
            float vmax = a->maxSpeed * a->sepStrength;
            float vx = a->sepPush[0] * vmax, vy = a->sepPush[1] * vmax,
                  vz = a->sepPush[2] * vmax;
            a->vel[0] += vx; a->vel[1] += vy;
            if (a->plane == RL_AI_PLANE_3D) a->vel[2] += vz;
            a->sepPush[0] = a->sepPush[1] = a->sepPush[2] = 0.0f;
            a->sepStrength = 0.0f;
        }
        /* integrar */
        a->pos[0] += a->vel[0] * dt;
        a->pos[1] += a->vel[1] * dt;
        if (a->plane == RL_AI_PLANE_3D) a->pos[2] += a->vel[2] * dt;
    }
}

#else /* RL_AI_DISABLED: stubs vacios */

int      RL_AI_Init(uint32_t seed) { (void)seed; return 0; }
void     RL_AI_Shutdown(void) {}
int      RL_AI_AddAgent(const RL_AI_AgentCfg *cfg) { (void)cfg; return -1; }
int      RL_AI_AgentCount(void) { return 0; }
void     RL_AI_SetTarget(int id, const float pos[3]) { (void)id; (void)pos; }
void     RL_AI_SetThreat(int id, const float pos[3]) { (void)id; (void)pos; }
void     RL_AI_SetThreatActive(int id, bool active) { (void)id; (void)active; }
void     RL_AI_SetParams(int id, const RL_AI_AgentCfg *cfg) { (void)id; (void)cfg; }
void     RL_AI_SetPos(int id, const float pos[3]) { (void)id; (void)pos; }
void     RL_AI_SetQuality(int q) { (void)q; }
void     RL_AI_Separate(int id, const int *o, int n, float r, float s) { (void)id;(void)o;(void)n;(void)r;(void)s; }
void     RL_AI_SetAlarm(int originId, const int *h, int n, float r, float s) { (void)originId;(void)h;(void)n;(void)r;(void)s; }
void     RL_AI_Tick(float dt) { (void)dt; }
const float *RL_AI_GetPos(int id) { (void)id; static const float z[3]={0,0,0}; return z; }
const float *RL_AI_GetVel(int id) { (void)id; static const float z[3]={0,0,0}; return z; }
RL_AI_State  RL_AI_GetState(int id) { (void)id; return RL_AI_IDLE; }
const char *RL_AI_StateName(int id) { (void)id; return "IDLE"; }
int      RL_AI_NearestVisible(int id, const float *p, int n) { (void)id;(void)p;(void)n; return -1; }
bool     RL_AI_CanSee(int id, const float targetPos[3], float range, float fovDeg) {
    (void)id; (void)targetPos; (void)range; (void)fovDeg; return false;
}

#endif /* RL_AI_DISABLED */
