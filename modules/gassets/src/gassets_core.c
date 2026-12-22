/* gassets — núcleo (C99 puro, sin malloc tras Init, sin reloj del sistema) */
#include "gassets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GA_NAME_MAX 63
#define GA_ARENA (256 * 1024)

typedef struct {
    char      name[GA_NAME_MAX + 1];
    uint32_t  version;
    uint32_t  offs;          /* offset en la arena; 0 = sin bytes */
    uint32_t  size;
    uint8_t   dirty;
    uint32_t  reloads;
    uint32_t  refs;          /* F0: referencias vivas (contrato de uso) */
    uint64_t  gen;           /* F0: generación; sube en cada publish */
    uint8_t   pending;       /* F0: petición asíncrona viva */
} GAAsset;

typedef struct {
    uint32_t dependiente;
    uint32_t causa;
} GAEdge;

static GAAsset  *g_assets = NULL;
static GAEdge   *g_edges  = NULL;
static int32_t  *g_pending = NULL; /* F0: cola FIFO de peticiones */
static uint32_t  g_nPending = 0;
static uint8_t  *g_arena  = NULL;
static size_t    g_arenaUsed = 0;
static uint32_t  g_maxAssets = 0, g_nAssets = 0, g_maxDeps = 0, g_nEdges = 0;
static GAStats   g_stats;
static char      g_err[96];
static int       g_errCode = GA_OK;
static bool      g_inited = false;

static void set_err(const char *m) { snprintf(g_err, sizeof g_err, "%s", m); }

int GA_Init(const GAConfig *cfg)
{
    if (g_inited || !cfg) return -1;
    g_maxAssets = cfg->maxAssets ? cfg->maxAssets : 1024;
    g_maxDeps = cfg->maxDeps ? cfg->maxDeps : 4096;
    g_assets = (GAAsset *)calloc(g_maxAssets, sizeof(GAAsset));
    g_edges = (GAEdge *)calloc(g_maxDeps, sizeof(GAEdge));
    g_pending = (int32_t *)calloc(g_maxAssets, sizeof(int32_t));
    g_arena = (uint8_t *)malloc(GA_ARENA);
    if (!g_assets || !g_edges || !g_pending || !g_arena) {
        free(g_assets); free(g_edges); free(g_pending);
        free(g_arena); g_assets = NULL; g_edges = NULL; g_pending = NULL;
        g_arena = NULL; return -1;
    }
    g_nAssets = g_nEdges = 0; g_arenaUsed = 0; g_nPending = 0;
    memset(&g_stats, 0, sizeof g_stats);
    g_err[0] = '\0';
    g_errCode = GA_OK;
    g_inited = true;
    return 0;
}

void GA_Shutdown(void)
{
    if (!g_inited) return;
    free(g_assets); free(g_edges); free(g_pending); free(g_arena);
    g_assets = NULL; g_edges = NULL; g_pending = NULL; g_arena = NULL;
    g_maxAssets = g_nAssets = g_maxDeps = g_nEdges = g_arenaUsed = 0;
    g_nPending = 0;
    g_errCode = GA_OK;
    g_inited = false;
}

int GA_Id(const char *name)
{
    if (!g_inited) { set_err("no iniciado"); return GA_ERR_ARG; }
    if (!name || !*name) { set_err("nombre vacío"); return GA_ERR_ARG; }
    if (strlen(name) > GA_NAME_MAX) { set_err("nombre demasiado largo");
                                      return GA_ERR_ARG; }
    for (uint32_t i = 0; i < g_nAssets; i++)
        if (strcmp(g_assets[i].name, name) == 0) return (int)i;
    if (g_nAssets >= g_maxAssets) { set_err("techo de assets agotado");
                                    return GA_ERR_FULL; }
    GAAsset *a = &g_assets[g_nAssets];
    memset(a, 0, sizeof *a);
    snprintf(a->name, sizeof a->name, "%s", name);
    a->gen = 1; /* un handle jamás es 0: id 0 + versión 0 + gen 0 colisionaría
                   con el centinela */
    g_stats.assets = ++g_nAssets;
    return (int)(g_nAssets - 1);
}

int GA_Find(const char *name)
{
    if (!g_inited || !name) return -1;
    for (uint32_t i = 0; i < g_nAssets; i++)
        if (strcmp(g_assets[i].name, name) == 0) return (int)i;
    return -1;
}

const char *GA_Name(int id)
{
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets) return NULL;
    return g_assets[id].name;
}

/* publish del núcleo; exactVersion=1 fija la versión (carga de bundle,
 * donde la versión viaja en el formato) en vez de incrementarla */
static int publish_impl(int id, const void *bytes, uint32_t size,
                        bool exactVersion, uint32_t version)
{
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets)
        { set_err("id inexistente"); return GA_ERR_NOT_FOUND; }
    GAAsset *a = &g_assets[id];
    if (size) {
        if (!bytes) { set_err("bytes nulos con size"); return GA_ERR_ARG; }
        if (g_arenaUsed + size > GA_ARENA) { set_err("arena de bytes agotada");
                                             return GA_ERR_FULL; }
        memcpy(g_arena + g_arenaUsed, bytes, size);
        a->offs = (uint32_t)g_arenaUsed;
        g_arenaUsed += size;
    }
    a->size = size;
    a->version = exactVersion ? version : a->version + 1;
    a->gen++;
    a->dirty = 1;
    g_stats.publishes++;
    /* propagación sucia transitiva: cualquier asset que (directa o
       indirectamente) dependa de id queda sucio — orden de índice */
    bool changed = true;
    while (changed) {
        changed = false;
        for (uint32_t e = 0; e < g_nEdges; e++) {
            uint32_t dep = g_edges[e].dependiente, cau = g_edges[e].causa;
            if (g_assets[cau].dirty && !g_assets[dep].dirty) {
                g_assets[dep].dirty = 1;
                changed = true;
            }
        }
    }
    uint32_t d = 0;
    for (uint32_t i = 0; i < g_nAssets; i++) if (g_assets[i].dirty) d++;
    g_stats.dirtyNow = d;
    return GA_OK;
}

int GA_Publish(int id, const void *bytes, uint32_t size)
{
    return publish_impl(id, bytes, size, false, 0);
}

const void *GA_Bytes(int id, uint32_t *sizeOut)
{
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets) return NULL;
    const GAAsset *a = &g_assets[id];
    if (sizeOut) *sizeOut = a->size;
    return a->size ? g_arena + a->offs : NULL;
}

uint32_t GA_Version(int id)
{
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets) return 0;
    return g_assets[id].version;
}

int GA_Depend(int dependiente, int causa)
{
    if (!g_inited) { set_err("no iniciado"); return GA_ERR_ARG; }
    if (dependiente < 0 || (uint32_t)dependiente >= g_nAssets ||
        causa < 0 || (uint32_t)causa >= g_nAssets)
        { set_err("id inexistente"); return GA_ERR_NOT_FOUND; }
    if (dependiente == causa) { set_err("auto-dependencia"); return GA_ERR_ARG; }
    for (uint32_t e = 0; e < g_nEdges; e++)
        if (g_edges[e].dependiente == (uint32_t)dependiente &&
            g_edges[e].causa == (uint32_t)causa) return GA_OK;  /* idempotente */
    /* anti-ciclo: causa no debe depender (directa o indirectamente) del dependiente */
    bool changed = true;
    uint8_t *seen = (uint8_t *)calloc(g_nAssets, 1);
    if (!seen) { set_err("sin memoria"); return GA_ERR_FULL; }
    seen[dependiente] = 1;
    while (changed) {
        changed = false;
        for (uint32_t e = 0; e < g_nEdges; e++)
            if (seen[g_edges[e].causa] && !seen[g_edges[e].dependiente]) {
                seen[g_edges[e].dependiente] = 1; changed = true;
            }
    }
    int rc = GA_OK;
    if (seen[causa]) { set_err("ciclo de dependencias"); rc = GA_ERR_ARG; }
    free(seen);
    if (rc != GA_OK) return rc;
    if (g_nEdges >= g_maxDeps) { set_err("techo de aristas agotado");
                                 return GA_ERR_FULL; }
    g_edges[g_nEdges].dependiente = (uint32_t)dependiente;
    g_edges[g_nEdges].causa = (uint32_t)causa;
    g_nEdges++;
    g_stats.depEdges = g_nEdges;
    return GA_OK;
}

int GA_IsDirty(int id)
{
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets) return GA_ERR_NOT_FOUND;
    return g_assets[id].dirty ? 1 : 0;
}

int GA_DrainReloads(GAReloadFn fn, void *user)
{
    if (!g_inited) { set_err("no iniciado"); return GA_ERR_ARG; }
    /* ORDEN DE CONSUMO: id ascendente, NO orden de suciedad — determinista */
    for (uint32_t i = 0; i < g_nAssets; i++) {
        if (!g_assets[i].dirty) continue;
        g_assets[i].dirty = 0;
        g_assets[i].reloads++;
        g_stats.reloadedTotal++;
        if (fn) fn((int)i, g_assets[i].version, user);
    }
    g_stats.dirtyNow = 0;
    return GA_OK;
}

uint32_t GA_Reloads(int id)
{
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets) return 0;
    return g_assets[id].reloads;
}

const GAStats *GA_Stats(void) { return g_inited ? &g_stats : NULL; }

const char *GA_GetError(void) { return g_err; }

/* ---------------- F0: deps consultables ---------------------------------- */

int GA_Deps(int id, int *out, uint32_t max)
{
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets) return GA_ERR_NOT_FOUND;
    uint32_t n = 0;
    for (uint32_t e = 0; e < g_nEdges; e++) {
        if (g_edges[e].dependiente != (uint32_t)id) continue;
        if (out && n < max) out[n] = (int)g_edges[e].causa;
        n++;
    }
    return (int)n;
}

/* ---------------- F0: handles con referencia contada --------------------- */

#define GA_H_ID_BITS 20
#define GA_H_VER_BITS 24
#define GA_H_ID_MAX ((1u << GA_H_ID_BITS) - 1)
#define GA_H_VER_MAX ((1u << GA_H_VER_BITS) - 1)
#define GA_H_GEN_MAX ((1u << (64 - GA_H_ID_BITS - GA_H_VER_BITS)) - 1)

static GA_Handle pack_handle(uint32_t id, uint32_t version, uint64_t gen)
{
    return (uint64_t)id | ((uint64_t)version << GA_H_ID_BITS) |
           (gen << (GA_H_ID_BITS + GA_H_VER_BITS));
}

GA_Handle GA_Acquire(int id)
{
    g_errCode = GA_OK;
    g_err[0] = '\0';
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets) {
        set_err("acquire de id inexistente (handle 0, sin asset fantasma)");
        g_errCode = GA_ERR_NOT_FOUND;
        return 0;
    }
    GAAsset *a = &g_assets[id];
    a->refs++;
    g_stats.handlesLive++;
    g_stats.acquires++;
    return pack_handle((uint32_t)id, a->version, a->gen);
}

int GA_Release(GA_Handle h)
{
    g_errCode = GA_OK;
    g_err[0] = '\0';
    if (h == 0) { set_err("release de handle 0"); g_errCode = GA_ERR_ARG; return GA_ERR_ARG; }
    uint32_t id = (uint32_t)(h & GA_H_ID_MAX);
    if (!g_inited || id >= g_nAssets) {
        set_err("release de id inexistente");
        g_errCode = GA_ERR_NOT_FOUND;
        return GA_ERR_NOT_FOUND;
    }
    GAAsset *a = &g_assets[id];
    if (a->refs) {
        a->refs--;
        g_stats.handlesLive--;
    }
    g_stats.releases++;
    return (int)a->refs; /* clamp: un release de más no baja de 0 */
}

const void *GA_HandleBytes(GA_Handle h, uint32_t *sizeOut)
{
    g_errCode = GA_OK;
    g_err[0] = '\0';
    if (h == 0) { set_err("handle 0 inválido"); g_errCode = GA_ERR_ARG; return NULL; }
    uint32_t id = (uint32_t)(h & GA_H_ID_MAX);
    uint32_t version = (uint32_t)((h >> GA_H_ID_BITS) & GA_H_VER_MAX);
    uint64_t gen = h >> (GA_H_ID_BITS + GA_H_VER_BITS);
    if (!g_inited || id >= g_nAssets || gen > GA_H_GEN_MAX) {
        set_err("handle mal formado");
        g_errCode = GA_ERR_ARG;
        return NULL;
    }
    const GAAsset *a = &g_assets[id];
    if (a->gen != gen || a->version != version) {
        set_err("handle caducado: re-adquiere para ver la versión nueva");
        g_errCode = GA_ERR_STALE;
        return NULL; /* jamás bytes a medias */
    }
    if (sizeOut) *sizeOut = a->size;
    return a->size ? g_arena + a->offs : NULL;
}

uint32_t GA_Refs(int id)
{
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets) return 0;
    return g_assets[id].refs;
}

int GA_GetErrorCode(void) { return g_errCode; }

/* ---------------- F0: bundles GAB1 (orden canónico id ASC) ---------------- */

#define GA_BUNDLE_MAGIC 0x31424147u /* "GAB1" little-endian */
#define GA_BUNDLE_VER 1u

typedef struct { uint8_t *buf; uint32_t cap, len; bool ok; } GAWri;
typedef struct { const uint8_t *buf; uint32_t len, pos; bool ok; } GARea;

static void w_u32(GAWri *w, uint32_t v)
{
    if (!w->ok || w->len + 4 > w->cap) { w->ok = false; return; }
    memcpy(w->buf + w->len, &v, 4);
    w->len += 4;
}

static void w_bytes(GAWri *w, const void *p, uint32_t n)
{
    if (!w->ok || w->len + n > w->cap) { w->ok = false; return; }
    if (n) memcpy(w->buf + w->len, p, n);
    w->len += n;
}

static void w_str(GAWri *w, const char *s)
{
    uint32_t n = (uint32_t)strlen(s) + 1; /* incluye el NUL */
    w_u32(w, n);
    w_bytes(w, s, n);
}

static bool r_u32(GARea *r, uint32_t *v)
{
    if (!r->ok || r->pos + 4 > r->len) { r->ok = false; return false; }
    memcpy(v, r->buf + r->pos, 4);
    r->pos += 4;
    return true;
}

static bool r_bytes(GARea *r, const uint8_t **p, uint32_t n)
{
    if (!r->ok || r->pos + n > r->len) { r->ok = false; return false; }
    *p = r->buf + r->pos;
    r->pos += n;
    return true;
}

static bool r_str(GARea *r, const char **s)
{
    uint32_t n;
    if (!r_u32(r, &n) || n == 0 || n > GA_NAME_MAX + 1) { r->ok = false; return false; }
    const uint8_t *p;
    if (!r_bytes(r, &p, n)) return false;
    if (p[n - 1] != 0) { r->ok = false; return false; }
    *s = (const char *)p;
    return true;
}

uint32_t GA_BundleSerialize(const int *ids, uint32_t n, uint8_t *buf,
                            uint32_t cap)
{
    g_errCode = GA_OK;
    g_err[0] = '\0';
    if (!g_inited || !ids || !buf) { set_err("argumentos nulos"); g_errCode = GA_ERR_ARG; return 0; }
    /* selección canónica SIN memoria: mínimo id restante (ASC, dedupe) */
    GAWri w = {buf, cap, 0, true};
    w_u32(&w, GA_BUNDLE_MAGIC);
    w_u32(&w, GA_BUNDLE_VER);
    /* primera pasada: cuenta únicos válidos */
    uint32_t nUniq = 0, last = 0;
    bool first = true;
    for (uint32_t k = 0; k < n; k++) {
        if (ids[k] < 0 || (uint32_t)ids[k] >= g_nAssets) {
            set_err("bundle: id inexistente");
            g_errCode = GA_ERR_NOT_FOUND;
            return 0;
        }
    }
    for (;;) {
        uint32_t min = g_maxAssets;
        for (uint32_t k = 0; k < n; k++) {
            uint32_t id = (uint32_t)ids[k];
            if (id >= last && id < min && (first || id != last)) {
                bool ya = false;
                for (uint32_t j = 0; j < k; j++)
                    if ((uint32_t)ids[j] == id) { ya = true; break; }
                if (!ya && id < min) min = id;
            }
        }
        if (min == g_maxAssets) break;
        nUniq++;
        last = min;
        first = false;
    }
    w_u32(&w, nUniq);
    last = 0;
    first = true;
    for (;;) { /* segunda pasada: escribe en orden ASC */
        uint32_t min = g_maxAssets;
        for (uint32_t k = 0; k < n; k++) {
            uint32_t id = (uint32_t)ids[k];
            if (id >= last && id < min && (first || id != last)) {
                bool ya = false;
                for (uint32_t j = 0; j < k; j++)
                    if ((uint32_t)ids[j] == id) { ya = true; break; }
                if (!ya && id < min) min = id;
            }
        }
        if (min == g_maxAssets) break;
        last = min;
        first = false;
        const GAAsset *a = &g_assets[min];
        w_u32(&w, min);
        w_str(&w, a->name);
        w_u32(&w, a->version);
        w_u32(&w, a->size);
        int deps[64];
        int nDeps = GA_Deps((int)min, deps, 64);
        if (nDeps < 0) nDeps = 0;
        w_u32(&w, (uint32_t)nDeps);
        for (int d = 0; d < nDeps; d++) w_str(&w, g_assets[deps[d]].name);
        if (a->size) w_bytes(&w, g_arena + a->offs, a->size);
        if (!w.ok) { set_err("bundle: no cabe en el buffer"); g_errCode = GA_ERR_FULL; return 0; }
    }
    if (!w.ok) { set_err("bundle: no cabe en el buffer"); g_errCode = GA_ERR_FULL; return 0; }
    return w.len;
}

/* entrada del bundle: cabecera + posición de deps y payload */
typedef struct {
    uint32_t idStor, version, size, nDeps;
    const char *nombre;
    uint32_t depPos, payloadPos;
} GAEntry;

static bool entry_read(GARea *r, GAEntry *e)
{
    if (!r_u32(r, &e->idStor) || !r_str(r, &e->nombre) ||
        !r_u32(r, &e->version) || !r_u32(r, &e->size) ||
        !r_u32(r, &e->nDeps))
        return false;
    e->depPos = r->pos;
    for (uint32_t d = 0; d < e->nDeps; d++) {
        const char *dep;
        if (!r_str(r, &dep)) return false;
    }
    e->payloadPos = r->pos;
    const uint8_t *p;
    return r_bytes(r, &p, e->size);
}

static bool entry_dep(GARea *r, const GAEntry *e, uint32_t idx, const char **dep)
{
    r->pos = e->depPos;
    for (uint32_t d = 0; d <= idx; d++)
        if (!r_str(r, dep)) return false;
    return true;
}

/* resolución de una causa por nombre: primero entre los assets del
 * bundle (con sus ids definitivos), luego en el registro vivo */
static int find_or_bundle(const char *name, const char (*nombresB)[GA_NAME_MAX + 1],
                          const int *idsB, uint32_t nB)
{
    for (uint32_t i = 0; i < nB; i++)
        if (strcmp(nombresB[i], name) == 0) return idsB[i];
    return GA_Find(name);
}

#define GA_BUNDLE_MAX 1024 /* techo del propio bundle (nombres en pila estática) */

int GA_BundleLoad(const uint8_t *buf, uint32_t len)
{
    g_errCode = GA_OK;
    g_err[0] = '\0';
    if (!g_inited || !buf) { set_err("argumentos nulos"); g_errCode = GA_ERR_ARG; return GA_ERR_ARG; }
    GARea r = {buf, len, 0, true};
    uint32_t magic, ver, n;
    if (!r_u32(&r, &magic) || magic != GA_BUNDLE_MAGIC ||
        !r_u32(&r, &ver) || ver != GA_BUNDLE_VER || !r_u32(&r, &n) ||
        n > GA_BUNDLE_MAX) {
        set_err("bundle: cabecera inválida");
        g_errCode = GA_ERR_ARG;
        return GA_ERR_ARG;
    }
    /* pasada 1: estructura completa + presupuestos (NADA se aplica aún) */
    uint32_t nNew = 0, totalBytes = 0, nEdgesWorst = 0;
    for (uint32_t i = 0; i < n; i++) {
        GAEntry e;
        if (!entry_read(&r, &e)) {
            set_err("bundle: truncado o corrupto");
            g_errCode = GA_ERR_ARG;
            return GA_ERR_ARG;
        }
        if (GA_Find(e.nombre) < 0) nNew++;
        totalBytes += e.size;
        nEdgesWorst += e.nDeps;
        /* entry_read ya consumió deps y payload; rebobinar aquí (entry_dep)
           dejaría r.pos en depPos y rompería la entrada siguiente */
    }
    if (r.pos != r.len) {
        set_err("bundle: bytes sobrantes al final");
        g_errCode = GA_ERR_ARG;
        return GA_ERR_ARG;
    }
    if (g_nAssets + nNew > g_maxAssets) { set_err("bundle: techo de assets"); g_errCode = GA_ERR_FULL; return GA_ERR_FULL; }
    if (g_arenaUsed + totalBytes > GA_ARENA) { set_err("bundle: arena de bytes agotada"); g_errCode = GA_ERR_FULL; return GA_ERR_FULL; }
    if (g_nEdges + nEdgesWorst > g_maxDeps) { set_err("bundle: techo de aristas"); g_errCode = GA_ERR_FULL; return GA_ERR_FULL; }
    /* nombres del bundle con sus ids definitivos (para las aristas) */
    static char nombresB[GA_BUNDLE_MAX][GA_NAME_MAX + 1];
    static int idsB[GA_BUNDLE_MAX];
    r.pos = 12;
    for (uint32_t i = 0; i < n; i++) { /* pasada 2A: registra */
        GAEntry e;
        (void)entry_read(&r, &e);
        if (GA_Find(e.nombre) < 0) GA_Id(e.nombre);
        snprintf(nombresB[i], sizeof nombresB[i], "%s", e.nombre);
        idsB[i] = GA_Find(e.nombre);
    }
    r.pos = 12;
    for (uint32_t i = 0; i < n; i++) { /* pasada 2B: aristas (tolerante) */
        GAEntry e;
        (void)entry_read(&r, &e);
        int yo = GA_Find(e.nombre);
        if (yo >= 0) {
            for (uint32_t d = 0; d < e.nDeps; d++) {
                const char *dep;
                if (!entry_dep(&r, &e, d, &dep)) break;
                int causa = find_or_bundle(dep, nombresB, idsB, n);
                if (causa >= 0 && causa != yo)
                    GA_Depend(yo, causa); /* fallo (ciclo/dup/full) = omite */
            }
        }
        r.pos = e.payloadPos + e.size; /* entry_dep rebobina a depPos:
                                          restaura al fin de la entrada */
    }
    r.pos = 12;
    for (uint32_t i = 0; i < n; i++) { /* pasada 2C: publica (versión del bundle) */
        GAEntry e;
        (void)entry_read(&r, &e);
        int yo = GA_Find(e.nombre);
        if (yo >= 0)
            publish_impl(yo, e.size ? buf + e.payloadPos : NULL, e.size, true,
                         e.version);
    }
    g_stats.dirtyNow = 0;
    for (uint32_t i = 0; i < g_nAssets; i++) if (g_assets[i].dirty) g_stats.dirtyNow++;
    return (int)n;
}

/* ---------------- F0: carga asíncrona sin hilos -------------------------- */

static void pending_quitar(int id)
{
    for (uint32_t i = 0; i < g_nPending; i++) {
        if (g_pending[i] == id) {
            memmove(g_pending + i, g_pending + i + 1,
                    (g_nPending - i - 1) * sizeof(int32_t));
            g_nPending--;
            return;
        }
    }
}

int GA_Request(int id)
{
    g_errCode = GA_OK;
    g_err[0] = '\0';
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets) {
        set_err("request de id inexistente");
        g_errCode = GA_ERR_NOT_FOUND;
        return GA_ERR_NOT_FOUND;
    }
    if (g_assets[id].pending) return GA_OK; /* idempotente */
    if (g_nPending >= g_maxAssets) { set_err("cola de pendientes llena"); g_errCode = GA_ERR_FULL; return GA_ERR_FULL; }
    g_assets[id].pending = 1;
    g_pending[g_nPending++] = id;
    g_stats.pendingNow = g_nPending;
    g_stats.requests++;
    return GA_OK;
}

bool GA_Pending(int id)
{
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets) return false;
    return g_assets[id].pending != 0;
}

int GA_Fulfill(int id, const void *bytes, uint32_t size)
{
    g_errCode = GA_OK;
    g_err[0] = '\0';
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets) {
        set_err("fulfill de id inexistente");
        g_errCode = GA_ERR_NOT_FOUND;
        return GA_ERR_NOT_FOUND;
    }
    if (!g_assets[id].pending) {
        set_err("fulfill sin petición viva");
        g_errCode = GA_ERR_NOT_FOUND;
        return GA_ERR_NOT_FOUND;
    }
    int rc = GA_Publish(id, bytes, size); /* sube versión + suciedad transitiva */
    g_assets[id].pending = 0;
    pending_quitar(id); /* FIFO intacta para los demás */
    g_stats.pendingNow = g_nPending;
    if (rc == GA_OK) g_stats.fulfills++;
    return rc;
}

int GA_Cancel(int id)
{
    g_errCode = GA_OK;
    g_err[0] = '\0';
    if (!g_inited || id < 0 || (uint32_t)id >= g_nAssets || !g_assets[id].pending) {
        set_err("cancel sin petición viva");
        g_errCode = GA_ERR_NOT_FOUND;
        return GA_ERR_NOT_FOUND;
    }
    g_assets[id].pending = 0;
    pending_quitar(id);
    g_stats.pendingNow = g_nPending;
    return GA_OK;
}
