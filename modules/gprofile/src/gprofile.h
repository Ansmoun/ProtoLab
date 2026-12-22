/* gprofile.h — ProtoLab F2 #7 (catálogo §6.10): profiler de zonas.
 *
 * Instrumentación de pares begin/end con contabilidad EXACTA por frame:
 * total (con hijos), self (total − hijos directos), peor instancia y
 * llamadas por zona. Reloj INYECTADO en nanosegundos (handmade H2):
 * jamás se lee el reloj del muro dentro del núcleo — mismo reloj y
 * misma secuencia de llamadas → mismo dump byte a byte.
 *
 * C99 puro, CERO malloc tras Init (tabla fija de 64 zonas + pila fija
 * de 64), errores como valores, límites contados honestamente.
 * Compile-out: -DGPR_DISABLED (patrón rld de telemetry).
 *
 * Diseño: docs/DISENO.md. Referencias: docs/REFERENCIAS.md.
 */
#ifndef GPROFILE_H
#define GPROFILE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GPROFILE_VERSION "gprofile v0.1.0"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef GPR_MAX_ZONES
#define GPR_MAX_ZONES 64
#endif

#ifndef GPR_MAX_DEPTH
#define GPR_MAX_DEPTH 64
#endif

#ifndef GPR_NAME_MAX
#define GPR_NAME_MAX 32 /* 31 chars + NUL; nombres más largos se truncan */
#endif

#ifdef GPR_DISABLED

/* Compile-out: no-ops con las mismas firmas (instrumentar sin coste). */
typedef struct GPRZoneStats { uint32_t calls; uint64_t totalNs, selfNs, maxNs; } GPRZoneStats;
typedef struct GPRGlobalStats { uint64_t begins, ends, discardedBegins, unclosed, badCalls; uint32_t depthMax; } GPRGlobalStats;
typedef struct GPRFrameStats { uint32_t count, dropped; uint64_t totalNs, avgNs, p99Ns, worstNs; } GPRFrameStats;
static inline int GPR_Init(void) { return 0; }
static inline void GPR_Shutdown(void) {}
static inline void GPR_SetClock(uint64_t (*fn)(void)) { (void)fn; }
static inline int GPR_Zone(const char *name) { (void)name; return 0; }
static inline void GPR_ZoneBegin(int id) { (void)id; }
static inline void GPR_ZoneEnd(void) {}
static inline void GPR_BeginFrame(void) {}
static inline void GPR_EndFrame(void) {}
static inline int GPR_ZoneCount(void) { return 0; }
static inline const GPRZoneStats *GPR_Stats(int id) { (void)id; return NULL; }
static inline int GPR_Top(GPRZoneStats *out, int n) { (void)out; (void)n; return 0; }
static inline const char *GPR_ZoneName(int id) { (void)id; return NULL; }
static inline int GPR_Dump(char *buf, int cap) { (void)buf; (void)cap; return 0; }
static inline const GPRGlobalStats *GPR_Global(void) { return NULL; }
#define GPR_MAX_FRAME_SAMPLES 1024
static inline void GPR_BenchmarkReset(void) {}
static inline void GPR_BenchmarkSample(uint64_t frameNs) { (void)frameNs; }
static inline const GPRFrameStats *GPR_BenchmarkStats(void) { return NULL; }

#else /* !GPR_DISABLED */

typedef struct GPRZoneStats {
    uint32_t calls;
    uint64_t totalNs;   /* coste con hijos (frame actual) */
    uint64_t selfNs;    /* total − suma de hijos directos */
    uint64_t maxNs;     /* peor instancia del frame */
} GPRZoneStats;

typedef struct GPRGlobalStats {
    uint64_t begins;           /* ZoneBegin que apilaron */
    uint64_t ends;             /* ZoneEnd que desapilaron */
    uint64_t discardedBegins;  /* Begin sin apilar (pila llena/id malo) */
    uint64_t unclosed;         /* zonas cerradas de urgencia por BeginFrame */
    uint64_t badCalls;         /* End huérfano (nada que emparejar) */
    uint32_t depthMax;         /* máxima profundidad alcanzada */
} GPRGlobalStats;

/* Vida del módulo. Init resetea todo; idempotente con Shutdown. */
int  GPR_Init(void);                       /* 0 ok */
void GPR_Shutdown(void);

/* Reloj inyectado en NANOSEGUNDOS. NULL = reloj nulo (deltas 0). */
void GPR_SetClock(uint64_t (*fn)(void));

/* Registro de zonas (interning): el id es un índice ESTABLE 0..63.
 * -1 si la tabla está llena o el nombre es NULL. */
int  GPR_Zone(const char *name);

/* Par jerárquico: ZoneBegin apila, ZoneEnd desapila y acumula.
 * Begin sin hueco en la pila y End huérfano se cuentan, jamás corrompen. */
void GPR_ZoneBegin(int id);
void GPR_ZoneEnd(void);

/* Frame explícito: BeginFrame resetea las stats POR FRAME (no los
 * totales globales) y cierra de urgencia las zonas sin cerrar
 * (contadas en unclosed). EndFrame sella; doble EndFrame es no-op. */
void GPR_BeginFrame(void);
void GPR_EndFrame(void);

int  GPR_ZoneCount(void);
const GPRZoneStats *GPR_Stats(int id);     /* stats del frame; NULL id malo */
int  GPR_Top(GPRZoneStats *out, int n);    /* selfNs DESC, desempate id ASC */
const char *GPR_ZoneName(int id);          /* NULL si id malo */

/* Totales de SESIÓN (acumulativos, fuera del golden byte a byte).
 * Cualquier puntero NULL se ignora. 0 si id malo. */
int  GPR_Session(int id, uint64_t *sumTotalNs, uint64_t *sumSelfNs,
                 uint32_t *sumCalls);

/* Dump del frame: una línea por zona con calls>0, id ASC:
 *   "nombre self total calls max\n"
 * en nanosegundos. Texto parseable línea a línea (contrato telemetry).
 * Devuelve los caracteres escritos (truncado limpio, nunca desborda). */
int  GPR_Dump(char *buf, int cap);

const GPRGlobalStats *GPR_Global(void);

/* Benchmark de frames: avg/p99/worst con muestras ordenadas fijas. */
#ifndef GPR_MAX_FRAME_SAMPLES
#define GPR_MAX_FRAME_SAMPLES 1024
#endif
typedef struct GPRFrameStats {
    uint32_t count, dropped;
    uint64_t totalNs, avgNs, p99Ns, worstNs;
} GPRFrameStats;
void GPR_BenchmarkReset(void);
void GPR_BenchmarkSample(uint64_t frameNs);
const GPRFrameStats *GPR_BenchmarkStats(void);

#endif /* GPR_DISABLED */

#ifdef __cplusplus
}
#endif

#endif /* GPROFILE_H */
