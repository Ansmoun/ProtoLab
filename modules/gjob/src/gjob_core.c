/* gjob — núcleo (C99 puro, sin malloc tras Init, sin reloj del sistema) */
#include "gjob.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    GJJob     def;
    void     *output;        /* salida de work esta frame (para reduce/get) */
    uint64_t  deferredTotal;
    bool      ranThisFrame;
} GJSlot;

static GJSlot  *g_slots    = NULL;
static char   (*g_names)[32] = NULL;
static uint32_t g_maxJobs  = 0;
static uint32_t g_nJobs    = 0;
static uint32_t g_budget   = 0;
static GJStats  g_stats;
static char     g_err[96];
static bool     g_inited   = false;
static bool     g_inFrame  = false;

/* Orden fijo: la declaración es la pasada topológica. Al definir un job
 * con prereq ya definido queda garantizado que el prereq tiene índice
 * menor; ejecutar en orden de índice respeta las dependencias sin
 * grafo, sin cola y sin búsqueda: O(n) por frame, determinista. */

static int  g_depsOk = 1;

int GJ_Init(const GJConfig *cfg)
{
    if (g_inited || !cfg) return -1;
    g_maxJobs = cfg->maxJobs ? cfg->maxJobs : 256;
    g_budget  = cfg->frameBudget;
    g_slots = (GJSlot *)calloc(g_maxJobs, sizeof(GJSlot));
    g_names = (char (*)[32])calloc(g_maxJobs, 32);
    if (!g_slots || !g_names) { free(g_slots); free(g_names);
                                g_slots = NULL; g_names = NULL; return -1; }
    g_nJobs = 0; g_err[0] = '\0'; g_depsOk = 1;
    memset(&g_stats, 0, sizeof g_stats); /* re-Init sin estado rancio */
    g_inited = true; g_inFrame = false;
    return 0;
}

void GJ_Shutdown(void)
{
    free(g_slots); free(g_names);
    g_slots = NULL; g_names = NULL;
    g_nJobs = g_maxJobs = g_budget = 0;
    g_inited = false; g_inFrame = false;
}

static void set_err(const char *m) { snprintf(g_err, sizeof g_err, "%s", m); }

int GJ_Define(const GJJob *job)
{
    if (!g_inited) { set_err("no iniciado"); return GJ_ERR_ARG; }
    if (g_inFrame) { set_err("no se define dentro del frame"); return GJ_ERR_ARG; }
    if (!job || !job->work) { set_err("job sin work"); return GJ_ERR_ARG; }
    if (job->prereq != 0) {
        if (job->prereq > g_nJobs) { set_err("prereq no declarado antes");
                                     return GJ_ERR_ARG; }
    }
    if (g_nJobs >= g_maxJobs) { set_err("presupuesto de trabajos agotado");
                                return GJ_ERR_FULL; }
    GJSlot *s = &g_slots[g_nJobs];
    memset(s, 0, sizeof *s);
    s->def = *job;
    if (job->name) { snprintf(g_names[g_nJobs], 32, "%s", job->name); s->def.name = NULL; }
    return (int)g_nJobs++;
}

int GJ_Count(void) { return g_inited ? (int)g_nJobs : -1; }

int GJ_Find(const char *name)
{
    if (!g_inited || !name) return -1;
    for (uint32_t i = 0; i < g_nJobs; i++)
        if (g_names[i][0] && strcmp(g_names[i], name) == 0) return (int)i;
    return -1;
}

void GJ_FrameBegin(void)
{
    if (!g_inited) return;
    g_stats.ran = 0; g_stats.deferred = 0; g_stats.costUsed = 0;
    g_inFrame = true;
    for (uint32_t i = 0; i < g_nJobs; i++) { g_slots[i].output = NULL;
                                             g_slots[i].ranThisFrame = false; }
}

int GJ_RunAll(void *ctx)
{
    if (!g_inited || !g_inFrame) { set_err("fuera de frame"); return GJ_ERR_ARG; }
    uint32_t left = g_budget;
    for (uint32_t i = 0; i < g_nJobs; i++) {
        GJSlot *s = &g_slots[i];
        if (s->def.prereq != 0 && !g_slots[s->def.prereq - 1].ranThisFrame) {
            /* prereq aplazado por presupuesto: el hijo se aplaza con él */
            s->deferredTotal++; g_stats.deferred++; g_stats.deferredTotal++;
            continue;
        }
        if (g_budget && s->def.cost > left) {
            s->deferredTotal++; g_stats.deferred++; g_stats.deferredTotal++;
            continue;
        }
        void *out = NULL;
        int rc = s->def.work(s->def.user, ctx, &out);
        if (rc < 0) { set_err("work devolvió error"); return (int)i; }
        s->output = out;
        s->ranThisFrame = true;
        g_stats.ran++;
        if (g_budget) left -= s->def.cost;
        g_stats.costUsed = g_budget ? (g_budget - left) : 0;
    }
    return 0;
}

int GJ_Reduce(GJReduceFn reduce, void *reduceUser, void *ctx)
{
    if (!g_inited || !reduce) { set_err("reduce nulo o fuera de frame");
                                return GJ_ERR_ARG; }
    (void)ctx;
    /* ORDEN DE REDUCCIÓN FIJO: índice de declaración, solo ejecutados.
     * Nunca orden de terminación: mismo resultado que single-hilo. */
    for (uint32_t i = 0; i < g_nJobs; i++)
        if (g_slots[i].ranThisFrame) reduce(g_slots[i].output, reduceUser);
    return 0;
}

const GJStats *GJ_Stats(void) { return g_inited ? &g_stats : NULL; }

int GJ_Output(int id, void **out)
{
    if (!g_inited || id < 0 || (uint32_t)id >= g_nJobs) return GJ_ERR_NOT_FOUND;
    if (!out) return GJ_ERR_ARG;
    *out = g_slots[id].output;
    return g_slots[id].ranThisFrame ? 0 : GJ_ERR_NOT_FOUND;
}

uint64_t GJ_DeferredCount(int id)
{
    if (!g_inited || id < 0 || (uint32_t)id >= g_nJobs) return 0;
    return g_slots[id].deferredTotal;
}

const char *GJ_GetError(void) { return g_err; }
