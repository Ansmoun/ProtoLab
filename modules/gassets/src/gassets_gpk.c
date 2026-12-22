/* gassets_gpk — núcleo del puente (solo APIs públicas de gassets y gpack) */
#include "gassets_gpk.h"

#include <string.h>

static const GPKPack *g_sources[GAGPK_MAX_SOURCES];
static int g_nSources = 0;

int GA_GPK_RegisterSource(const GPKPack *pack)
{
    if (!pack) return -2;
    if (g_nSources >= GAGPK_MAX_SOURCES) return -1;
    g_sources[g_nSources++] = pack;
    return 0;
}

int GA_GPK_SourceCount(void) { return g_nSources; }

void GA_GPK_ResetSources(void) { g_nSources = 0; }

int GA_GPK_WhereIs(int assetId)
{
    const char *name = GA_Name(assetId);
    if (!name) return -1;
    /* última fuente primero (parche sobre base) */
    for (int s = g_nSources - 1; s >= 0; s--)
        if (GPK_Find(g_sources[s], name) >= 0) return s;
    return -1;
}

int GA_GPK_Import(int assetId)
{
    const char *name = GA_Name(assetId);
    if (!name) return GA_ERR_ARG;
    for (int s = g_nSources - 1; s >= 0; s--) {
        int32_t i = GPK_Find(g_sources[s], name);
        if (i < 0) continue;
        return GA_Publish(assetId, GPK_Data(g_sources[s], (uint32_t)i),
                          GPK_Size(g_sources[s], (uint32_t)i));
    }
    return GA_ERR_NOT_FOUND;
}
