/* gmem — ProtoLab módulo 23 (P-18): allocadores con presupuesto
 *
 * Arena de frame (bump allocator con highwater, estilo frameData_t de
 * DOOM-3) y pool de bloques de tamaño fijo con freelist (estilo
 * PagedAllocator). El HOST da la memoria: el módulo jamás llama a
 * malloc. Todo determinista y contado para telemetry. C99 puro.
 *
 * Diseño: docs/MOTOR.md.
 */
#ifndef GMEM_H
#define GMEM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GMEM_VERSION "gmem v0.3.0"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GMemResult {
    GMEM_OK = 0,
    GMEM_ERR_ARG = -1,      /* buffer/capacidad/tamaño inválido */
    GMEM_ERR_ALIGN = -2     /* alineación no potencia de 2 o > 64 */
} GMemResult;

typedef struct GMemStats {
    uint64_t allocs;        /* allocaciones servidas */
    uint64_t frees;         /* devoluciones a pool */
    uint64_t ooms;          /* negativas por presupuesto agotado */
    size_t   bytes_used;    /* en uso ahora */
    size_t   peak;          /* highwater (arena) o máximo simultáneo (pool) */
} GMemStats;

/* ---------------- F0: tracking por sistema (etiquetas) ------------------ */

#define GMEM_TAGS_MAX 8
#define GMEM_TAG_NOMBRE 16

typedef struct GMemTagStats {
    uint64_t allocs;        /* servidas con esta etiqueta desde Init */
    size_t   bytes;         /* bytes SERVIDOS desde el último Reset/Init
                               (semántica SERVIDO: Rollback no descuenta;
                               el global bytes_used/peak sí es vivo) */
    size_t   peak;          /* máximo histórico de bytes en un frame;
                               sobrevive al Reset (presupuesto/sistema) */
} GMemTagStats;

/* ---------------- arena de frame --------------------------------------- */

typedef struct GMemArena {
    unsigned char* base;
    size_t         cap;
    size_t         off;
    GMemStats      stats;
    /* F0: etiquetas (tabla fija, cero malloc) */
    char           tag_nombres[GMEM_TAGS_MAX][GMEM_TAG_NOMBRE];
    GMemTagStats   tag_stats[GMEM_TAGS_MAX];
    int            n_tags;
} GMemArena;

/* El buffer es del host y debe vivir más que la arena. */
GMemResult GMEM_ArenaInit(GMemArena* a, void* buf, size_t cap);

/* Bump O(1). NULL si no hay presupuesto (cuenta un OOM). */
void* GMEM_ArenaAlloc(GMemArena* a, size_t size, size_t align);

/* Recicla TODO el frame de golpe; el highwater se conserva en stats. */
void GMEM_ArenaReset(GMemArena* a);

/* Marca de arena (estilo "mark" de sub-frames): Rollback devuelve la
 * arena a la marca SIN tocar el highwater (peak queda como métrica) y
 * re-ajusta bytes_used. Las marcas anteriores a un Reset quedan
 * inválidas: el host las re-obtiene tras cada Reset. */
typedef struct { size_t off; } GMemMark;

GMemMark GMEM_ArenaMark(const GMemArena* a);
void GMEM_ArenaRollback(GMemArena* a, GMemMark m);

/* F0: registra la etiqueta (id estable; nombre repetido = mismo id;
 * tabla llena / NULL / nombre >= 16 = GMEM_ERR_ARG). */
int GMEM_ArenaTag(GMemArena* a, const char* nombre);

/* Bump con atribución a la etiqueta (stats global + etiqueta). */
void* GMEM_ArenaAllocT(GMemArena* a, size_t size, size_t align, int tag);

/* Stats de la etiqueta; tag inválido = NULL. */
const GMemTagStats* GMEM_ArenaTagStats(const GMemArena* a, int tag);

/* ---------------- pool de bloques --------------------------------------- */

typedef struct GMemPool {
    unsigned char* base;
    size_t         cap;
    size_t         block;      /* tamaño efectivo por bloque (alineado) */
    void*          free_head;  /* freelist enlazada dentro del buffer */
    GMemStats      stats;
    /* F0: etiquetas (tabla fija, cero malloc) */
    char           tag_nombres[GMEM_TAGS_MAX][GMEM_TAG_NOMBRE];
    GMemTagStats   tag_stats[GMEM_TAGS_MAX];
    int            n_tags;
} GMemPool;

GMemResult GMEM_PoolInit(GMemPool* p, void* buf, size_t cap,
                         size_t block_size, size_t align);

/* NULL si no hay bloques libres (cuenta un OOM). */
void* GMEM_PoolAlloc(GMemPool* p);

/* Devuelve el bloque a la freelist. false si el puntero no es de este
 * pool (rechazo honesto, sin corromper). */
bool GMEM_PoolFree(GMemPool* p, void* ptr);

/* F0: registra la etiqueta (id estable; nombre repetido = mismo id;
 * tabla llena / NULL / nombre >= 16 = GMEM_ERR_ARG). */
int GMEM_PoolTag(GMemPool* p, const char* nombre);

/* Alloc con atribución a la etiqueta (stats global + etiqueta). */
void* GMEM_PoolAllocT(GMemPool* p, int tag);

/* Stats de la etiqueta; tag inválido = NULL. */
const GMemTagStats* GMEM_PoolTagStats(const GMemPool* p, int tag);

#ifdef __cplusplus
}
#endif
#endif /* GMEM_H */
