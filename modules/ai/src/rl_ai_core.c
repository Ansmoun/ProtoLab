/* rlia_core.c — nucleo de IA (11): percepcion + prioridades + steering.
 * Puro, determinista, sin malloc. Ver docs/MOTOR.md.
 *
 * Identidad del modulo:
 *   ID = ((uint32_t)'R'<<24)|((uint32_t)'L'<<16)|((uint32_t)'I'<<8)|'A'
 */
#include "rlia.h"

#include <math.h>
#include <string.h>

#ifndef RLIA_DISABLED

#define RLIA_ID_U32 0x524C4941u
#define RLIA_MAGIC  0x524C4941u

#ifndef RLIA_PI
#define RLIA_PI 3.14159265358979f
#endif
#define RLIA_TAU (RLIA_PI * 2.0f)

static uint32_t rlia_rng = 1;
static int rlia_quality = 3;      /* decide cada 1 Tick (max) por defecto */
static int rlia_tick_count = 0;
static int rlia_count = 0;

typedef struct RLIA_Agent {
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
    RLIA_State state;
    RLIA_Plane plane;
    bool     seekEnabled, fleeEnabled, wanderEnabled;
    float    sepPush[3];     /* separacion acumulada (v0.3) */
    float    sepStrength;
    float    alarmTimer;     /* alarma propagada (v0.4): segs restantes */
    float    alarmThreat[3]; /* amenaza heredada del origin del grito */
} RLIA_Agent;

static RLIA_Agent g_agents[RLIA_MAX_AGENTS];

static inline float rlia_fabsf(float v){ return v < 0 ? -v : v; }

static float rlia_wrapAngle(float a) {
    while (a >  RLIA_PI) a -= RLIA_TAU;
    while (a < -RLIA_PI) a += RLIA_TAU;
    return a;
}

/* ruido determinista de 3 senos (mismo generador que Camara) */
static float rlia_noise3(uint32_t seed, float t) {
    return 0.5f * sinf(t * 1.01f + (float)seed) +
           0.3f * sinf(t * 2.03f + (float)(seed * 7u)) +
           0.2f * sinf(t * 4.07f + (float)(seed * 13u));
}

/* ---------------------------------------------------------------- */
int RLIA_Init(uint32_t seed) {
    rlia_rng = seed ? seed : 0x524C4941u;
    rlia_tick_count = 0;
    rlia_count = 0;
    rlia_quality = 3;
    memset(g_agents, 0, sizeof(g_agents));
    return 0;
}

void RLIA_Shutdown(void) {
    memset(g_agents, 0, sizeof(g_agents));
    rlia_count = 0;
}

int RLIA_AddAgent(const RLIA_AgentCfg *cfg) {
    if (!cfg || rlia_count >= RLIA_MAX_AGENTS) return -1;
    RLIA_Agent *a = &g_agents[rlia_count];
    int id = rlia_count++;
    memset(a, 0, sizeof(*a));
    a->magic = RLIA_MAGIC;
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
    a->wanderPhase  = (float)(rlia_rng = rlia_rng * 1664525u + 1013904223u) * (1.0f/4294967296.0f) * RLIA_TAU;
    a->state        = RLIA_IDLE;
    return id;
}

int RLIA_AgentCount(void) { return rlia_count; }

void RLIA_SetTarget(int id, const float pos[3]) {
    if (id < 0 || id >= rlia_count || !pos) return;
    memcpy(g_agents[id].target, pos, sizeof(g_agents[id].target));
}

void RLIA_SetThreat(int id, const float pos[3]) {
    if (id < 0 || id >= rlia_count || !pos) return;
    memcpy(g_agents[id].threat, pos, sizeof(g_agents[id].threat));
}

void RLIA_SetThreatActive(int id, bool active) {
    if (id < 0 || id >= rlia_count) return;
    g_agents[id].threatActive = active;
}

void RLIA_SetParams(int id, const RLIA_AgentCfg *cfg) {
    if (id < 0 || id >= rlia_count || !cfg) return;
    RLIA_Agent *a = &g_agents[id];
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

void RLIA_SetPos(int id, const float pos[3]) {
    if (id < 0 || id >= rlia_count || !pos) return;
    RLIA_Agent *a = &g_agents[id];
    memcpy(a->pos, pos, sizeof(a->pos));
    a->vel[0] = a->vel[1] = a->vel[2] = 0.0f;
    a->sepPush[0] = a->sepPush[1] = a->sepPush[2] = 0.0f;
    a->sepStrength = 0.0f;
}

void RLIA_SetQuality(int q) {
    if (q < 0) q = 0;
    if (q > 3) q = 3;
    rlia_quality = q;
}

static const char *k_stateNames[] = { "IDLE", "WANDER", "SEEK", "FLEE" };
RLIA_State  RLIA_GetState(int id) {
    if (id < 0 || id >= rlia_count) return RLIA_IDLE;
    return g_agents[id].state;
}
const char *RLIA_StateName(int id) {
    if (id < 0 || id >= rlia_count) return "IDLE";
    return k_stateNames[g_agents[id].state];
}
const float *RLIA_GetPos(int id) {
    static const float zero[3] = {0,0,0};
    if (id < 0 || id >= rlia_count) return zero;
    return g_agents[id].pos;
}
const float *RLIA_GetVel(int id) {
    static const float zero[3] = {0,0,0};
    if (id < 0 || id >= rlia_count) return zero;
    return g_agents[id].vel;
}

/* ------------------- percepcion pura ------------------------------ */
void RLIA_Separate(int id, const int *otherIds, int n,
                   float radius, float strength) {
    if (id < 0 || id >= rlia_count) return;
    RLIA_Agent *a = &g_agents[id];
    if (!otherIds || n <= 0 || radius <= 0.0f || strength <= 0.0f) {
        a->sepPush[0] = a->sepPush[1] = a->sepPush[2] = 0.0f;
        a->sepStrength = 0.0f;
        return;
    }
    a->sepPush[0] = a->sepPush[1] = a->sepPush[2] = 0.0f;
    a->sepStrength = strength;
    for (int k = 0; k < n; k++) {
        int o = otherIds[k];
        if (o < 0 || o >= rlia_count || o == id) continue;
        RLIA_Agent *b = &g_agents[o];
        if (!b->used) continue;
        float dx = a->pos[0] - b->pos[0];
        float dy = a->pos[1] - b->pos[1];
        float dz = a->pos[2] - b->pos[2];
        float d = (a->plane == RLIA_PLANE_3D)
                ? sqrtf(dx*dx + dy*dy + dz*dz)
                : sqrtf(dx*dx + dy*dy);
        if (d >= radius) continue;
        float k2;
        if (d < 1e-5f) {
            /* solapados: direccion determinista por ruido de 3 senos */
            float ang = rlia_noise3((uint32_t)(id * 131 + o), 0.0f) * RLIA_TAU;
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

void RLIA_SetAlarm(int originId, const int *hearerIds, int n,
                   float radius, float seconds) {
    if (originId < 0 || originId >= rlia_count) return;
    const RLIA_Agent *o = &g_agents[originId];
    if (!o->used || !o->threatActive) return;
    if (!hearerIds || n <= 0 || radius <= 0.0f || seconds <= 0.0f) return;
    for (int k = 0; k < n; k++) {
        int h = hearerIds[k];
        if (h < 0 || h >= rlia_count || h == originId) continue;
        RLIA_Agent *a = &g_agents[h];
        if (!a->used) continue;
        float dx = o->pos[0] - a->pos[0];
        float dy = o->pos[1] - a->pos[1];
        float dz = o->pos[2] - a->pos[2];
        float d = (a->plane == RLIA_PLANE_3D)
                ? sqrtf(dx*dx + dy*dy + dz*dz)
                : sqrtf(dx*dx + dy*dy);
        if (d >= radius) continue;
        if (!RLIA_CanSee(h, o->pos, a->seeRange, a->seeFovDeg)) continue;
        a->alarmTimer = seconds;
        memcpy(a->alarmThreat, o->threat, sizeof(a->alarmThreat));
    }
}

int RLIA_NearestVisible(int id, const float *positions, int n) {
    if (id < 0 || id >= rlia_count || !positions || n <= 0) return -1;
    const RLIA_Agent *a = &g_agents[id];
    int best = -1;
    float bestD = 1e30f;
    for (int i = 0; i < n; i++) {
        const float *p = &positions[i * 3];
        if (!RLIA_CanSee(id, p, a->seeRange, a->seeFovDeg)) continue;
        float dx = p[0] - a->pos[0];
        float dy = p[1] - a->pos[1];
        float dz = p[2] - a->pos[2];
        float dist = (a->plane == RLIA_PLANE_3D)
                   ? sqrtf(dx*dx + dy*dy + dz*dz)
                   : sqrtf(dx*dx + dy*dy);
        if (dist < bestD) { bestD = dist; best = i; }
    }
    return best;
}

bool RLIA_CanSee(int id, const float targetPos[3], float range, float fovDeg) {
    if (id < 0 || id >= rlia_count || !targetPos) return false;
    const RLIA_Agent *a = &g_agents[id];
    float dx = targetPos[0] - a->pos[0];
    float dy = targetPos[1] - a->pos[1];
    float dz = targetPos[2] - a->pos[2];
    float dist = (a->plane == RLIA_PLANE_3D)
               ? sqrtf(dx*dx + dy*dy + dz*dz)
               : sqrtf(dx*dx + dy*dy);
    if (dist > range || dist < 1e-6f) return false;
    if (fovDeg >= 180.0f) return true;
    float angTo = (a->plane == RLIA_PLANE_3D)
                ? atan2f(dz, dx)
                : atan2f(dy, dx);
    float diff = rlia_fabsf(rlia_wrapAngle(angTo - a->heading));
    return diff <= fovDeg * (RLIA_PI / 180.0f) * 0.5f;
}

/* ------------------- steering ------------------------------------- */
static void rlia_steer(RLIA_Agent *a, float desiredDir, float dt, float speedScale) {
    float turn = rlia_wrapAngle(desiredDir - a->heading);
    float maxTurn = a->turnRate * dt;
    if (turn >  maxTurn) turn =  maxTurn;
    if (turn < -maxTurn) turn = -maxTurn;
    a->heading = rlia_wrapAngle(a->heading + turn);
    float speed = a->maxSpeed * speedScale;
    a->vel[0] = cosf(a->heading) * speed;
    if (a->plane == RLIA_PLANE_2D) {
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

void RLIA_Tick(float dt) {
    if (dt <= 0) return;
    rlia_tick_count++;
    bool think = (rlia_tick_count % (1 << (3 - rlia_quality))) == 0;
    for (int i = 0; i < rlia_count; i++) {
        RLIA_Agent *a = &g_agents[i];
        if (a->alarmTimer > 0.0f) {
            a->alarmTimer -= dt;
            if (a->alarmTimer < 0.0f) a->alarmTimer = 0.0f;
        }
        if (think) {
            /* --- decision por prioridades: HUIR > PERSEGUIR > ERRAR --- */
            bool is3D = a->plane == RLIA_PLANE_3D;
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
            if (alarmed)                                       a->state = RLIA_FLEE;
            else if (dThreat >= 0 && dThreat <= a->panicRange) a->state = RLIA_FLEE;
            else if (dTarget >= 0 && dTarget <= a->seeRange &&
                     RLIA_CanSee(i, a->target, a->seeRange, a->seeFovDeg))
                                                               a->state = RLIA_SEEK;
            else if (a->wanderEnabled)                          a->state = RLIA_WANDER;
            else                                                a->state = RLIA_IDLE;
        }
        switch (a->state) {
        case RLIA_FLEE: {
            const float *tp = (a->alarmTimer > 0.0f) ? a->alarmThreat
                                                     : a->threat;
            if (a->plane == RLIA_PLANE_3D) {
                float dir = atan2f(a->pos[2]-tp[2],
                                   a->pos[0]-tp[0]);
                rlia_steer(a, dir, dt, 1.0f);
                float vy = (a->pos[1]-tp[1]) * 3.0f;
                float vmax = a->maxSpeed * 0.6f;
                if (vy >  vmax) vy =  vmax;
                if (vy < -vmax) vy = -vmax;
                a->vel[1] = vy;
            } else {
                float dir = atan2f(a->pos[1]-tp[1],
                                   a->pos[0]-tp[0]);
                rlia_steer(a, dir, dt, 1.0f);
            }
            break;
        }
        case RLIA_SEEK: {
            float dx = a->target[0]-a->pos[0], dy = a->target[1]-a->pos[1];
            float dist = sqrtf(dx*dx+dy*dy);
            float dist3 = dist;
            if (a->plane == RLIA_PLANE_3D) {
                float dz = a->target[2]-a->pos[2];
                dist3 = sqrtf(dx*dx + dy*dy + dz*dz);
            }
            if (dist3 <= a->arriveRadius) {
                a->vel[0] = a->vel[1] = a->vel[2] = 0.0f;
                break;
            }
            if (a->plane == RLIA_PLANE_3D) dy = a->target[2]-a->pos[2];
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
            rlia_steer(a, dir, dt, scale);
            if (a->plane == RLIA_PLANE_3D) {
                /* deriva vertical amortiguada hacia la altura del objetivo */
                float vy = (a->target[1] - a->pos[1]) * 3.0f;
                float vmax = a->maxSpeed * 0.6f;
                if (vy >  vmax) vy =  vmax;
                if (vy < -vmax) vy = -vmax;
                a->vel[1] = vy;
            }
            break;
        }
        case RLIA_WANDER: {
            a->wanderPhase += dt * a->wanderFreq * RLIA_TAU;
            float jitter = rlia_noise3((uint32_t)(i + 1), a->wanderPhase) * a->wanderAmp;
            rlia_steer(a, a->heading + jitter, dt, 1.0f);
            break;
        }
        default: {
            /* IDLE: frenado exponencial. Sin esto el agente conserva la
             * ultima velocidad del estado anterior y sale disparado. */
            float d = 1.0f - 8.0f * dt;
            if (d < 0.0f) d = 0.0f;
            a->vel[0] *= d;
            a->vel[1] *= d;
            if (a->plane == RLIA_PLANE_3D) a->vel[2] *= d;
            break;
        }
        }
        /* separacion: empuje de velocidad con clamp, luego se limpia */
        if (a->sepStrength > 0.0f) {
            float vmax = a->maxSpeed * a->sepStrength;
            float vx = a->sepPush[0] * vmax, vy = a->sepPush[1] * vmax,
                  vz = a->sepPush[2] * vmax;
            a->vel[0] += vx; a->vel[1] += vy;
            if (a->plane == RLIA_PLANE_3D) a->vel[2] += vz;
            a->sepPush[0] = a->sepPush[1] = a->sepPush[2] = 0.0f;
            a->sepStrength = 0.0f;
        }
        /* integrar */
        a->pos[0] += a->vel[0] * dt;
        a->pos[1] += a->vel[1] * dt;
        if (a->plane == RLIA_PLANE_3D) a->pos[2] += a->vel[2] * dt;
    }
}

#else /* RLIA_DISABLED: stubs vacios */

int      RLIA_Init(uint32_t seed) { (void)seed; return 0; }
void     RLIA_Shutdown(void) {}
int      RLIA_AddAgent(const RLIA_AgentCfg *cfg) { (void)cfg; return -1; }
int      RLIA_AgentCount(void) { return 0; }
void     RLIA_SetTarget(int id, const float pos[3]) { (void)id; (void)pos; }
void     RLIA_SetThreat(int id, const float pos[3]) { (void)id; (void)pos; }
void     RLIA_SetThreatActive(int id, bool active) { (void)id; (void)active; }
void     RLIA_SetParams(int id, const RLIA_AgentCfg *cfg) { (void)id; (void)cfg; }
void     RLIA_SetPos(int id, const float pos[3]) { (void)id; (void)pos; }
void     RLIA_SetQuality(int q) { (void)q; }
void     RLIA_Separate(int id, const int *o, int n, float r, float s) { (void)id;(void)o;(void)n;(void)r;(void)s; }
void     RLIA_SetAlarm(int originId, const int *h, int n, float r, float s) { (void)originId;(void)h;(void)n;(void)r;(void)s; }
void     RLIA_Tick(float dt) { (void)dt; }
const float *RLIA_GetPos(int id) { (void)id; static const float z[3]={0,0,0}; return z; }
const float *RLIA_GetVel(int id) { (void)id; static const float z[3]={0,0,0}; return z; }
RLIA_State  RLIA_GetState(int id) { (void)id; return RLIA_IDLE; }
const char *RLIA_StateName(int id) { (void)id; return "IDLE"; }
int      RLIA_NearestVisible(int id, const float *p, int n) { (void)id;(void)p;(void)n; return -1; }
bool     RLIA_CanSee(int id, const float targetPos[3], float range, float fovDeg) {
    (void)id; (void)targetPos; (void)range; (void)fovDeg; return false;
}

#endif /* RLIA_DISABLED */
