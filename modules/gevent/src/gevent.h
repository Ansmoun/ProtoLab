/* gevent — ProtoLab módulo 10: Motor de Eventos
 *
 * "Si X ocurre, ejecutar Y": bus de eventos con cola de tamaño fijo y
 * despacho en UN punto fijo del frame (GEV_Tick), prioridad descendente +
 * FIFO (determinista), once, cooldown por suscriptor, desconexión segura en
 * mitad de despacho y re-entrada acotada. Presupuestos de la era: cero
 * malloc después de Init, desbordar es error explícito.
 *
 * C99 puro, sin dependencias. Diseño: docs/MOTOR.md. Referencia: docs/API.md.
 */
#ifndef GEVENT_H
#define GEVENT_H

#include <stdbool.h>
#include <stdint.h>

#define GEVENT_VERSION "gevent v0.2.0"
#define GEV_MAX_NAME 31 /* bytes, sin NUL */

/* F0: tráfico por evento (tabla fija, orden de primera aparición) */
#define GEV_TRAFFIC_MAX 16

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GEVResult {
    GEV_OK = 0,
    GEV_ERR_ARG = -1,      /* argumento inválido */
    GEV_ERR_FULL = -2,     /* cola o pool de suscriptores agotado */
    GEV_ERR_NOT_FOUND = -3,/* id inexistente */
    GEV_ERR_STATE = -4     /* no inicializado */
} GEVResult;

typedef struct GEVEvent {
    const char* nombre;
    void* payload;
    uint32_t tag;
} GEVEvent;

typedef void (*GEVCallback)(const GEVEvent* ev, void* userData);

typedef struct GEVConfig {
    uint32_t maxSubscribers; /* 0 = 64 */
    uint32_t maxQueue;       /* 0 = 128 */
    uint32_t maxPerTick;     /* 0 = sin límite */
    uint32_t maxDepth;       /* profundidad de EmitNow; 0 = 1 */
    uint32_t maxTriggers;    /* 0 = 32 */
} GEVConfig;

typedef struct GEVStats {
    uint32_t subscribers;
    uint32_t emitted;
    uint32_t dispatched;
    uint32_t skipped;
    uint32_t drops;
    uint32_t triggers;     /* triggers activos */
    uint32_t triggerFires; /* disparos de triggers acumulados */
} GEVStats;

/* ------------------------------------------------------------------ */

GEVResult GEV_Init(const GEVConfig* cfg);
void GEV_Shutdown(void);

int GEV_On(const char* evento, GEVCallback fn, void* userData,
           int prioridad);
int GEV_OnOnce(const char* evento, GEVCallback fn, void* userData,
               int prioridad);
/* F0: suscripción con filtro por tag: SOLO recibe eventos con
 * (ev->tag & mask) == tag. mask == 0 = sin filtro (como GEV_On).
 * Un evento filtrado NO cuenta como skip (docs/DISENO-F0.md). */
int GEV_OnTag(const char* evento, GEVCallback fn, void* userData,
              int prioridad, uint32_t tag, uint32_t mask);
GEVResult GEV_SetCooldown(int id, float ms);
GEVResult GEV_Off(int id);
int GEV_Find(const char* evento); /* primer suscriptor activo del evento */

GEVResult GEV_Emit(const char* evento, void* payload, uint32_t tag);
GEVResult GEV_EmitNow(const char* evento, void* payload, uint32_t tag);
uint32_t GEV_Pending(void);

/* Triggers declarativos: "si ENTRADA ocurre VECES en ventana de tiempo,
 * disparar la acción por defecto (EMITIR salida, encadenable) y/o fn".
 * Evaluación determinista en el punto fijo del frame (GEV_Tick), en orden
 * de prioridad descendente y a igualdad FIFO; el evento de salida entra en
 * cola y se despacha en el tick SIGUIENTE (un paso por frame). EmitNow NO
 * alimenta triggers: solo cuenta lo que pasa por el punto fijo. */
typedef struct GEVTriggerDef {
    const char* entrada; /* evento observado (<= 31 bytes) */
    const char* salida;  /* acción por defecto: emitir este evento
                          * (NULL = solo callback; al menos una acción) */
    uint32_t veces;      /* ocurrencias necesarias; 0 = 1 */
    uint32_t ventanaMs;  /* 0 = sin ventana (cuentan siempre) */
    int prioridad;       /* orden de evaluación (desc; a igualdad FIFO) */
    GEVCallback fn;      /* opcional; corre inline al disparar */
    void* userData;
} GEVTriggerDef;

int GEV_Trigger(const GEVTriggerDef* def); /* id o -1 (GEV_GetStats) */
GEVResult GEV_TriggerOff(int id);
uint32_t GEV_TriggerCount(void);

void GEV_Tick(float deltaMs);

const GEVStats* GEV_GetStats(void);

/* F0: tráfico del bus POR EVENTO (tabla fija de GEV_TRAFFIC_MAX
 * nombres en orden de primera aparición; llena = los nuevos no se
 * rastrean, el global sigue contando todo). Resetea con Init. */
typedef struct GEVTraffic {
    char     nombre[GEV_MAX_NAME + 1];
    uint32_t emitted;    /* emisiones vistas (cola + EmitNow) */
    uint32_t dispatched; /* despachos a suscriptores */
    uint32_t skipped;    /* saltos por cooldown */
    uint32_t drops;      /* cola llena */
} GEVTraffic;

uint32_t GEV_TrafficCount(void);
const GEVTraffic* GEV_TrafficAt(uint32_t indice); /* NULL fuera de rango */

#ifdef __cplusplus
}
#endif

#endif /* GEVENT_H */
