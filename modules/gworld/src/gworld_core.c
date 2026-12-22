/* gworld — núcleo (C99 puro, sin malloc tras Init, sin reloj del sistema) */
#include "gworld.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GW_GEN_SHIFT 16
#define GW_GEN_MASK  0xFFFF0000u
#define GW_IDX_MASK  0x0000FFFFu

typedef struct {
    uint16_t gen;        /* generación: sube en cada lápida */
    uint16_t flags;      /* bit 0 = viva */
} GWCell;

typedef struct {
    GWCompType def;
    uint8_t   *slots;    /* slotSize * maxSlots (NULL si slotSize=0) */
    uint8_t   *used;     /* 1 byte por slot */
} GWType;

static GWCell  *g_cells = NULL;
static GWType  *g_types = NULL;
static uint32_t g_maxEntities = 0;
static uint32_t g_nTypes = 0;
static uint32_t g_maxTypes = 0;
static uint32_t g_nextFree = 0;      /* primer índice nunca asignado */
static uint32_t *g_freeList = NULL;  /* pila de ranuras muertas (LIFO) */
static uint32_t *g_parent = NULL;    /* handle del padre por índice; 0 = sin padre */
static uint32_t  g_freeN = 0;
static GWStats  g_stats;
static char     g_err[96];
static bool     g_inited = false;

static void set_err(const char *m) { snprintf(g_err, sizeof g_err, "%s", m); }

static uint32_t idx_of(GWEntity e) { return e & GW_IDX_MASK; }
static uint32_t gen_of(GWEntity e) { return (e & GW_GEN_MASK) >> GW_GEN_SHIFT; }

static GWEntity mk_handle(uint32_t idx, uint32_t gen)
{
    return (GWEntity)((gen << GW_GEN_SHIFT) | idx);
}

int GW_Init(const GWConfig *cfg)
{
    if (g_inited || !cfg) return -1;
    g_maxEntities = cfg->maxEntities ? cfg->maxEntities : 4096;
    g_maxTypes = cfg->maxTypes ? cfg->maxTypes : 16;
    g_cells = (GWCell *)calloc(g_maxEntities, sizeof(GWCell));
    g_types = (GWType *)calloc(g_maxTypes, sizeof(GWType));
    g_freeList = (uint32_t *)calloc(g_maxEntities, sizeof(uint32_t));
    g_parent = (uint32_t *)calloc(g_maxEntities, sizeof(uint32_t));
    if (!g_cells || !g_types || !g_freeList || !g_parent) {
        free(g_cells); free(g_types); free(g_freeList); free(g_parent);
        g_cells = NULL; g_types = NULL; g_freeList = NULL; g_parent = NULL;
        return -1;
    }
    g_nTypes = 0; g_nextFree = 0; g_freeN = 0; g_err[0] = '\0';
    memset(&g_stats, 0, sizeof g_stats);
    g_inited = true;
    return 0;
}

void GW_Shutdown(void)
{
    if (!g_inited) return;
    for (uint32_t i = 0; i < g_nTypes; i++) { free(g_types[i].slots);
                                              free(g_types[i].used); }
    free(g_cells); free(g_types); free(g_freeList); free(g_parent);
    g_cells = NULL; g_types = NULL; g_freeList = NULL; g_parent = NULL;
    g_maxEntities = g_nTypes = g_maxTypes = g_freeN = 0;
    g_inited = false;
}

int GW_RegisterType(const GWCompType *t)
{
    if (!g_inited) { set_err("no iniciado"); return GW_ERR_ARG; }
    if (!t) { set_err("tipo nulo"); return GW_ERR_ARG; }
    if (g_nTypes >= g_maxTypes) { set_err("techo de tipos agotado");
                                  return GW_ERR_FULL; }
    uint32_t maxSlots = t->maxSlots ? t->maxSlots : g_maxEntities;
    GWType *ty = &g_types[g_nTypes];
    memset(ty, 0, sizeof *ty);
    ty->def = *t;
    ty->def.maxSlots = maxSlots;
    if (t->slotSize) {
        ty->slots = (uint8_t *)calloc((size_t)maxSlots * t->slotSize, 1);
        ty->used = (uint8_t *)calloc(maxSlots, 1);
        if (!ty->slots || !ty->used) { free(ty->slots); free(ty->used);
                                       ty->slots = NULL; ty->used = NULL;
                                       set_err("sin memoria para slots");
                                       return GW_ERR_FULL; }
    } else {
        ty->used = (uint8_t *)calloc(maxSlots, 1);
        if (!ty->used) { set_err("sin memoria para flags");
                         return GW_ERR_FULL; }
    }
    return (int)g_nTypes++;
}

GWEntity GW_Spawn(void)
{
    if (!g_inited) { set_err("no iniciado"); return 0; }
    uint32_t idx;
    if (g_freeN) idx = g_freeList[--g_freeN];      /* reuso LIFO determinista */
    else if (g_nextFree < g_maxEntities) idx = g_nextFree++;
    else { set_err("mundo lleno"); return 0; }
    GWCell *c = &g_cells[idx];
    c->gen++;               /* nueva generación en el reuso de la ranura */
    c->flags = 1;
    if (c->gen > g_stats.genMax) g_stats.genMax = c->gen;
    g_stats.live++;
    g_stats.spawnedTotal++;
    return mk_handle(idx, c->gen);
}

static GWEntity child_from(uint32_t parentIdx, uint32_t from)
{
    for (uint32_t i = from; i < g_nextFree; i++) {
        if (!g_cells[i].flags) continue;
        if (g_parent[i] == mk_handle(parentIdx, g_cells[parentIdx].gen))
            return mk_handle(i, g_cells[i].gen);
    }
    return 0;
}

int GW_Destroy(GWEntity e)
{
    if (!g_inited || e == 0) return GW_ERR_NOT_FOUND;
    uint32_t idx = idx_of(e);
    if (idx >= g_nextFree) return GW_ERR_NOT_FOUND;
    GWCell *c = &g_cells[idx];
    if (!c->flags || gen_of(e) != c->gen) return GW_ERR_NOT_FOUND;
    /* cascada determinista: hijos primero, índice ascendente (cada hijo
       destruye a SU subárbol antes de morir); luego la entidad */
    for (;;) {
        GWEntity ch = child_from(idx, 0);
        if (!ch) break;
        int rc = GW_Destroy(ch);
        if (rc != GW_OK) return rc;
    }
    g_parent[idx] = 0;
    /* lápida: gen sube AHORA — el handle viejo queda huérfano;
       los componentes se consideran desmontados (used[idx] a 0) */
    for (uint32_t t = 0; t < g_nTypes; t++)
        if (idx < g_types[t].def.maxSlots) g_types[t].used[idx] = 0;
    if (g_freeN < g_maxEntities) g_freeList[g_freeN++] = idx;
    c->flags = 0;
    c->gen = (uint16_t)((c->gen + 1) & 0xFFFF);
    g_stats.live--;
    g_stats.destroyedTotal++;
    return GW_OK;
}

int GW_SetParent(GWEntity e, GWEntity parent)
{
    if (!g_inited || e == 0) { set_err("handle malo"); return GW_ERR_NOT_FOUND; }
    if (!GW_Alive(e)) { set_err("entidad muerta"); return GW_ERR_NOT_FOUND; }
    uint32_t idx = idx_of(e);
    if (parent == 0) { g_parent[idx] = 0; return GW_OK; }  /* desparentar */
    if (!GW_Alive(parent)) { set_err("padre muerto"); return GW_ERR_NOT_FOUND; }
    if (idx_of(parent) == idx) { set_err("padre = sí misma"); return GW_ERR_ARG; }
    /* anti-ciclo: subir los ancestros del padre; si aparezco yo, ARG */
    GWEntity anc = parent;
    while (anc) {
        if (anc == e) { set_err("ciclo de jerarquía"); return GW_ERR_ARG; }
        uint32_t ai = idx_of(anc);
        anc = g_parent[ai];
        if (anc && !GW_Alive(anc)) break;
    }
    g_parent[idx] = parent;
    return GW_OK;
}

GWEntity GW_Parent(GWEntity e)
{
    if (!g_inited || e == 0 || !GW_Alive(e)) return 0;
    uint32_t idx = idx_of(e);
    GWEntity p = g_parent[idx];
    return (p && GW_Alive(p)) ? p : 0;
}

GWEntity GW_ChildFirst(GWEntity parent)
{
    if (!g_inited || parent == 0 || !GW_Alive(parent)) return 0;
    return child_from(idx_of(parent), 0);
}

GWEntity GW_ChildNext(GWEntity parent, GWEntity prev)
{
    if (!g_inited || parent == 0 || prev == 0 || !GW_Alive(parent)) return 0;
    return child_from(idx_of(parent), idx_of(prev) + 1);
}

int GW_Alive(GWEntity e)
{
    if (!g_inited || e == 0) return 0;
    uint32_t idx = idx_of(e);
    if (idx >= g_nextFree) return 0;
    const GWCell *c = &g_cells[idx];
    return (c->flags && gen_of(e) == c->gen) ? 1 : 0;
}

uint32_t GW_Generation(GWEntity e) { return g_inited ? gen_of(e) : 0; }

int GW_Attach(GWEntity e, int typeId, const void *data)
{
    if (!g_inited || e == 0) { set_err("handle malo"); return GW_ERR_NOT_FOUND; }
    if (typeId < 0 || (uint32_t)typeId >= g_nTypes) { set_err("tipo no registrado");
                                                      return GW_ERR_ARG; }
    if (!GW_Alive(e)) { set_err("entidad muerta"); return GW_ERR_NOT_FOUND; }
    GWType *ty = &g_types[typeId];
    uint32_t idx = idx_of(e);
    if (idx >= ty->def.maxSlots) { set_err("slot fuera de techo");
                                   return GW_ERR_FULL; }
    if (ty->used[idx]) { set_err("ya adjunto"); return GW_ERR_ARG; }
    ty->used[idx] = 1;
    if (ty->def.slotSize && data)
        memcpy(ty->slots + (size_t)idx * ty->def.slotSize, data, ty->def.slotSize);
    return GW_OK;
}

int GW_Detach(GWEntity e, int typeId)
{
    if (!g_inited || e == 0) return GW_ERR_NOT_FOUND;
    if (typeId < 0 || (uint32_t)typeId >= g_nTypes) return GW_ERR_ARG;
    GWType *ty = &g_types[typeId];
    uint32_t idx = idx_of(e);
    if (idx >= ty->def.maxSlots || !ty->used[idx] || !GW_Alive(e))
        return GW_ERR_NOT_FOUND;
    ty->used[idx] = 0;
    return GW_OK;
}

void *GW_Get(GWEntity e, int typeId)
{
    if (!g_inited || e == 0) return NULL;
    if (typeId < 0 || (uint32_t)typeId >= g_nTypes) return NULL;
    GWType *ty = &g_types[typeId];
    uint32_t idx = idx_of(e);
    if (idx >= ty->def.maxSlots || !ty->used[idx] || !GW_Alive(e)) return NULL;
    return ty->def.slotSize ? ty->slots + (size_t)idx * ty->def.slotSize : (void *)ty;
}

int GW_Has(GWEntity e, int typeId)
{
    if (!g_inited || e == 0) return GW_ERR_NOT_FOUND;
    if (typeId < 0 || (uint32_t)typeId >= g_nTypes) return GW_ERR_ARG;
    if (!GW_Alive(e)) return GW_ERR_NOT_FOUND;
    GWType *ty = &g_types[typeId];
    uint32_t idx = idx_of(e);
    if (idx >= ty->def.maxSlots) return 0;
    return ty->used[idx] ? 1 : 0;
}

/* techo efectivo de iteración para un tipo: used[] se dimensiona con
 * maxSlots (que puede ser MENOR que maxEntities) — iterar más allá es
 * leer fuera de los buffers (bug cazado por la probe G1 con ASan) */
static uint32_t ty_lim(const GWType *ty)
{
    uint32_t lim = ty->def.maxSlots;
    return lim < g_nextFree ? lim : g_nextFree;
}

GWEntity GW_QueryFirst(int typeId)
{
    if (!g_inited || typeId < 0 || (uint32_t)typeId >= g_nTypes) return 0;
    const GWType *ty = &g_types[typeId];
    for (uint32_t i = 0; i < ty_lim(ty); i++)
        if (ty->used[i] && g_cells[i].flags) return mk_handle(i, g_cells[i].gen);
    return 0;
}

GWEntity GW_QueryNext(int typeId, GWEntity prev)
{
    if (!g_inited || typeId < 0 || (uint32_t)typeId >= g_nTypes) return 0;
    const GWType *ty = &g_types[typeId];
    if (!prev) return 0;
    for (uint32_t i = idx_of(prev) + 1; i < ty_lim(ty); i++)
        if (ty->used[i] && g_cells[i].flags) return mk_handle(i, g_cells[i].gen);
    return 0;
}

static GWEntity q2_next_from(const GWType *ta, const GWType *tb, uint32_t from)
{
    uint32_t lim = ty_lim(ta);
    if (tb) {
        uint32_t l2 = ty_lim(tb);
        if (l2 < lim) lim = l2;
    }
    for (uint32_t i = from; i < lim; i++) {
        if (!g_cells[i].flags || !ta->used[i]) continue;
        if (tb && !tb->used[i]) continue;
        return mk_handle(i, g_cells[i].gen);
    }
    return 0;
}

GWEntity GW_Query2First(int typeIdA, int typeIdB)
{
    if (!g_inited || typeIdA < 0 || (uint32_t)typeIdA >= g_nTypes) return 0;
    if (typeIdB >= (int)g_nTypes) return 0;
    return q2_next_from(&g_types[typeIdA],
                        typeIdB >= 0 ? &g_types[typeIdB] : NULL, 0);
}

GWEntity GW_Query2Next(int typeIdA, int typeIdB, GWEntity prev)
{
    if (!g_inited || !prev || typeIdA < 0 || (uint32_t)typeIdA >= g_nTypes)
        return 0;
    if (typeIdB >= (int)g_nTypes) return 0;
    return q2_next_from(&g_types[typeIdA],
                        typeIdB >= 0 ? &g_types[typeIdB] : NULL, idx_of(prev) + 1);
}

static GWEntity qmask_next_from(uint32_t mask, uint32_t from)
{
    uint32_t lim = g_nextFree;
    for (uint32_t m = mask; m; m &= m - 1) {
        uint32_t t = (uint32_t)__builtin_ctz(m);
        if (t < g_nTypes) {
            uint32_t l = ty_lim(&g_types[t]);
            if (l < lim) lim = l;
        }
    }
    for (uint32_t i = from; i < lim; i++) {
        if (!g_cells[i].flags) continue;
        uint32_t m = mask;
        int ok = 1;
        while (m) {
            uint32_t t = (m == 0) ? 0 : (uint32_t)__builtin_ctz(m);
            m &= m - 1;
            if (t >= g_nTypes || !g_types[t].used[i]) { ok = 0; break; }
        }
        if (ok) return mk_handle(i, g_cells[i].gen);
    }
    return 0;
}

static int qmask_valid(uint32_t mask)
{
    if (!g_inited || mask == 0) return 0;
    for (uint32_t t = 0; t < 32; t++) {
        if (mask & (1u << t)) {
            if (t >= g_nTypes) return 0;
            mask &= ~(1u << t);
        }
    }
    return 1;
}

GWEntity GW_QueryMaskFirst(uint32_t typeMask)
{
    if (!qmask_valid(typeMask)) return 0;
    return qmask_next_from(typeMask, 0);
}

GWEntity GW_QueryMaskNext(uint32_t typeMask, GWEntity prev)
{
    if (!prev || !qmask_valid(typeMask)) return 0;
    return qmask_next_from(typeMask, idx_of(prev) + 1);
}

GWEntity GW_EntityAt(uint32_t index)
{
    if (!g_inited || index >= g_nextFree || !g_cells[index].flags) return 0;
    return mk_handle(index, g_cells[index].gen);
}

/* --- Serialización GWLD1 (v0.2): little-endian, sin padding --- */

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t gwld1_size(void)
{
    uint32_t n = 16;                       /* magic + maxEntities + nTypes + nextFree */
    n += g_nextFree * 4;                   /* celdas: gen16|flags16 */
    n += g_nextFree * 4;                   /* padres (GWLD2): handle o 0 */
    for (uint32_t t = 0; t < g_nTypes; t++) {
        n += 8;                            /* slotSize + maxSlots del tipo */
        n += g_types[t].def.maxSlots;      /* used flags */
        if (g_types[t].def.slotSize)
            n += (uint32_t)g_types[t].def.maxSlots * g_types[t].def.slotSize;
    }
    return n;
}

int GW_Save(void *buf, uint32_t cap, uint32_t *sizeOut)
{
    if (!g_inited) { set_err("no iniciado"); return GW_ERR_ARG; }
    uint32_t need = gwld1_size();
    if (sizeOut) *sizeOut = need;
    if (!buf || cap < need) { set_err("buffer pequeño"); return GW_ERR_FULL; }
    uint8_t *p = (uint8_t *)buf;
    put32(p, GWLD2_MAGIC); p += 4;
    put32(p, g_maxEntities); p += 4;
    put32(p, g_nTypes); p += 4;
    put32(p, g_nextFree); p += 4;
    for (uint32_t i = 0; i < g_nextFree; i++) {
        uint32_t cell = (uint32_t)g_cells[i].gen << 16 | g_cells[i].flags;
        put32(p, cell); p += 4;
    }
    for (uint32_t i = 0; i < g_nextFree; i++) {   /* padres (GWLD2) */
        put32(p, g_parent[i]); p += 4;
    }
    for (uint32_t t = 0; t < g_nTypes; t++) {
        put32(p, g_types[t].def.slotSize); p += 4;
        put32(p, g_types[t].def.maxSlots); p += 4;
        memcpy(p, g_types[t].used, g_types[t].def.maxSlots); p += g_types[t].def.maxSlots;
        if (g_types[t].def.slotSize) {
            memcpy(p, g_types[t].slots,
                   (size_t)g_types[t].def.maxSlots * g_types[t].def.slotSize);
            p += (uint32_t)g_types[t].def.maxSlots * g_types[t].def.slotSize;
        }
    }
    return GW_OK;
}

int GW_Load(const void *buf, uint32_t size)
{
    if (!g_inited) { set_err("no iniciado"); return GW_ERR_ARG; }
    const uint8_t *p = (const uint8_t *)buf;
    if (size < 16) { set_err("save truncado"); return GW_ERR_ARG; }
    uint32_t magic = get32(p);
    if (magic != GWLD1_MAGIC && magic != GWLD2_MAGIC) {
        set_err("no es GWLD1/GWLD2"); return GW_ERR_ARG;
    }
    uint32_t maxE = get32(p + 4), nT = get32(p + 8), nextF = get32(p + 12);
    if (maxE != g_maxEntities) { set_err("maxEntities distinto");
                                 return GW_ERR_ARG; }
    if (nT != g_nTypes) { set_err("tipos registrados distintos");
                          return GW_ERR_ARG; }
    if (nextF > g_maxEntities) { set_err("nextFree fuera de rango");
                                 return GW_ERR_ARG; }
    const uint8_t *end = p + size;
    p += 16;
    if (p + (size_t)nextF * 4 > end) { set_err("celdas truncadas");
                                       return GW_ERR_ARG; }
    g_nextFree = 0; g_freeN = 0;
    uint32_t live = 0;
    for (uint32_t i = 0; i < nextF; i++) {
        uint32_t cell = get32(p + (size_t)i * 4);
        g_cells[i].gen = (uint16_t)(cell >> 16);
        g_cells[i].flags = (uint16_t)(cell & 1);
        if (g_cells[i].flags) live++;
        if (!g_cells[i].flags && g_freeN < g_maxEntities)
            g_freeList[g_freeN++] = i;          /* lista libre reconstruida */
        if (g_cells[i].gen > g_stats.genMax) g_stats.genMax = g_cells[i].gen;
    }
    p += (size_t)nextF * 4;
    if (magic == GWLD2_MAGIC) {
        if (p + (size_t)nextF * 4 > end) { set_err("padres truncados");
                                           return GW_ERR_ARG; }
        for (uint32_t i = 0; i < nextF; i++) {
            g_parent[i] = get32(p + (size_t)i * 4);
            if (g_parent[i]) {
                uint32_t pi = g_parent[i] & 0xFFFF;
                if (pi >= nextF || !g_cells[pi].flags ||
                    (g_parent[i] >> 16) != g_cells[pi].gen) {
                    set_err("padre inválido en save"); return GW_ERR_ARG;
                }
            }
        }
        p += (size_t)nextF * 4;
        /* anti-ciclo: cada entidad con padre sube con techo nextF pasos */
        for (uint32_t i = 0; i < nextF; i++) {
            if (!g_cells[i].flags || !g_parent[i]) continue;
            uint32_t steps = 0, anc = i;
            while (g_parent[anc] && steps++ <= nextF) {
                anc = g_parent[anc] & 0xFFFF;
                if (anc == i) { set_err("ciclo de jerarquía en save");
                                return GW_ERR_ARG; }
            }
        }
    } else {
        for (uint32_t i = 0; i < nextF; i++) g_parent[i] = 0;
    }
    g_nextFree = nextF;
    for (uint32_t t = 0; t < nT; t++) {
        if (p + 8 > end) { set_err("tipos truncados"); return GW_ERR_ARG; }
        uint32_t slotSize = get32(p), maxSlots = get32(p + 4); p += 8;
        if (slotSize != g_types[t].def.slotSize || maxSlots != g_types[t].def.maxSlots)
            { set_err("tipo con tamaño distinto"); return GW_ERR_ARG; }
        if (p + maxSlots > end) { set_err("flags truncadas"); return GW_ERR_ARG; }
        memcpy(g_types[t].used, p, maxSlots); p += maxSlots;
        if (slotSize) {
            if (p + (size_t)maxSlots * slotSize > end) { set_err("slots truncados");
                                                         return GW_ERR_ARG; }
            memcpy(g_types[t].slots, p, (size_t)maxSlots * slotSize);
            p += (size_t)maxSlots * slotSize;
        }
    }
    g_stats.live = live;
    return GW_OK;
}

const GWStats *GW_Stats(void) { return g_inited ? &g_stats : NULL; }

const char *GW_GetError(void) { return g_err; }
