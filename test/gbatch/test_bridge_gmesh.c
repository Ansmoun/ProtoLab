#include "gbatch.h"
#include "gmesh.h"

#include <stdio.h>
#include <string.h>

static int g_pass, g_fail;

#define CHECK(cond) do { \
    if (cond) g_pass++; \
    else { g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
} while (0)

static const float CAJA[GBA_PLANES][4] = {
    { 1, 0, 0, 10 }, { -1, 0, 0, 10 },
    { 0, 1, 0, 10 }, { 0, -1, 0, 10 },
    { 0, 0, 1, 10 }, { 0, 0, -1, 10 }
};

int main(void) {
    GME_Init();
    float center[3] = {0, 0, 0}, half[3] = {1, 1, 1};
    uint8_t color[4] = {100, 150, 200, 255};
    int a = GME_KitBox("a", center, half, 0.2f, 0.1f, color, 1);
    int b = GME_KitBox("b", center, half, 0.2f, 0.1f, color, 2);
    int sources[2] = {a, b};
    int merged = GME_KitMerge("merged", sources, 2, 0.0f);
    CHECK(a >= 0 && b >= 0 && merged >= 0);
    const GMELodInfo *mi = GME_GetLODInfo(merged, 0);
    CHECK(mi && mi->vertCount == 192 && mi->indexCount == 264);

    GBA_Init();
    GBADrawable d;
    memset(&d, 0, sizeof d);
    d.radius = 2.0f;
    d.material = 7;
    d.texture = 7;
    d.mesh = (uint32_t)merged;
    CHECK(GBA_Add(&d) == 0);
    CHECK(GBA_Add(&d) == 1);
    CHECK(GBA_Build(CAJA) == GBA_OK);
    const GBAStats *st = GBA_Stats();
    CHECK(st->visible == 2);
    CHECK(st->batches == 1);
    CHECK(st->instancedBatches == 1);
    CHECK(st->drawCalls == 1);
    GBABatch batch;
    CHECK(GBA_GetBatch(0, &batch) == GBA_OK);
    CHECK(batch.count == 2 && batch.instanced == 1 && batch.mesh == (uint32_t)merged);

    GBA_Shutdown();
    GME_Shutdown();
    printf("gbatch-gmesh bridge: %d checks, %d fallos\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
