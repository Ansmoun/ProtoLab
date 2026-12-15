/* gevent — núcleo del módulo 10 (Eventos). Diseño: docs/MOTOR.md. */

#include "gevent.h"

#include <stdlib.h>
#include <string.h>

#define GEV_DEF_SUBS 64
#define GEV_DEF_QUEUE 128
#define GEV_DEF_DEPTH 1

typedef struct {
    char evento[GEV_MAX_NAME + 1];
    GEVCallback fn;
    void* userData;
    int prioridad;
    float cooldownMs;
    float restanteMs;
    bool once;
    bool active;
    uint32_t generation;
    uint32_t lastMsg; /* marca: ya disparó en el mensaje actual */
} GevSub;

typedef struct {
    uint32_t subIndex;   /* candidato al pase (validado por generación) */
    uint32_t generation;
    const char* nombre;
    void* payload;
    uint32_t tag;
} GevQueued;

/* El despacho de un evento encolado recorre TODOS los suscriptores vivos
 * cuyo nombre coincida (la cola guarda la COPIA del nombre para que el
 * consumidor no tenga que mantener el payload vivo). */
typedef struct {
    char evento[GEV_MAX_NAME + 1];
    void* payload;
    uint32_t tag;
} GevMsg;

static GevSub* g_subs;
static uint32_t g_subCap, g_subCount;
static GevMsg* g_queue;
static uint32_t g_queueCap, g_queueHead, g_queueTail, g_queueLen;
static uint32_t g_maxPerTick;
static uint32_t g_maxDepth;
static bool g_inited;
static uint32_t g_nowDepth;
static uint32_t g_msgCounter; /* identificador del despacho en curso */
static GEVStats g_stats;

static bool name_valid(const char* n) {
    if (!n || n[0] == '\0') return false;
    return strlen(n) <= GEV_MAX_NAME;
}

/* ---------------- ciclo de vida --------------------------------------- */

GEVResult GEV_Init(const GEVConfig* cfg) {
    if (g_inited) GEV_Shutdown();

    GEVConfig def;
    if (!cfg) {
        def.maxSubscribers = 0;
        def.maxQueue = 0;
        def.maxPerTick = 0;
        def.maxDepth = 0;
        cfg = &def;
    }
    g_subCap = cfg->maxSubscribers ? cfg->maxSubscribers : GEV_DEF_SUBS;
    g_queueCap = cfg->maxQueue ? cfg->maxQueue : GEV_DEF_QUEUE;
    g_maxPerTick = cfg->maxPerTick;
    g_maxDepth = cfg->maxDepth ? cfg->maxDepth : GEV_DEF_DEPTH;

    g_subs = (GevSub*)calloc(g_subCap, sizeof(GevSub));
    g_queue = (GevMsg*)calloc(g_queueCap, sizeof(GevMsg));
    if (!g_subs || !g_queue) {
        GEV_Shutdown();
        return GEV_ERR_ARG;
    }
    g_subCount = 0;
    g_queueHead = g_queueTail = g_queueLen = 0;
    g_inited = true;
    g_nowDepth = 0;
    memset(&g_stats, 0, sizeof g_stats);
    return GEV_OK;
}

void GEV_Shutdown(void) {
    free(g_subs);
    free(g_queue);
    g_subs = NULL;
    g_queue = NULL;
    g_subCap = g_subCount = 0;
    g_queueCap = g_queueHead = g_queueTail = g_queueLen = 0;
    g_inited = false;
    memset(&g_stats, 0, sizeof g_stats);
}

const GEVStats* GEV_GetStats(void) {
    g_stats.subscribers = g_subCount;
    return &g_stats;
}

/* ---------------- suscripción ------------------------------------------ */

static int sub_add(const char* evento, GEVCallback fn, void* userData,
                   int prioridad, bool once) {
    if (!g_inited) return -1;
    if (!name_valid(evento) || !fn) return -1;
    if (g_subCount >= g_subCap) return -1;
    GevSub* s = &g_subs[g_subCount];
    memset(s, 0, sizeof *s);
    strcpy(s->evento, evento);
    s->fn = fn;
    s->userData = userData;
    s->prioridad = prioridad;
    s->once = once;
    s->active = true;
    s->generation = 1;
    return (int)g_subCount++;
}

int GEV_On(const char* evento, GEVCallback fn, void* userData,
           int prioridad) {
    return sub_add(evento, fn, userData, prioridad, false);
}

int GEV_OnOnce(const char* evento, GEVCallback fn, void* userData,
               int prioridad) {
    return sub_add(evento, fn, userData, prioridad, true);
}

GEVResult GEV_SetCooldown(int id, float ms) {
    if (!g_inited) return GEV_ERR_STATE;
    if (id < 0 || (uint32_t)id >= g_subCount) return GEV_ERR_NOT_FOUND;
    if (ms < 0.0f) return GEV_ERR_ARG;
    g_subs[id].cooldownMs = ms;
    g_subs[id].restanteMs = 0.0f;
    return GEV_OK;
}

GEVResult GEV_Off(int id) {
    if (!g_inited) return GEV_ERR_STATE;
    if (id < 0 || (uint32_t)id >= g_subCount) return GEV_ERR_NOT_FOUND;
    if (!g_subs[id].active) return GEV_ERR_NOT_FOUND;
    g_subs[id].active = false; /* desconexión segura: el pase lo salta */
    g_stats.subscribers--;
    return GEV_OK;
}

int GEV_Find(const char* evento) {
    if (!g_inited || !evento) return -1;
    for (uint32_t i = 0; i < g_subCount; i++)
        if (g_subs[i].active && strcmp(g_subs[i].evento, evento) == 0)
            return (int)i;
    return -1;
}

/* ---------------- emisión ---------------------------------------------- */

static GevMsg* queue_push(void) {
    if (g_queueLen >= g_queueCap) return NULL;
    GevMsg* m = &g_queue[g_queueTail];
    g_queueTail = (g_queueTail + 1) % g_queueCap;
    g_queueLen++;
    return m;
}

static bool queue_pop(GevMsg* out) {
    if (g_queueLen == 0) return false;
    *out = g_queue[g_queueHead];
    g_queueHead = (g_queueHead + 1) % g_queueCap;
    g_queueLen--;
    return true;
}

static void dispatch_to_subs(const char* evento, void* payload,
                             uint32_t tag) {
    uint32_t msgId = ++g_msgCounter;
    GEVEvent ev;
    ev.nombre = evento;
    ev.payload = payload;
    ev.tag = tag;
    /* pase por prioridad descendente; a igualdad, FIFO (índice de
     * suscripción). Selección por escaneo: O(subs) por evento, sin
     * estructuras dinámicas — presupuesto de la era. */
    for (;;) {
        GevSub* best = NULL;
        for (uint32_t i = 0; i < g_subCount; i++) {
            GevSub* s = &g_subs[i];
            if (!s->active) continue;
            if (s->lastMsg == msgId) continue; /* ya disparó en este mensaje */
            if (strcmp(s->evento, evento) != 0) continue;
            if (s->restanteMs > 0.0f) { /* cooldown: salta sin consumir */
                g_stats.skipped++;
                continue;
            }
            if (!best) {
                best = s;
                continue;
            }
            if (s->prioridad > best->prioridad) best = s;
        }
        if (!best) break;
        best->lastMsg = msgId;
        if (best->cooldownMs > 0.0f) best->restanteMs = best->cooldownMs;
        if (best->once) {
            best->active = false;
            g_stats.subscribers--;
        }
        g_stats.dispatched++;
        best->fn(&ev, best->userData);
    }
}

static GEVResult emit_common(const char* evento, void* payload, uint32_t tag,
                             bool now) {
    if (!g_inited) return GEV_ERR_STATE;
    if (!name_valid(evento)) return GEV_ERR_ARG;
    g_stats.emitted++;
    if (now && g_nowDepth < g_maxDepth) {
        g_nowDepth++;
        dispatch_to_subs(evento, payload, tag);
        g_nowDepth--;
        return GEV_OK;
    }
    GevMsg* m = queue_push();
    if (!m) {
        g_stats.drops++;
        return GEV_ERR_FULL;
    }
    strcpy(m->evento, evento);
    m->payload = payload;
    m->tag = tag;
    return GEV_OK;
}

GEVResult GEV_Emit(const char* evento, void* payload, uint32_t tag) {
    return emit_common(evento, payload, tag, false);
}

GEVResult GEV_EmitNow(const char* evento, void* payload, uint32_t tag) {
    return emit_common(evento, payload, tag, true);
}

uint32_t GEV_Pending(void) {
    return g_queueLen;
}

/* ---------------- tick: el punto fijo del frame ------------------------ */

void GEV_Tick(float deltaMs) {
    if (!g_inited) return;
    if (deltaMs < 0.0f) deltaMs = 0.0f;
    for (uint32_t i = 0; i < g_subCount; i++) {
        GevSub* s = &g_subs[i];
        if (s->restanteMs > 0.0f) {
            s->restanteMs -= deltaMs;
            if (s->restanteMs < 0.0f) s->restanteMs = 0.0f;
        }
    }
    /* presupuesto congelado al ENTRAR: lo encolado DURANTE el tick espera
     * al siguiente (cadenas de Doom: un paso por frame, determinista) */
    uint32_t iniciales = g_queueLen;
    uint32_t presupuesto = iniciales;
    if (g_maxPerTick && g_maxPerTick < presupuesto) presupuesto = g_maxPerTick;
    GevMsg m;
    while (presupuesto-- > 0 && queue_pop(&m)) {
        g_nowDepth = g_maxDepth; /* dentro del tick, EmitNow permitido */
        dispatch_to_subs(m.evento, m.payload, m.tag);
        g_nowDepth = 0;
    }
}
