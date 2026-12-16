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
} GAAsset;

typedef struct {
    uint32_t dependiente;
    uint32_t causa;
} GAEdge;

static GAAsset  *g_assets = NULL;
static GAEdge   *g_edges  = NULL;
static uint8_t  *g_arena  = NULL;
static size_t    g_arenaUsed = 0;
static uint32_t  g_maxAssets = 0, g_nAssets = 0, g_maxDeps = 0, g_nEdges = 0;
static GAStats   g_stats;
static char      g_err[96];
static bool      g_inited = false;

static void set_err(const char *m) { snprintf(g_err, sizeof g_err, "%s", m); }

int GA_Init(const GAConfig *cfg)
{
    if (g_inited || !cfg) return -1;
    g_maxAssets = cfg->maxAssets ? cfg->maxAssets : 1024;
    g_maxDeps = cfg->maxDeps ? cfg->maxDeps : 4096;
    g_assets = (GAAsset *)calloc(g_maxAssets, sizeof(GAAsset));
    g_edges = (GAEdge *)calloc(g_maxDeps, sizeof(GAEdge));
    g_arena = (uint8_t *)malloc(GA_ARENA);
    if (!g_assets || !g_edges || !g_arena) { free(g_assets); free(g_edges);
        free(g_arena); g_assets = NULL; g_edges = NULL; g_arena = NULL; return -1; }
    g_nAssets = g_nEdges = 0; g_arenaUsed = 0;
    memset(&g_stats, 0, sizeof g_stats);
    g_err[0] = '\0';
    g_inited = true;
    return 0;
}

void GA_Shutdown(void)
{
    if (!g_inited) return;
    free(g_assets); free(g_edges); free(g_arena);
    g_assets = NULL; g_edges = NULL; g_arena = NULL;
    g_maxAssets = g_nAssets = g_maxDeps = g_nEdges = g_arenaUsed = 0;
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

int GA_Publish(int id, const void *bytes, uint32_t size)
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
    a->version++;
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
