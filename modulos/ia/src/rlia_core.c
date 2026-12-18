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
static int rlia_high = 0;         /* high-water de ids asignados         */
static int rlia_live = 0;         /* agentes VIVOS (semantica AgentCount)*/
/* free-list de indices (v0.5): ids estables, sin swap-with-last */
static int g_free[RLIA_MAX_AGENTS];
static int g_freeN;
/* spawns deferidos (v0.5, D11): FIFO que el Tick drena */
static RLIA_AgentCfg g_spawnQ[RLIA_MAX_SPAWNS];
static int g_spawnN;
static int g_dropped;
/* GOAP (v0.5): acciones como dato + nodos del planificador en fijo */
typedef struct { uint32_t pre, post; int cost; bool used; } RliaAction;
static RliaAction g_act[RLIA_GOAP_MAX_ACTIONS];
typedef struct {
    uint32_t mask;
    int      cost;
    int      parent;
    int      slot;
    int      depth;
    bool     open;      /* sin expandir */
} RliaNode;
static RliaNode g_nodes[RLIA_GOAP_MAX_NODES];
static int g_nodesN;
/* dominancia por mascara: tabla fija open-addressing */
typedef struct { uint32_t mask; int cost; bool used; } RliaSeen;
#define RLIA_GOAP_SEEN 512
static RliaSeen g_seen[RLIA_GOAP_SEEN];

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
    /* pase F0 v0.5.0: seguimiento de waypoints (gnav produce, ia consume) */
    bool     hasPath;
    int      pathI, pathN;
    float    pathArrive;
    int16_t  pathX[RLIA_MAX_WAYPOINTS], pathY[RLIA_MAX_WAYPOINTS];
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
    rlia_high = 0;
    rlia_live = 0;
    g_freeN = 0;
    g_spawnN = 0;
    g_dropped = 0;
    rlia_quality = 3;
    memset(g_act, 0, sizeof(g_act));
    memset(g_nodes, 0, sizeof(g_nodes));
    g_nodesN = 0;
    memset(g_seen, 0, sizeof(g_seen));
    memset(g_agents, 0, sizeof(g_agents));
    return 0;
}

void RLIA_Shutdown(void) {
    memset(g_agents, 0, sizeof(g_agents));
    rlia_high = 0;
    rlia_live = 0;
    g_freeN = 0;
    g_spawnN = 0;
    g_dropped = 0;
}

static int rlia_make_agent(int id, const RLIA_AgentCfg *cfg) {
    RLIA_Agent *a = &g_agents[id];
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

int RLIA_AddAgent(const RLIA_AgentCfg *cfg) {
    if (!cfg || rlia_live >= RLIA_MAX_AGENTS) return -1;
    int id;
    if (g_freeN > 0) {
        id = g_free[--g_freeN];          /* reciclaje D11: sin realloc */
    } else {
        if (rlia_high >= RLIA_MAX_AGENTS) return -1;
        id = rlia_high++;
    }
    rlia_make_agent(id, cfg);
    rlia_live++;
    return id;
}

int RLIA_AgentCount(void) { return rlia_live; }

/* --- v0.5: spawns deferidos + despawn (pool D11) ------------------ */

int RLIA_QueueSpawn(const RLIA_AgentCfg *cfg) {
    if (!cfg || g_spawnN >= RLIA_MAX_SPAWNS) return 0;
    g_spawnQ[g_spawnN++] = *cfg;
    return 1;
}

bool RLIA_Despawn(int id) {
    if (id < 0 || id >= rlia_high) return false;
    RLIA_Agent *a = &g_agents[id];
    if (!a->used || a->magic != RLIA_MAGIC) return false;
    a->used = false;
    a->magic = 0;
    if (g_freeN < RLIA_MAX_AGENTS) g_free[g_freeN++] = id;
    rlia_live--;
    return true;
}

int RLIA_SpawnPending(void) { return g_spawnN; }
int RLIA_DroppedSpawns(void) { return g_dropped; }

/* drenaje FIFO de la cola de spawns: determinista, en orden de llegada */
static void rlia_drain_spawns(void) {
    while (g_spawnN > 0) {
        RLIA_AgentCfg cfg = g_spawnQ[0];
        memmove(g_spawnQ, g_spawnQ + 1, (size_t)(g_spawnN - 1) * sizeof(RLIA_AgentCfg));
        g_spawnN--;
        if (rlia_live >= RLIA_MAX_AGENTS) { g_dropped++; continue; }
        int id;
        if (g_freeN > 0) id = g_free[--g_freeN];
        else if (rlia_high < RLIA_MAX_AGENTS) id = rlia_high++;
        else { g_dropped++; continue; }
        rlia_make_agent(id, &cfg);
        rlia_live++;
    }
}

void RLIA_SetTarget(int id, const float pos[3]) {
    if (id < 0 || id >= rlia_high || !g_agents[id].used || !pos) return;
    memcpy(g_agents[id].target, pos, sizeof(g_agents[id].target));
}

void RLIA_SetThreat(int id, const float pos[3]) {
    if (id < 0 || id >= rlia_high || !g_agents[id].used || !pos) return;
    memcpy(g_agents[id].threat, pos, sizeof(g_agents[id].threat));
}

void RLIA_SetThreatActive(int id, bool active) {
    if (id < 0 || id >= rlia_high || !g_agents[id].used) return;
    g_agents[id].threatActive = active;
}

void RLIA_SetParams(int id, const RLIA_AgentCfg *cfg) {
    if (id < 0 || id >= rlia_high || !g_agents[id].used || !cfg) return;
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
    if (id < 0 || id >= rlia_high || !g_agents[id].used || !pos) return;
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
    if (id < 0 || id >= rlia_high || !g_agents[id].used) return RLIA_IDLE;
    return g_agents[id].state;
}
const char *RLIA_StateName(int id) {
    if (id < 0 || id >= rlia_high || !g_agents[id].used) return "IDLE";
    return k_stateNames[g_agents[id].state];
}
const float *RLIA_GetPos(int id) {
    static const float zero[3] = {0,0,0};
    if (id < 0 || id >= rlia_high || !g_agents[id].used) return zero;
    return g_agents[id].pos;
}
const float *RLIA_GetVel(int id) {
    static const float zero[3] = {0,0,0};
    if (id < 0 || id >= rlia_high || !g_agents[id].used) return zero;
    return g_agents[id].vel;
}

/* ------------------- percepcion pura ------------------------------ */
void RLIA_Separate(int id, const int *otherIds, int n,
                   float radius, float strength) {
    if (id < 0 || id >= rlia_high || !g_agents[id].used) return;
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
        if (o < 0 || o >= rlia_high || !g_agents[o].used || o == id) continue;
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
    if (originId < 0 || originId >= rlia_high || !g_agents[originId].used) return;
    const RLIA_Agent *o = &g_agents[originId];
    if (!o->used || !o->threatActive) return;
    if (!hearerIds || n <= 0 || radius <= 0.0f || seconds <= 0.0f) return;
    for (int k = 0; k < n; k++) {
        int h = hearerIds[k];
        if (h < 0 || h >= rlia_high || !g_agents[h].used || h == originId) continue;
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
    if (id < 0 || id >= rlia_high || !g_agents[id].used || !positions || n <= 0) return -1;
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
    if (id < 0 || id >= rlia_high || !g_agents[id].used || !targetPos) return false;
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
    rlia_drain_spawns();
    for (int i = 0; i < rlia_high; i++) {
        RLIA_Agent *a = &g_agents[i];
        if (!a->used) continue;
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
            if (alarmed) {
                a->state = RLIA_FLEE;
                a->hasPath = false;          /* el panico no sigue ruta */
            } else if (dThreat >= 0 && dThreat <= a->panicRange) {
                a->state = RLIA_FLEE;
                a->hasPath = false;
            } else if (a->hasPath) {
                /* v0.5: camino activo manda sobre percepcion del target
                 * (gnav decidio la ruta; ia la sigue) */
                a->state = RLIA_SEEK;
            } else if (dTarget >= 0 && dTarget <= a->seeRange &&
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
            /* v0.5: con camino activo el objetivo EFECTIVO es el waypoint
             * actual (XY en 2D; X,Z en 3D — Y sigue siendo la altura del
             * target externo) y el arrive es el del camino. */
            float tx = a->target[0], ty = a->target[1], tz = a->target[2];
            float arrive = a->arriveRadius;
            if (a->hasPath) {
                tx = (float)a->pathX[a->pathI];
                ty = (float)a->pathY[a->pathI];
                if (a->plane == RLIA_PLANE_3D) {
                    tz = ty;                 /* waypoint = (X,Z) */
                    ty = a->target[1];
                }
                if (a->pathArrive > 0.0f) arrive = a->pathArrive;
            }
            float dx = tx-a->pos[0], dy = ty-a->pos[1];
            float dz = tz-a->pos[2];
            float distPlanar = (a->plane == RLIA_PLANE_3D)
                             ? sqrtf(dx*dx + dz*dz)   /* plano del rumbo XZ */
                             : sqrtf(dx*dx + dy*dy);
            float dist = (a->plane == RLIA_PLANE_3D)
                       ? sqrtf(dx*dx + dy*dy + dz*dz)
                       : distPlanar;
            if (a->hasPath && distPlanar <= arrive) {
                /* waypoint alcanzado: avanzar (o terminar el camino) */
                a->pathI++;
                if (a->pathI >= a->pathN) a->hasPath = false;
                break;
            }
            if (!a->hasPath && dist <= arrive) {
                a->vel[0] = a->vel[1] = a->vel[2] = 0.0f;
                break;
            }
            float dir = (a->plane == RLIA_PLANE_3D) ? atan2f(dz, dx)
                                                    : atan2f(dy, dx);
            /* arrive: frena al acercarse */
            float scale = dist < (arrive * 4.0f)
                        ? dist / (arrive * 4.0f) : 1.0f;
            /* anti-orbita: dentro del radio de giro (v/w) el agente no
             * puede apuntar al objetivo y lo orbita para siempre; freno
             * cuadratico encoge el radio de giro por debajo de dist y
             * la orbita se vuelve espiral hacia dentro. */
            float turnR = (a->turnRate > 0.0f) ? a->maxSpeed / a->turnRate : 0.0f;
            if (turnR > 0.0f && dist < turnR) {
                float s2 = (dist / turnR) * (dist / turnR);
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


/* ------------------- v0.5: path/oido/goap -------------------------- */

int RLIA_SetPath(int id, const int16_t *xy, int n, float arriveDist) {
    if (xy == NULL) return -2;
    if (id < 0 || id >= rlia_high || !g_agents[id].used) return 0;
    if (n <= 0 || n > RLIA_MAX_WAYPOINTS || arriveDist < 0.0f) return 0;
    RLIA_Agent *a = &g_agents[id];
    for (int i = 0; i < n; i++) {
        a->pathX[i] = xy[i * 2];
        a->pathY[i] = xy[i * 2 + 1];
    }
    a->pathI = 0;
    a->pathN = n;
    a->pathArrive = arriveDist;
    a->hasPath = true;
    return 1;
}

int RLIA_PathLeft(int id) {
    if (id < 0 || id >= rlia_high || !g_agents[id].used) return -1;
    const RLIA_Agent *a = &g_agents[id];
    return a->hasPath ? a->pathN - a->pathI : -1;
}

void RLIA_ClearPath(int id) {
    if (id < 0 || id >= rlia_high || !g_agents[id].used) return;
    g_agents[id].hasPath = false;
}

bool RLIA_CanHear(int id, const float pos[3], float range) {
    if (id < 0 || id >= rlia_high || !g_agents[id].used || !pos) return false;
    const RLIA_Agent *a = &g_agents[id];
    if (range < 0.0f) return false;
    float dx = pos[0] - a->pos[0];
    float dy = pos[1] - a->pos[1];
    if (a->plane == RLIA_PLANE_3D) {
        float dz = pos[2] - a->pos[2];
        return sqrtf(dx*dx + dy*dy + dz*dz) <= range;   /* oye alturas */
    }
    return sqrtf(dx*dx + dy*dy) <= range;
}

/* --- GOAP: A* sobre mascaras, dominancia, cero malloc --------------- */

int RLIA_GoapDefine(int slot, uint32_t pre, uint32_t post, int cost) {
    if (slot < 0 || slot >= RLIA_GOAP_MAX_ACTIONS || cost < 1) return 0;
    g_act[slot].pre = pre;
    g_act[slot].post = post;
    g_act[slot].cost = cost;
    g_act[slot].used = true;
    return 1;
}

static unsigned int rlia_seen_hash(uint32_t m) {
    return (m * 2654435761u) & (RLIA_GOAP_SEEN - 1);
}

/* true si la mascara ya se vio con coste <= c (dominada); si se ve con
 * coste menor, actualiza y deja seguir (re-exploracion honesta). */
static bool rlia_seen_dominated(uint32_t m, int c) {
    unsigned int h = rlia_seen_hash(m);
    for (int i = 0; i < RLIA_GOAP_SEEN; i++) {
        RliaSeen *e = &g_seen[(h + (unsigned)i) & (RLIA_GOAP_SEEN - 1)];
        if (!e->used) { e->used = true; e->mask = m; e->cost = c; return false; }
        if (e->mask == m) {
            if (e->cost <= c) return true;
            e->cost = c;                 /* mejor coste: re-explorar */
            return false;
        }
    }
    return true;   /* tabla llena: conservador (nunca pierde planes por
                      la tabla: sin dominancia se re-explora) — con 512
                      entradas y 256 nodos no ocurre */
}

int RLIA_GoapPlan(uint32_t start, uint32_t goal,
                  RLIA_GoapStep *out, int maxOut) {
    if (out == NULL) return -2;
    if ((start & goal) == goal) return 0;
    g_nodesN = 0;
    memset(g_seen, 0, sizeof(g_seen));
    g_nodes[g_nodesN++] = (RliaNode){ start, 0, -1, -1, 0, true };
    (void)rlia_seen_dominated(start, 0);
    while (g_nodesN > 0) {
        /* el abierto NO expandido de menor coste; empate = orden de
         * insercion (determinista) */
        int cur = -1;
        for (int i = 0; i < g_nodesN; i++) {
            if (!g_nodes[i].open) continue;
            if (cur < 0 || g_nodes[i].cost < g_nodes[cur].cost) cur = i;
        }
        if (cur < 0) break;
        RliaNode node = g_nodes[cur];
        /* goal al EXPANDIR el nodo de coste minimo: plan OPTIMO
         * (generarlo antes no garantiza coste minimo) */
        if ((node.mask & goal) == goal) {
            int path[RLIA_GOAP_MAX_DEPTH];
            int n = 0;
            int at = cur;
            while (at > 0) {
                path[n++] = g_nodes[at].slot;
                at = g_nodes[at].parent;
            }
            if (maxOut < n) return -2;
            int costSoFar = 0;
            for (int k = 0; k < n; k++) {
                int sl = path[n - 1 - k];
                costSoFar += g_act[sl].cost;
                out[k] = (RLIA_GoapStep){ sl, g_act[sl].pre,
                                          g_act[sl].post, costSoFar };
            }
            return n;
        }
        g_nodes[cur].open = false;
        if (node.depth >= RLIA_GOAP_MAX_DEPTH) continue;
        for (int slot = 0; slot < RLIA_GOAP_MAX_ACTIONS; slot++) {
            if (!g_act[slot].used) continue;
            if ((node.mask & g_act[slot].pre) != g_act[slot].pre) continue;
            uint32_t nm = node.mask | g_act[slot].post;
            int ncost = node.cost + g_act[slot].cost;
            if (rlia_seen_dominated(nm, ncost)) continue;
            if (g_nodesN >= RLIA_GOAP_MAX_NODES) return -1;   /* presupuesto */
            g_nodes[g_nodesN++] = (RliaNode){ nm, ncost, cur, slot,
                                              node.depth + 1, true };
        }
    }
    return -1;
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
int      RLIA_GoapDefine(int slot, uint32_t pre, uint32_t post, int cost)
    { (void)slot; (void)pre; (void)post; (void)cost; return 0; }
int      RLIA_GoapPlan(uint32_t start, uint32_t goal, RLIA_GoapStep *out, int maxOut)
    { (void)start; (void)goal; (void)out; (void)maxOut; return -2; }
int      RLIA_SetPath(int id, const int16_t *xy, int n, float arriveDist)
    { (void)id; (void)xy; (void)n; (void)arriveDist; return 0; }
int      RLIA_PathLeft(int id) { (void)id; return -1; }
void     RLIA_ClearPath(int id) { (void)id; }
bool     RLIA_CanHear(int id, const float pos[3], float range)
    { (void)id; (void)pos; (void)range; return false; }
int      RLIA_QueueSpawn(const RLIA_AgentCfg *cfg) { (void)cfg; return 0; }
bool     RLIA_Despawn(int id) { (void)id; return false; }
int      RLIA_SpawnPending(void) { return 0; }
int      RLIA_DroppedSpawns(void) { return 0; }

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
