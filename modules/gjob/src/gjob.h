/* gjob — ProtoLab módulo 26: Paralelismo ligero con presupuesto (P-05)
 *
 * Scheduler determinista de trabajos por frame: orden de ejecución y de
 * reducción FIJOS (el orden de declaración con dependencias padres-antes-
 * que-hijos resueltas topológicamente), presupuesto por frame en unidades
 * de coste declaradas por el propio trabajo, trabajos aplazados (no
 * descartados) con contador de aplazamiento, reducción en orden de
 * declaración (mismo resultado que single-hilo) y estadísticas contables
 * para telemetry. C99 puro, cero malloc tras Init, cero reloj del sistema.
 * Diseño: docs/ENGINE.md.
 */
#ifndef GJOB_H
#define GJOB_H

#include <stdbool.h>
#include <stdint.h>

#define GJOB_VERSION "gjob v0.1.0"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GJResult {
    GJ_OK = 0,
    GJ_ERR_ARG = -1,       /* argumento inválido o prerequisito no declarado antes */
    GJ_ERR_FULL = -2,      /* presupuesto de trabajos agotado */
    GJ_ERR_NOT_FOUND = -3  /* id inexistente */
} GJResult;

typedef struct GJConfig {
    uint32_t maxJobs;        /* 0 = 256: trabajos definidos (techo duro) */
    uint32_t frameBudget;    /* 0 = ilimitado: unidades de coste por frame */
} GJConfig;

typedef int (*GJWorkFn)(void *user, void *ctx, void **out);
/*  rc <0 = fallo del trabajo; rc >=0 ok. La salida parcial (para
 *  GJ_Reduce) se escribe en *out (NULL = sin parcial). */
typedef void (*GJReduceFn)(void *partial, void *user);

typedef struct GJJob {
    const char *name;      /* diagnóstico; puede ser NULL */
    GJWorkFn  work;        /* requerido */
    void     *user;        /* pasa a work/reduce */
    uint32_t  cost;        /* unidades de coste que consume del presupuesto */
    uint32_t  prereq;      /* 0 = sin prereq; si no, ID+1 del trabajo que debe
                            * ejecutarse antes (base 1: el cero del memset es
                            * "sin prereq", no el trabajo 0) */
} GJJob;

typedef struct GJStats {
    uint32_t ran;          /* trabajos ejecutados este frame */
    uint32_t deferred;     /* aplazados por presupuesto este frame */
    uint32_t costUsed;     /* unidades de coste gastadas este frame */
    uint64_t deferredTotal;/* acumulado de aplazamientos por trabajo */
} GJStats;

/* Vida */
int  GJ_Init(const GJConfig *cfg);     /* 0 = ok; -1 = ya iniciado / cfg nula */
void GJ_Shutdown(void);

/* Definición (fase de setup; padres ANTES que hijos). Devuelve id >= 0 o error <0. */
int  GJ_Define(const GJJob *job);
int  GJ_Count(void);
int  GJ_Find(const char *name);        /* -1 si no está; O(trabajos) solo en setup */

/* Por frame */
void GJ_FrameBegin(void);
int  GJ_RunAll(void *ctx);             /* ejecuta en orden fijo con presupuesto; 0 ok */
int  GJ_Reduce(GJReduceFn reduce, void *reduceUser, void *ctx);
/*  reduce(partial_i, reduceUser) se llama por cada trabajo EJECUTADO, en
 *  orden de declaración; partial_i es lo que work dejó en su salida.
 *  ctx: puntero de contexto compartido; NULL permitido. */
const GJStats *GJ_Stats(void);

/* Consulta por trabajo (O(1)) */
int  GJ_Output(int id, void **out);    /* lo que work escribió en *out esta frame */
uint64_t GJ_DeferredCount(int id);     /* aplazamientos acumulados del trabajo */

const char *GJ_GetError(void);

#ifdef __cplusplus
}
#endif

#endif /* GJOB_H */
