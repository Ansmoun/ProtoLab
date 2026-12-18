/* gbatch.h — ProtoLab módulo nuevo F1 #5 (catálogo §6.10): batching.
 *
 * Asignador de lotes del render forward: drawables candidatos por frame
 * → frustum culling con 6 planos (contrato camera::RLC_Frustum) →
 * orden estable por (material, textura) con LSD radix de enteros
 * (contrato bgfx B2) → lotes que minimizan cambios de estado, con
 * marca de instancing cuando el lote comparte mesh. C99 puro, cero
 * malloc tras Init, determinista: la salida es función pura de la
 * secuencia de Add y los planos. Presupuesto POR FRAME (id Tech 4 T7):
 * BeginFrame reinicia todo. Diseño: docs/DISENO.md.
 */
#ifndef GBATCH_H
#define GBATCH_H

#include <stdint.h>

#define GBATCH_VERSION "gbatch v0.2.0"

#ifdef __cplusplus
extern "C" {
#endif

#define GBA_MAX_DRAWABLES 16384  /* techo fijo, estilo Quake (T3) */
#define GBA_MAX_BATCHES   512
#define GBA_PLANES        6
#define GBA_OCC_MAX_GRID 64

typedef struct GBAOcclusion {
    const float *depth;
    uint32_t width, height;
    float viewProj[16];
    uint32_t frame;
} GBAOcclusion;

typedef enum GBAResult {
    GBA_OK = 0,
    GBA_ERR_ARG   = -1,  /* argumento inválido (validación honesta) */
    GBA_ERR_FULL  = -2,  /* tabla de drawables o de lotes llena */
    GBA_ERR_STATE = -3   /* Build sin BeginFrame / Add tras Build */
} GBAResult;

typedef struct GBADrawable {
    float    x, y, z;   /* centro de la esfera envolvente */
    float    radius;    /* radio >= 0 (NaN/inf/negativo = ARG) */
    uint32_t material;  /* 0..0xFFFF: clave de batching primaria */
    uint32_t texture;   /* 0..0xFFFF: clave de batching secundaria */
    uint32_t mesh;      /* id opaco (handle de gmesh cuando exista) */
    uint32_t flags;     /* reservado; debe ser 0 en v0.1 */
} GBADrawable;

typedef struct GBABatch {
    uint32_t material, texture;
    uint32_t first;     /* índice en el orden final (GBA_Order) */
    uint32_t count;     /* drawables del lote (>= 1) */
    uint32_t mesh;      /* mesh común si instanced != 0 */
    uint8_t  instanced; /* 1: lote de UN mesh (1 draw instanciado) */
} GBABatch;

typedef struct GBAStats { /* POR FRAME: BeginFrame las reinicia (T7) */
    uint32_t added;           /* drawables añadidos este frame */
    uint32_t visible;         /* sobrevivieron al frustum y oclusion */
    uint32_t culled;          /* added - visible */
    uint32_t frustumCulled;   /* rechazados por el frustum */
    uint32_t occluded;        /* rechazados por oclusion */
    uint32_t batches;         /* lotes emitidos */
    uint32_t instancedBatches;
    uint32_t drawCalls;       /* suma (instanced ? 1 : count) */
} GBAStats;

/* Vida del módulo */
int  GBA_Init(void);                       /* 0 ok; deja un frame abierto */
void GBA_Shutdown(void);

/* Frame (contrato T7: presupuesto y estado POR FRAME) */
int  GBA_BeginFrame(void);                 /* reset total; 0 ok */

/* Entrada del frame (ids = índices 0..GBA_MAX_DRAWABLES-1) */
int  GBA_Add(const GBADrawable *d);        /* id; -1 ARG/FULL/STATE */
int  GBA_Count(void);

/* Culling + sort + lotes sobre el frame abierto. Planes: 6 planos
 * [a,b,c,d] con |n|=1 (camera::RLC_Frustum). 0 ok; sin lotes si error. */
int  GBA_Build(const float planes[GBA_PLANES][4]);
int  GBA_BuildOccluded(const float planes[GBA_PLANES][4],
                       const GBAOcclusion *occ);

/* Salida del último Build (válida hasta el próximo BeginFrame) */
int  GBA_BatchCount(void);
int  GBA_GetBatch(int i, GBABatch *out);   /* 0 ok; -1 ARG */
const uint32_t *GBA_Order(void);           /* ids en orden final; NULL si
                                              no hay frame construido */
const GBAStats *GBA_Stats(void);
const char *GBA_GetError(void);

#ifdef __cplusplus
}
#endif

#endif /* GBATCH_H */
