#include "../src/gbatch.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define W 16
#define H 16
#define MAXD 8
#define ITERS 12000u

static const float CAJA[GBA_PLANES][4] = {
    { 1, 0, 0, 10 }, { -1, 0, 0, 10 },
    { 0, 1, 0, 10 }, { 0, -1, 0, 10 },
    { 0, 0, 1, 10 }, { 0, 0, -1, 10 }
};

static const float ORTO[16] = {
    1, 0, 0, 0,
    0, 1, 0, 0,
    0, 0, 2, -1,
    0, 0, 0, 1
};

typedef struct {
    GBADrawable d[MAXD];
    int n;
    float depth[W * H];
    uint32_t modelFrame[MAXD];
    uint8_t modelStreak[MAXD];
    uint8_t modelResult[MAXD];
    int vis[MAXD];
    int nVis;
    int frustumCulled;
    int occluded;
    GBABatch batches[MAXD];
    int nBatches;
    uint32_t drawCalls;
    uint32_t instancedBatches;
    uint8_t snap[2048];
    int snapLen;
} Ctx;

static uint64_t key_model(const Ctx *c, int id)
{
    return ((uint64_t)c->d[id].material << 32) |
           ((uint64_t)c->d[id].texture << 16) | (uint64_t)id;
}

static int frustum_model(const GBADrawable *d)
{
    for (int p = 0; p < GBA_PLANES; p++) {
        float dist = CAJA[p][0] * d->x + CAJA[p][1] * d->y +
                     CAJA[p][2] * d->z + CAJA[p][3];
        if (dist < -d->radius) return 0;
    }
    return 1;
}

static int occ_model(const Ctx *c, int id)
{
    const GBADrawable *d = &c->d[id];
    float minSX = 1.0e30f, maxSX = -1.0e30f;
    float minSY = 1.0e30f, maxSY = -1.0e30f;
    float zNear = 1.0e30f;
    for (int corner = 0; corner < 8; corner++) {
        float x = d->x + ((corner & 1) ? d->radius : -d->radius);
        float y = d->y + ((corner & 2) ? d->radius : -d->radius);
        float z = d->z + ((corner & 4) ? d->radius : -d->radius);
        if (z < 0.0f || z > 1.0f) return 0;
        float sx = (0.5f * x + 0.5f) * (float)(W - 1);
        float sy = (0.5f - 0.5f * y) * (float)(H - 1);
        if (sx < minSX) minSX = sx;
        if (sx > maxSX) maxSX = sx;
        if (sy < minSY) minSY = sy;
        if (sy > maxSY) maxSY = sy;
        if (z < zNear) zNear = z;
    }
    if (maxSX < 0.0f || minSX > (float)(W - 1) ||
        maxSY < 0.0f || minSY > (float)(H - 1)) return 0;
    if (minSX < 0.0f) minSX = 0.0f;
    if (maxSX > (float)(W - 1)) maxSX = (float)(W - 1);
    if (minSY < 0.0f) minSY = 0.0f;
    if (maxSY > (float)(H - 1)) maxSY = (float)(H - 1);
    int cx0 = (int)(minSX * (float)W / (float)W);
    int cx1 = (int)(maxSX * (float)W / (float)W);
    int cy0 = (int)(minSY * (float)H / (float)H);
    int cy1 = (int)(maxSY * (float)H / (float)H);
    if (cx0 < 0) cx0 = 0;
    if (cy0 < 0) cy0 = 0;
    if (cx0 >= W) cx0 = W - 1;
    if (cy0 >= H) cy0 = H - 1;
    if (cx1 < cx0) cx1 = cx0;
    if (cy1 < cy0) cy1 = cy0;
    if (cx1 >= W) cx1 = W - 1;
    if (cy1 >= H) cy1 = H - 1;
    for (int cy = cy0; cy <= cy1; cy++) {
        for (int cx = cx0; cx <= cx1; cx++) {
            if (c->depth[cy * W + cx] >= zNear - 1.0e-6f) return 0;
        }
    }
    return 1;
}

static int decide_model(Ctx *c, int id, int now, uint32_t frame)
{
    if (c->modelFrame[id] == frame) return c->modelResult[id];
    if (c->modelFrame[id] + 1u == frame) {
        if (now) {
            if (c->modelStreak[id] < 255u) c->modelStreak[id]++;
        } else {
            c->modelStreak[id] = 0;
        }
    } else {
        c->modelStreak[id] = now ? 1u : 0u;
    }
    c->modelFrame[id] = frame;
    c->modelResult[id] = (now && c->modelStreak[id] >= 2u) ? 1u : 0u;
    return c->modelResult[id];
}

static void model_frame(Ctx *c, uint32_t frame)
{
    c->nVis = 0;
    c->frustumCulled = 0;
    c->occluded = 0;
    for (int i = 0; i < c->n; i++) {
        int fvis = frustum_model(&c->d[i]);
        int now = fvis ? occ_model(c, i) : 0;
        int result = decide_model(c, i, now, frame);
        if (!fvis) {
            c->frustumCulled++;
        } else if (result) {
            c->occluded++;
        } else {
            c->vis[c->nVis++] = i;
        }
    }
    for (int i = 1; i < c->nVis; i++) {
        int id = c->vis[i];
        uint64_t k = key_model(c, id);
        int j = i - 1;
        while (j >= 0 && key_model(c, c->vis[j]) > k) {
            c->vis[j + 1] = c->vis[j];
            j--;
        }
        c->vis[j + 1] = id;
    }
    c->nBatches = 0;
    c->drawCalls = 0;
    c->instancedBatches = 0;
    int i = 0;
    while (i < c->nVis) {
        int j = i + 1;
        uint32_t mesh = c->d[c->vis[i]].mesh;
        int instanced = 1;
        while (j < c->nVis &&
               c->d[c->vis[j]].material == c->d[c->vis[i]].material &&
               c->d[c->vis[j]].texture == c->d[c->vis[i]].texture) {
            if (c->d[c->vis[j]].mesh != mesh) instanced = 0;
            j++;
        }
        GBABatch *b = &c->batches[c->nBatches++];
        b->material = c->d[c->vis[i]].material;
        b->texture = c->d[c->vis[i]].texture;
        b->first = (uint32_t)i;
        b->count = (uint32_t)(j - i);
        b->mesh = instanced ? mesh : 0;
        b->instanced = (uint8_t)instanced;
        c->drawCalls += instanced ? 1u : (uint32_t)(j - i);
        c->instancedBatches += (uint32_t)instanced;
        i = j;
    }
}

static int compare_model(const Ctx *c, uint32_t caso, uint32_t frame)
{
    const GBAStats *s = GBA_Stats();
    if (s->added != (uint32_t)c->n || s->visible != (uint32_t)c->nVis ||
        s->culled != (uint32_t)(c->n - c->nVis) ||
        s->frustumCulled != (uint32_t)c->frustumCulled ||
        s->occluded != (uint32_t)c->occluded ||
        s->batches != (uint32_t)c->nBatches ||
        s->instancedBatches != c->instancedBatches || s->drawCalls != c->drawCalls) {
        printf("fuzz oclusion caso %u frame %u: stats no cuadran\n", caso, frame);
        return 10;
    }
    if (GBA_BatchCount() != c->nBatches) return 11;
    const uint32_t *ord = GBA_Order();
    for (int i = 0; i < c->nVis; i++) {
        if (!ord || ord[i] != (uint32_t)c->vis[i]) {
            printf("fuzz oclusion caso %u frame %u: orden[%d]\n", caso, frame, i);
            return 12;
        }
    }
    for (int i = 0; i < c->nBatches; i++) {
        GBABatch b;
        if (GBA_GetBatch(i, &b) != GBA_OK ||
            b.material != c->batches[i].material || b.texture != c->batches[i].texture ||
            b.first != c->batches[i].first || b.count != c->batches[i].count ||
            b.mesh != c->batches[i].mesh || b.instanced != c->batches[i].instanced) {
            printf("fuzz oclusion caso %u frame %u: lote %d\n", caso, frame, i);
            return 13;
        }
    }
    return 0;
}

static void dump_u32(uint8_t *b, int *n, uint32_t v)
{
    b[(*n)++] = (uint8_t)(v & 0xFF);
    b[(*n)++] = (uint8_t)((v >> 8) & 0xFF);
    b[(*n)++] = (uint8_t)((v >> 16) & 0xFF);
    b[(*n)++] = (uint8_t)((v >> 24) & 0xFF);
}

static void snapshot(Ctx *c)
{
    const GBAStats *s = GBA_Stats();
    c->snapLen = 0;
    dump_u32(c->snap, &c->snapLen, s->added);
    dump_u32(c->snap, &c->snapLen, s->visible);
    dump_u32(c->snap, &c->snapLen, s->culled);
    dump_u32(c->snap, &c->snapLen, s->frustumCulled);
    dump_u32(c->snap, &c->snapLen, s->occluded);
    dump_u32(c->snap, &c->snapLen, s->batches);
    dump_u32(c->snap, &c->snapLen, s->instancedBatches);
    dump_u32(c->snap, &c->snapLen, s->drawCalls);
    const uint32_t *ord = GBA_Order();
    for (uint32_t i = 0; i < s->visible; i++) dump_u32(c->snap, &c->snapLen, ord[i]);
    for (int i = 0; i < GBA_BatchCount(); i++) {
        GBABatch b;
        GBA_GetBatch(i, &b);
        dump_u32(c->snap, &c->snapLen, b.material);
        dump_u32(c->snap, &c->snapLen, b.texture);
        dump_u32(c->snap, &c->snapLen, b.first);
        dump_u32(c->snap, &c->snapLen, b.count);
        dump_u32(c->snap, &c->snapLen, b.mesh);
        c->snap[c->snapLen++] = b.instanced;
    }
}

static int fuzz_case(uint32_t caso, uint32_t a, uint32_t b, void *ud)
{
    Ctx *c = (Ctx *)ud;
    uint32_t rng = a ^ (b * 2654435761u) ^ 0x853C49E7u;
#define RND() (rng = rng * 1664525u + 1013904223u)
    (void)caso;
    GBA_Init();
    memset(c->modelFrame, 0, sizeof c->modelFrame);
    memset(c->modelStreak, 0, sizeof c->modelStreak);
    memset(c->modelResult, 0, sizeof c->modelResult);
    c->n = (int)(RND() % MAXD) + 1;
    for (int i = 0; i < c->n; i++) {
        memset(&c->d[i], 0, sizeof c->d[i]);
        c->d[i].x = (float)(RND() % 2401) / 1000.0f - 1.2f;
        c->d[i].y = (float)(RND() % 2401) / 1000.0f - 1.2f;
        if (RND() % 17u == 0) c->d[i].x = 12.0f;
        c->d[i].z = 0.25f + (float)(RND() % 51) / 100.0f;
        c->d[i].radius = (float)(RND() % 11) / 100.0f;
        c->d[i].material = RND() % 3u;
        c->d[i].texture = RND() % 2u;
        c->d[i].mesh = RND() % 3u;
    }
    GBAOcclusion occ;
    memset(&occ, 0, sizeof occ);
    occ.depth = c->depth;
    occ.width = W;
    occ.height = H;
    memcpy(occ.viewProj, ORTO, sizeof ORTO);
    for (uint32_t frame = 1; frame <= 3; frame++) {
        if (frame == 1 || caso % 3u != 0) {
            for (int p = 0; p < W * H; p++) {
                switch (RND() % 4u) {
                case 0: c->depth[p] = 0.10f; break;
                case 1: c->depth[p] = 0.35f; break;
                case 2: c->depth[p] = 0.65f; break;
                default: c->depth[p] = 1.0f; break;
                }
            }
        }
        occ.frame = frame;
        GBA_BeginFrame();
        for (int i = 0; i < c->n; i++)
            if (GBA_Add(&c->d[i]) != i) return 2;
        if (GBA_BuildOccluded(CAJA, &occ) != GBA_OK) return 3;
        model_frame(c, frame);
        int rc = compare_model(c, caso, frame);
        if (rc) return rc;
    }
    snapshot(c);
#undef RND
    return 0;
}

int main(void)
{
    GTTester *t = GT_New("gbatch-fuzz-occlusion");
    static Ctx ctx;
    memset(&ctx, 0, sizeof ctx);
    GT_Fuzz(t, "gbatch oclusion frames", 0x6F633235u, ITERS, fuzz_case, &ctx);
    GT_CheckEqU64(t, (uint64_t)ctx.snapLen > 8 ? 1 : 0, 1,
                  "snapshot oclusión capturado");
    GT_Golden(t, "tests/golden/fuzz_occlusion_v1.bin", ctx.snap,
              (size_t)ctx.snapLen);
    GBA_Shutdown();
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
