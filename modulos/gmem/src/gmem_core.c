/* gmem — núcleo C99. Ver gmem.h y docs/MOTOR.md. */
#include "gmem.h"

#include <string.h>

#define GMEM_MAX_ALIGN 64 /* cacheline de la era */

/* ---------------- F0: etiquetas (común) --------------------------------- */

static int tag_registrar(char nombres[][GMEM_TAG_NOMBRE],
                         GMemTagStats* stats, int* n_tags,
                         const char* nombre) {
    if (!nombres || !stats || !n_tags || !nombre) return GMEM_ERR_ARG;
    if (strlen(nombre) >= GMEM_TAG_NOMBRE) return GMEM_ERR_ARG;
    for (int i = 0; i < *n_tags; i++) {
        if (strcmp(nombres[i], nombre) == 0) return i; /* interning */
    }
    if (*n_tags >= GMEM_TAGS_MAX) return GMEM_ERR_ARG;
    strcpy(nombres[*n_tags], nombre);
    memset(&stats[*n_tags], 0, sizeof stats[*n_tags]);
    return (*n_tags)++;
}

static void tag_servir(GMemTagStats* stats, int n_tags, int tag,
                       size_t bytes) {
    if (tag < 0 || tag >= n_tags) return; /* id inventado: no contabiliza */
    stats[tag].allocs++;
    stats[tag].bytes += bytes;
    if (stats[tag].bytes > stats[tag].peak) stats[tag].peak = stats[tag].bytes;
}

static const GMemTagStats* tag_stats_de(const GMemTagStats* stats,
                                        int n_tags, int tag) {
    if (tag < 0 || tag >= n_tags) return NULL;
    return &stats[tag];
}

static bool align_ok(size_t align) {
    return align > 0 && align <= GMEM_MAX_ALIGN &&
           (align & (align - 1)) == 0;
}

static size_t round_up(size_t v, size_t align) {
    return (v + align - 1) & ~(align - 1);
}

/* ---------------- arena de frame --------------------------------------- */

GMemResult GMEM_ArenaInit(GMemArena* a, void* buf, size_t cap) {
    if (!a || !buf || cap == 0) return GMEM_ERR_ARG;
    a->base = (unsigned char*)buf;
    a->cap = cap;
    a->off = 0;
    memset(&a->stats, 0, sizeof a->stats);
    memset(a->tag_nombres, 0, sizeof a->tag_nombres);
    memset(a->tag_stats, 0, sizeof a->tag_stats);
    a->n_tags = 0;
    return GMEM_OK;
}

void* GMEM_ArenaAlloc(GMemArena* a, size_t size, size_t align) {
    if (!a || size == 0 || !align_ok(align)) return NULL;

    size_t aligned = round_up(a->off, (size_t)align);
    if (aligned > a->cap || size > a->cap - aligned) {
        a->stats.ooms++; /* presupuesto visible, no silencioso */
        return NULL;
    }
    void* ptr = a->base + aligned;
    a->off = aligned + size;
    a->stats.allocs++;
    a->stats.bytes_used = a->off;
    if (a->off > a->stats.peak) a->stats.peak = a->off; /* highwater */
    return ptr;
}

void GMEM_ArenaReset(GMemArena* a) {
    if (!a) return;
    a->off = 0;
    a->stats.bytes_used = 0; /* el highwater (peak) se conserva */
    for (int i = 0; i < a->n_tags; i++) {
        a->tag_stats[i].bytes = 0; /* peak y allocs se conservan */
    }
}

GMemMark GMEM_ArenaMark(const GMemArena* a) {
    GMemMark m = { 0 };
    if (a) m.off = a->off;
    return m;
}

void GMEM_ArenaRollback(GMemArena* a, GMemMark m) {
    if (!a || m.off > a->off) return;   /* marca inválida/futura: ignora */
    a->stats.bytes_used -= (a->off - m.off);
    a->off = m.off;                     /* el peak NO se toca: highwater */
    /* etiquetas: semántica SERVIDO, no descuentan (docs/DISENO.md) */
}

/* ---------------- F0: etiquetas de arena -------------------------------- */

int GMEM_ArenaTag(GMemArena* a, const char* nombre) {
    if (!a) return GMEM_ERR_ARG;
    return tag_registrar(a->tag_nombres, a->tag_stats, &a->n_tags, nombre);
}

void* GMEM_ArenaAllocT(GMemArena* a, size_t size, size_t align, int tag) {
    void* ptr = GMEM_ArenaAlloc(a, size, align);
    if (ptr) tag_servir(a->tag_stats, a->n_tags, tag, size);
    return ptr;
}

const GMemTagStats* GMEM_ArenaTagStats(const GMemArena* a, int tag) {
    if (!a) return NULL;
    return tag_stats_de(a->tag_stats, a->n_tags, tag);
}


/* ---------------- pool de bloques --------------------------------------- */

GMemResult GMEM_PoolInit(GMemPool* p, void* buf, size_t cap,
                         size_t block_size, size_t align) {
    if (!p || !buf || cap == 0 || block_size == 0) return GMEM_ERR_ARG;
    if (!align_ok(align)) return GMEM_ERR_ALIGN;

    /* el bloque efectivo debe alojar el enlace de la freelist */
    size_t link = sizeof(void*);
    size_t block = round_up(block_size > link ? block_size : link, align);
    if (block > cap) return GMEM_ERR_ARG;

    p->base = (unsigned char*)buf;
    p->cap = cap;
    p->block = block;
    memset(&p->stats, 0, sizeof p->stats);
    memset(p->tag_nombres, 0, sizeof p->tag_nombres);
    memset(p->tag_stats, 0, sizeof p->tag_stats);
    p->n_tags = 0;

    /* freelist inicial: los bloques encadenados en sitio */
    size_t n = cap / block;
    p->free_head = NULL;
    for (size_t i = n; i > 0; i--) {
        void* blk = p->base + (i - 1) * block;
        void* next = p->free_head;
        memcpy(blk, &next, sizeof next);
        p->free_head = blk;
    }
    return GMEM_OK;
}

void* GMEM_PoolAlloc(GMemPool* p) {
    if (!p || !p->free_head) {
        if (p) p->stats.ooms++;
        return NULL;
    }
    void* blk = p->free_head;
    void* next;
    memcpy(&next, blk, sizeof next);
    p->free_head = next;
    p->stats.allocs++;
    p->stats.bytes_used += p->block;
    if (p->stats.bytes_used > p->stats.peak) {
        p->stats.peak = p->stats.bytes_used; /* máximo simultáneo */
    }
    return blk;
}

bool GMEM_PoolFree(GMemPool* p, void* ptr) {
    if (!p || !ptr) return false;
    unsigned char* b = (unsigned char*)ptr;
    if (b < p->base || b > p->base + p->cap - p->block ||
        ((b - p->base) % p->block) != 0) {
        return false; /* ajeno o mal alineado: rechazo honesto */
    }
    memcpy(ptr, &p->free_head, sizeof(void*));
    p->free_head = ptr;
    p->stats.frees++;
    p->stats.bytes_used -= p->block;
    return true;
}

/* ---------------- F0: etiquetas de pool ---------------------------------- */

int GMEM_PoolTag(GMemPool* p, const char* nombre) {
    if (!p) return GMEM_ERR_ARG;
    return tag_registrar(p->tag_nombres, p->tag_stats, &p->n_tags, nombre);
}

void* GMEM_PoolAllocT(GMemPool* p, int tag) {
    void* blk = GMEM_PoolAlloc(p);
    if (blk) tag_servir(p->tag_stats, p->n_tags, tag, p->block);
    return blk;
}

const GMemTagStats* GMEM_PoolTagStats(const GMemPool* p, int tag) {
    if (!p) return NULL;
    return tag_stats_de(p->tag_stats, p->n_tags, tag);
}
