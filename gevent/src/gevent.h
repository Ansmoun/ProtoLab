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

#define GEVENT_VERSION "gevent v0.1.0"
#define GEV_MAX_NAME 31 /* bytes, sin NUL */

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
} GEVConfig;

typedef struct GEVStats {
    uint32_t subscribers;
    uint32_t emitted;
    uint32_t dispatched;
    uint32_t skipped;
    uint32_t drops;
} GEVStats;

/* ------------------------------------------------------------------ */

GEVResult GEV_Init(const GEVConfig* cfg);
void GEV_Shutdown(void);

int GEV_On(const char* evento, GEVCallback fn, void* userData,
           int prioridad);
int GEV_OnOnce(const char* evento, GEVCallback fn, void* userData,
               int prioridad);
GEVResult GEV_SetCooldown(int id, float ms);
GEVResult GEV_Off(int id);
int GEV_Find(const char* evento); /* primer suscriptor activo del evento */

GEVResult GEV_Emit(const char* evento, void* payload, uint32_t tag);
GEVResult GEV_EmitNow(const char* evento, void* payload, uint32_t tag);
uint32_t GEV_Pending(void);

void GEV_Tick(float deltaMs);

const GEVStats* GEV_GetStats(void);

#ifdef __cplusplus
}
#endif

#endif /* GEVENT_H */
