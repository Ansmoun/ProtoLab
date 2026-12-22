/* gevent — núcleo del módulo 10 (Eventos). Diseño: docs/ENGINE.md. */

#include "gevent.h"

#include <stdlib.h>
#include <string.h>

#define GEV_DEF_SUBS 64
#define GEV_DEF_QUEUE 128
#define GEV_DEF_DEPTH 1
#define GEV_DEF_TRIGGERS 32

typedef struct {
    char event[GEV_MAX_NAME + 1];
    GEVCallback fn;
    void* userData;
    int priority;
    float cooldownMs;
    float remainingMs;
    bool once;
    bool active;
    uint32_t generation;
    uint32_t lastMsg; /* marca: ya disparó en el mensaje actual */
    uint32_t tagFilter; /* F0: solo pasa (tag & mask) == tagFilter */
    uint32_t tagMask;   /* 0 = sin filtro (pasa todo) */
} GevSub;

typedef struct {
    uint32_t subIndex;   /* candidato al pase (validado por generación) */
    uint32_t generation;
    const char* name;
    void* payload;
    uint32_t tag;
} GevQueued;

/* El despacho de un evento encolado recorre TODOS los suscriptores vivos
 * cuyo nombre coincida (la cola guarda la COPIA del nombre para que el
 * consumidor no tenga que mantener el payload vivo). */
typedef struct {
    char event[GEV_MAX_NAME + 1];
    void* payload;
    uint32_t tag;
} GevMsg;

typedef struct {
    char entrada[GEV_MAX_NAME + 1];
    char salida[GEV_MAX_NAME + 1]; /* vacía = sin acción por defecto */
    GEVCallback fn;
    void* userData;
    uint32_t veces;
    uint32_t windowMs;
    float remainingWindowMs;
    uint32_t contador;
    int priority;
    bool active;
} GevTrigger;

static GevSub* g_subs;
static uint32_t g_subCap, g_subCount;
static GevTrigger* g_triggers;
static uint32_t g_triggerCap, g_triggerCount;
static uint32_t* g_feedOrder; /* índices de triggers que casan con el msg */
static GevMsg* g_queue;
static uint32_t g_queueCap, g_queueHead, g_queueTail, g_queueLen;
static uint32_t g_maxPerTick;
static uint32_t g_maxDepth;
static bool g_inited;
static uint32_t g_nowDepth;
static uint32_t g_msgCounter; /* identificador del despacho en curso */
static GEVStats g_stats;

/* F0: tráfico por evento (tabla fija, primera aparición) */
static GEVTraffic g_traffic[GEV_TRAFFIC_MAX];
static uint32_t g_trafficCount;

static GEVTraffic* traffic_slot(const char* event) {
    for (uint32_t i = 0; i < g_trafficCount; i++) {
        if (strcmp(g_traffic[i].name, event) == 0) return &g_traffic[i];
    }
    if (g_trafficCount >= GEV_TRAFFIC_MAX) return NULL; /* llena: no rastrea */
    GEVTraffic* t = &g_traffic[g_trafficCount++];
    memset(t, 0, sizeof *t);
    strcpy(t->name, event);
    return t;
}

static bool name_valid(const char* n) {
    if (!n || n[0] == '\0') return false;
    return strlen(n) <= GEV_MAX_NAME;
}

/* ---------------- ciclo de vida --------------------------------------- */

GEVResult GEV_Init(const GEVConfig* cfg) {
    if (g_inited) GEV_Shutdown();

    GEVConfig def;
    if (!cfg) {
        memset(&def, 0, sizeof def);
        cfg = &def;
    }
    g_subCap = cfg->maxSubscribers ? cfg->maxSubscribers : GEV_DEF_SUBS;
    g_queueCap = cfg->maxQueue ? cfg->maxQueue : GEV_DEF_QUEUE;
    g_triggerCap = cfg->maxTriggers ? cfg->maxTriggers : GEV_DEF_TRIGGERS;
    g_feedOrder = NULL;
    g_maxPerTick = cfg->maxPerTick;
    g_maxDepth = cfg->maxDepth ? cfg->maxDepth : GEV_DEF_DEPTH;

    g_subs = (GevSub*)calloc(g_subCap, sizeof(GevSub));
    g_queue = (GevMsg*)calloc(g_queueCap, sizeof(GevMsg));
    g_triggers = (GevTrigger*)calloc(g_triggerCap, sizeof(GevTrigger));
    g_feedOrder = (uint32_t*)calloc(g_triggerCap, sizeof(uint32_t));
    if (!g_subs || !g_queue || !g_triggers || !g_feedOrder) {
        GEV_Shutdown();
        return GEV_ERR_ARG;
    }
    g_subCount = 0;
    g_triggerCount = 0;
    g_queueHead = g_queueTail = g_queueLen = 0;
    g_inited = true;
    g_nowDepth = 0;
    memset(&g_stats, 0, sizeof g_stats);
    memset(g_traffic, 0, sizeof g_traffic);
    g_trafficCount = 0;
    return GEV_OK;
}

void GEV_Shutdown(void) {
    free(g_subs);
    free(g_queue);
    free(g_triggers);
    free(g_feedOrder);
    g_subs = NULL;
    g_queue = NULL;
    g_triggers = NULL;
    g_feedOrder = NULL;
    g_subCap = g_subCount = 0;
    g_triggerCap = g_triggerCount = 0;
    g_queueCap = g_queueHead = g_queueTail = g_queueLen = 0;
    g_inited = false;
    memset(&g_stats, 0, sizeof g_stats);
}

const GEVStats* GEV_GetStats(void) {
    uint32_t alive = 0;
    for (uint32_t i = 0; i < g_triggerCount; i++)
        if (g_triggers[i].active) alive++;
    g_stats.subscribers = g_subCount;
    g_stats.triggers = alive;
    return &g_stats;
}

/* ---------------- F0: tráfico por evento -------------------------------- */

uint32_t GEV_TrafficCount(void) {
    return g_trafficCount;
}

const GEVTraffic* GEV_TrafficAt(uint32_t index) {
    if (index >= g_trafficCount) return NULL;
    return &g_traffic[index];
}

/* ---------------- suscripción ------------------------------------------ */

static int sub_add(const char* event, GEVCallback fn, void* userData,
                   int priority, bool once, uint32_t tag, uint32_t mask) {
    if (!g_inited) return -1;
    if (!name_valid(event) || !fn) return -1;
    if (g_subCount >= g_subCap) return -1;
    GevSub* s = &g_subs[g_subCount];
    memset(s, 0, sizeof *s);
    strcpy(s->event, event);
    s->fn = fn;
    s->userData = userData;
    s->priority = priority;
    s->once = once;
    s->tagFilter = tag;
    s->tagMask = mask;
    s->active = true;
    s->generation = 1;
    return (int)g_subCount++;
}

int GEV_On(const char* event, GEVCallback fn, void* userData,
           int priority) {
    return sub_add(event, fn, userData, priority, false, 0, 0);
}

int GEV_OnOnce(const char* event, GEVCallback fn, void* userData,
               int priority) {
    return sub_add(event, fn, userData, priority, true, 0, 0);
}

int GEV_OnTag(const char* event, GEVCallback fn, void* userData,
              int priority, uint32_t tag, uint32_t mask) {
    return sub_add(event, fn, userData, priority, false, tag, mask);
}

GEVResult GEV_SetCooldown(int id, float ms) {
    if (!g_inited) return GEV_ERR_STATE;
    if (id < 0 || (uint32_t)id >= g_subCount) return GEV_ERR_NOT_FOUND;
    if (ms < 0.0f) return GEV_ERR_ARG;
    g_subs[id].cooldownMs = ms;
    g_subs[id].remainingMs = 0.0f;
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

int GEV_Find(const char* event) {
    if (!g_inited || !event) return -1;
    for (uint32_t i = 0; i < g_subCount; i++)
        if (g_subs[i].active && strcmp(g_subs[i].event, event) == 0)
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

static void dispatch_to_subs(const char* event, void* payload,
                             uint32_t tag) {
    uint32_t msgId = ++g_msgCounter;
    GEVEvent ev;
    ev.name = event;
    ev.payload = payload;
    ev.tag = tag;
    GEVTraffic* tr = traffic_slot(event);
    /* pase por prioridad descendente; a igualdad, FIFO (índice de
     * suscripción). Selección por escaneo: O(subs) por evento, sin
     * estructuras dinámicas — presupuesto de la era. El filtro por
     * tag (F0) es parte de la suscripción: quien no pasa NO es un
     * skip, simplemente no es candidato. */
    for (;;) {
        GevSub* best = NULL;
        for (uint32_t i = 0; i < g_subCount; i++) {
            GevSub* s = &g_subs[i];
            if (!s->active) continue;
            if (s->lastMsg == msgId) continue; /* ya disparó en este mensaje */
            if (strcmp(s->event, event) != 0) continue;
            if (s->tagMask && (tag & s->tagMask) != s->tagFilter) continue;
            if (s->remainingMs > 0.0f) { /* cooldown: salta sin consumir */
                g_stats.skipped++;
                if (tr) tr->skipped++;
                continue;
            }
            if (!best) {
                best = s;
                continue;
            }
            if (s->priority > best->priority) best = s;
        }
        if (!best) break;
        best->lastMsg = msgId;
        if (best->cooldownMs > 0.0f) best->remainingMs = best->cooldownMs;
        if (best->once) {
            best->active = false;
            g_stats.subscribers--;
        }
        g_stats.dispatched++;
        if (tr) tr->dispatched++;
        best->fn(&ev, best->userData);
    }
}

static GEVResult emit_common(const char* event, void* payload, uint32_t tag,
                             bool now) {
    if (!g_inited) return GEV_ERR_STATE;
    if (!name_valid(event)) return GEV_ERR_ARG;
    g_stats.emitted++;
    GEVTraffic* tr = traffic_slot(event);
    if (tr) tr->emitted++;
    if (now && g_nowDepth < g_maxDepth) {
        g_nowDepth++;
        dispatch_to_subs(event, payload, tag);
        g_nowDepth--;
        return GEV_OK;
    }
    GevMsg* m = queue_push();
    if (!m) {
        g_stats.drops++;
        if (tr) tr->drops++;
        return GEV_ERR_FULL;
    }
    strcpy(m->event, event);
    m->payload = payload;
    m->tag = tag;
    return GEV_OK;
}

GEVResult GEV_Emit(const char* event, void* payload, uint32_t tag) {
    return emit_common(event, payload, tag, false);
}

GEVResult GEV_EmitNow(const char* event, void* payload, uint32_t tag) {
    return emit_common(event, payload, tag, true);
}

uint32_t GEV_Pending(void) {
    return g_queueLen;
}

/* ---------------- triggers declarativos --------------------------------- */

int GEV_Trigger(const GEVTriggerDef* def) {
    if (!g_inited) return -1;
    if (!def || !name_valid(def->entrada)) return -1;
    if (!def->salida && !def->fn) return -1; /* al menos una acción */
    if (def->salida && !name_valid(def->salida)) return -1;
    if (g_triggerCount >= g_triggerCap) return -1;
    GevTrigger* t = &g_triggers[g_triggerCount];
    memset(t, 0, sizeof *t);
    strcpy(t->entrada, def->entrada);
    if (def->salida) strcpy(t->salida, def->salida);
    t->fn = def->fn;
    t->userData = def->userData;
    t->veces = def->veces ? def->veces : 1;
    t->windowMs = def->windowMs;
    t->priority = def->priority;
    t->active = true;
    return (int)g_triggerCount++;
}

GEVResult GEV_TriggerOff(int id) {
    if (!g_inited) return GEV_ERR_STATE;
    if (id < 0 || (uint32_t)id >= g_triggerCount) return GEV_ERR_NOT_FOUND;
    if (!g_triggers[id].active) return GEV_ERR_NOT_FOUND;
    g_triggers[id].active = false;
    return GEV_OK;
}

uint32_t GEV_TriggerCount(void) {
    if (!g_inited) return 0;
    uint32_t alive = 0;
    for (uint32_t i = 0; i < g_triggerCount; i++)
        if (g_triggers[i].active) alive++;
    return alive;
}

/* evaluación de un mensaje contra los triggers vivos: prioridad desc y
 * FIFO a igualdad (orden construido una vez en Init, sin malloc por tick) */
static void triggers_feed(const char* event) {
    uint32_t n = 0;
    for (uint32_t i = 0; i < g_triggerCount; i++) {
        GevTrigger* t = &g_triggers[i];
        if (!t->active || strcmp(t->entrada, event) != 0) continue;
        g_feedOrder[n++] = i;
    }
    for (uint32_t i = 1; i < n; i++) { /* inserción: n pequeño y casi ordenado */
        uint32_t id = g_feedOrder[i];
        int j = (int)i - 1;
        while (j >= 0 &&
               (g_triggers[g_feedOrder[j]].priority <
                    g_triggers[id].priority ||
                (g_triggers[g_feedOrder[j]].priority ==
                     g_triggers[id].priority &&
                 g_feedOrder[j] > id))) {
            g_feedOrder[j + 1] = g_feedOrder[j];
            j--;
        }
        g_feedOrder[j + 1] = id;
    }
    for (uint32_t k = 0; k < n; k++) {
        GevTrigger* t = &g_triggers[g_feedOrder[k]];
        if (t->windowMs > 0 && t->remainingWindowMs <= 0.0f)
            t->remainingWindowMs = (float)t->windowMs;
        t->contador++;
        if (t->contador < t->veces) continue;
        t->contador = 0;
        t->remainingWindowMs = 0.0f;
        g_stats.triggerFires++;
        if (t->fn) {
            GEVEvent ev;
            ev.name = t->entrada;
            ev.payload = NULL;
            ev.tag = 0;
            t->fn(&ev, t->userData);
        }
        if (t->salida[0] != '\0') GEV_Emit(t->salida, NULL, 0);
    }
}

/* ---------------- tick: el punto fijo del frame ------------------------ */

void GEV_Tick(float deltaMs) {
    if (!g_inited) return;
    if (deltaMs < 0.0f) deltaMs = 0.0f;
    for (uint32_t i = 0; i < g_subCount; i++) {
        GevSub* s = &g_subs[i];
        if (s->remainingMs > 0.0f) {
            s->remainingMs -= deltaMs;
            if (s->remainingMs < 0.0f) s->remainingMs = 0.0f;
        }
    }
    /* presupuesto congelado al ENTRAR: lo encolado DURANTE el tick espera
     * al siguiente (cadenas de Doom: un paso por frame, determinista) */
    uint32_t initials = g_queueLen;
    uint32_t budget = initials;
    if (g_maxPerTick && g_maxPerTick < budget) budget = g_maxPerTick;
    GevMsg m;
    while (budget-- > 0 && queue_pop(&m)) {
        g_nowDepth = g_maxDepth; /* dentro del tick, EmitNow permitido */
        dispatch_to_subs(m.event, m.payload, m.tag);
        g_nowDepth = 0;
        triggers_feed(m.event);
    }
    /* ventanas de triggers: expiran con el reloj del frame */
    for (uint32_t i = 0; i < g_triggerCount; i++) {
        GevTrigger* t = &g_triggers[i];
        if (!t->active || t->remainingWindowMs <= 0.0f) continue;
        t->remainingWindowMs -= deltaMs;
        if (t->remainingWindowMs <= 0.0f) {
            t->remainingWindowMs = 0.0f;
            t->contador = 0; /* la ventana cerró: cuenta a cero */
        }
    }
}
