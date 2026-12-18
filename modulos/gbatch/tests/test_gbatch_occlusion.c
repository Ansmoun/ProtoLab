#include "../src/gbatch.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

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

static GBADrawable dr(float x, float y, float z, float r, uint32_t mat,
                      uint32_t tex, uint32_t mesh)
{
    GBADrawable d;
    memset(&d, 0, sizeof d);
    d.x = x; d.y = y; d.z = z; d.radius = r;
    d.material = mat; d.texture = tex; d.mesh = mesh;
    return d;
}

static int agrega(GBADrawable d) { return GBA_Add(&d); }

typedef struct { uint8_t b[4096]; int n; } Dump;

static void dump_u32(Dump *d, uint32_t v)
{
    d->b[d->n++] = (uint8_t)(v & 0xFF);
    d->b[d->n++] = (uint8_t)((v >> 8) & 0xFF);
    d->b[d->n++] = (uint8_t)((v >> 16) & 0xFF);
    d->b[d->n++] = (uint8_t)((v >> 24) & 0xFF);
}

static void dump_frame(Dump *d)
{
    const GBAStats *s = GBA_Stats();
    d->n = 0;
    dump_u32(d, s->added);
    dump_u32(d, s->visible);
    dump_u32(d, s->culled);
    dump_u32(d, s->frustumCulled);
    dump_u32(d, s->occluded);
    dump_u32(d, s->batches);
    dump_u32(d, s->instancedBatches);
    dump_u32(d, s->drawCalls);
    dump_u32(d, (uint32_t)GBA_BatchCount());
    const uint32_t *ord = GBA_Order();
    for (uint32_t i = 0; i < s->visible; i++) dump_u32(d, ord ? ord[i] : 0xDEADBEEFu);
    for (int i = 0; i < GBA_BatchCount(); i++) {
        GBABatch b;
        if (GBA_GetBatch(i, &b) != GBA_OK) break;
        dump_u32(d, b.material); dump_u32(d, b.texture);
        dump_u32(d, b.first); dump_u32(d, b.count); dump_u32(d, b.mesh);
        d->b[d->n++] = b.instanced;
    }
}

static void depth_wall(float *depth, uint32_t w, uint32_t h, int wall)
{
    for (uint32_t y = 0; y < h; y++)
        for (uint32_t x = 0; x < w; x++)
            depth[(size_t)y * w + x] = (wall && x < w / 2) ? 0.2f : 1.0f;
}

int main(void)
{
    GTTester *t = GT_New("gbatch-occlusion");
    Dump a, b;
    float depth[16 * 16];
    GBAOcclusion occ;
    memset(&occ, 0, sizeof occ);
    occ.depth = depth;
    occ.width = 16;
    occ.height = 16;
    memcpy(occ.viewProj, ORTO, sizeof ORTO);
    occ.frame = 1;
    depth_wall(depth, 16, 16, 1);

    GT_CheckEqI64(t, GBA_Init(), GBA_OK, "Init U-9");
    GBA_BeginFrame();
    GT_CheckEqI64(t, agrega(dr(-0.5f, 0, 0.8f, 0.1f, 1, 1, 7)), 0, "id0 detrás izquierda");
    GT_CheckEqI64(t, agrega(dr(0.5f, 0, 0.8f, 0.1f, 1, 1, 7)), 1, "id1 derecha");
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &occ), GBA_OK, "oclusión frame 1");
    GT_CheckEqU64(t, GBA_Stats()->visible, 2, "frame 1: ambos visibles por anti-flicker");
    GT_CheckEqU64(t, GBA_Stats()->occluded, 0, "frame 1: cero ocluidos");
    GT_CheckEqU64(t, GBA_Stats()->drawCalls, 1, "frame 1: un lote instanciado");

    GBA_BeginFrame();
    agrega(dr(-0.5f, 0, 0.8f, 0.1f, 1, 1, 7));
    agrega(dr(0.5f, 0, 0.8f, 0.1f, 1, 1, 7));
    occ.frame = 2;
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &occ), GBA_OK, "oclusión frame 2");
    GT_CheckEqU64(t, GBA_Stats()->added, 2, "frame 2: added=2");
    GT_CheckEqU64(t, GBA_Stats()->visible, 1, "frame 2: solo derecha visible");
    GT_CheckEqU64(t, GBA_Stats()->culled, 1, "frame 2: culled=1");
    GT_CheckEqU64(t, GBA_Stats()->frustumCulled, 0, "frame 2: frustumCulled=0");
    GT_CheckEqU64(t, GBA_Stats()->occluded, 1, "frame 2: occluded=1");
    GT_CheckEqU64(t, GBA_Stats()->batches, 1, "frame 2: un lote");
    GT_CheckEqU64(t, GBA_Stats()->drawCalls, 1, "frame 2: un draw call");
    const uint32_t *ord = GBA_Order();
    GT_CheckEqU64(t, ord[0], 1, "frame 2: order contiene id1");
    dump_frame(&a);
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &occ), GBA_OK, "mismo frame 2 idempotente");
    dump_frame(&b);
    GT_CheckBytes(t, a.b, b.b, (size_t)a.n, "mismo frame: golden idempotente");
    GT_Golden(t, "tests/golden/occlusion_v1.bin", a.b, (size_t)a.n);

    GBA_BeginFrame();
    agrega(dr(-0.5f, 0, 0.8f, 0.1f, 1, 1, 7));
    agrega(dr(0.5f, 0, 0.8f, 0.1f, 1, 1, 7));
    depth_wall(depth, 16, 16, 0);
    occ.frame = 3;
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &occ), GBA_OK, "frame 3 depth despejado");
    GT_CheckEqU64(t, GBA_Stats()->visible, 2, "frame 3: recuperación inmediata");
    GT_CheckEqU64(t, GBA_Stats()->occluded, 0, "frame 3: cero ocluidos");

    GBA_BeginFrame();
    agrega(dr(-0.5f, 0, 0.8f, 0.1f, 1, 1, 7));
    agrega(dr(0.5f, 0, 0.8f, 0.1f, 1, 1, 7));
    depth_wall(depth, 16, 16, 1);
    occ.frame = 4;
    GBA_BuildOccluded(CAJA, &occ);
    GT_CheckEqU64(t, GBA_Stats()->visible, 2, "frame 4: racha reiniciada a 1");
    GBA_BeginFrame();
    agrega(dr(-0.5f, 0, 0.8f, 0.1f, 1, 1, 7));
    agrega(dr(0.5f, 0, 0.8f, 0.1f, 1, 1, 7));
    occ.frame = 5;
    GBA_BuildOccluded(CAJA, &occ);
    GT_CheckEqU64(t, GBA_Stats()->visible, 1, "frame 5: segunda oclusión consecutiva");
    GT_CheckEqU64(t, GBA_Stats()->occluded, 1, "frame 5: occluded=1");

    occ.frame = 4;
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &occ), GBA_ERR_STATE,
                  "retroceso de secuencia = STATE");

    GT_CheckEqI64(t, GBA_Init(), GBA_OK, "re-Init para validación");
    GBA_BeginFrame();
    agrega(dr(0, 0, 0.8f, 0.1f, 1, 1, 7));
    occ.frame = 0;
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &occ), GBA_ERR_ARG, "frame 0 = ARG");
    occ.frame = 1;
    occ.depth = NULL;
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &occ), GBA_ERR_ARG, "depth NULL = ARG");
    occ.depth = depth;
    occ.width = 0;
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &occ), GBA_ERR_ARG, "width 0 = ARG");
    occ.width = 16;
    depth[0] = NAN;
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &occ), GBA_ERR_ARG, "depth NaN = ARG");
    depth_wall(depth, 16, 16, 1);
    occ.viewProj[3] = NAN;
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &occ), GBA_ERR_ARG, "matriz NaN = ARG");
    memcpy(occ.viewProj, ORTO, sizeof ORTO);

    GBA_BeginFrame();
    agrega(dr(12, 0, 0.8f, 0.1f, 1, 1, 7));
    agrega(dr(0.5f, 0, 0.8f, 0.1f, 1, 1, 7));
    occ.frame = 2;
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &occ), GBA_OK, "frustum + oclusión");
    GT_CheckEqU64(t, GBA_Stats()->added, 2, "frustum: added=2");
    GT_CheckEqU64(t, GBA_Stats()->frustumCulled, 1, "frustum: uno fuera");
    GT_CheckEqU64(t, GBA_Stats()->occluded, 0, "frustum: el visible no se ocluye");
    GT_CheckEqU64(t, GBA_Stats()->visible, 1, "frustum: visible=1");
    GT_CheckEqU64(t, GBA_Stats()->culled, 1, "frustum: culled=1");

    GBA_BeginFrame();
    agrega(dr(0, 0, 0.8f, 0.1f, 1, 1, 7));
    GBA_Build(CAJA);
    dump_frame(&a);
    GBA_BeginFrame();
    agrega(dr(0, 0, 0.8f, 0.1f, 1, 1, 7));
    GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, NULL), GBA_OK, "occ NULL = Build");
    dump_frame(&b);
    GT_CheckBytes(t, a.b, b.b, (size_t)a.n, "occ NULL conserva salida U-3");

    GBA_Init();
    {
        float perspDepth[16 * 16];
        for (int i = 0; i < 16 * 16; i++) perspDepth[i] = 0.5f;
        const float persp[16] = {
            1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, -1,
            0, 0, 1, 0
        };
        GBAOcclusion p;
        memset(&p, 0, sizeof p);
        p.depth = perspDepth;
        p.width = 16;
        p.height = 16;
        memcpy(p.viewProj, persp, sizeof persp);
        p.frame = 1;
        GBADrawable far = dr(0.5f, 0, 2.0f, 0.1f, 1, 1, 7);
        GBADrawable near = dr(0.5f, 0, 0.5f, 0.1f, 1, 1, 7);
        for (int frame = 1; frame <= 2; frame++) {
            GBA_BeginFrame();
            agrega(far);
            agrega(near);
            p.frame = (uint32_t)frame;
            GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &p), GBA_OK,
                          "perspectiva: Build");
            if (frame == 1) {
                GT_CheckEqU64(t, GBA_Stats()->visible, 2,
                              "perspectiva frame 1: anti-flicker");
            } else {
                GT_CheckEqU64(t, GBA_Stats()->visible, 1,
                              "perspectiva frame 2: solo cercano");
                GT_CheckEqU64(t, GBA_Stats()->occluded, 1,
                              "perspectiva frame 2: lejano ocluido");
                GT_CheckEqU64(t, GBA_Order()[0], 1,
                              "perspectiva frame 2: order cercano");
            }
        }
        GBA_Init();
        GBA_BeginFrame();
        GBADrawable behindCamera = dr(0.5f, 0, -1.0f, 0.1f, 1, 1, 7);
        agrega(behindCamera);
        p.frame = 1;
        GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &p), GBA_OK,
                      "clipW<=0: Build");
        GT_CheckEqU64(t, GBA_Stats()->visible, 1,
                      "clipW<=0: no se ocluye por conservadurismo");
        GT_CheckEqU64(t, GBA_Stats()->occluded, 0,
                      "clipW<=0: occluded=0");
    }

    GBA_Init();
    GBA_BeginFrame();
    {
        enum { BW = 640, BH = 360, N = 10000 };
        static float deep[BW * BH];
        for (int i = 0; i < BW * BH; i++) deep[i] = 1.0f;
        GBAOcclusion big;
        memset(&big, 0, sizeof big);
        big.depth = deep;
        big.width = BW;
        big.height = BH;
        memcpy(big.viewProj, ORTO, sizeof ORTO);
        big.frame = 1;
        uint32_t rng = 0x9E3779B9u;
        for (int i = 0; i < N; i++) {
            rng = rng * 1664525u + 1013904223u;
            float x = (float)(rng % 1801) / 1000.0f - 0.9f;
            rng = rng * 1664525u + 1013904223u;
            float y = (float)(rng % 1801) / 1000.0f - 0.9f;
            GT_CheckEqI64(t, agrega(dr(x, y, 0.8f, 0.01f, rng % 8,
                                      (rng >> 8) % 8, rng % 512)), i,
                          "presupuesto U-9: Add");
        }
        GT_CheckEqI64(t, GBA_BuildOccluded(CAJA, &big), GBA_OK, "presupuesto U-9: warmup");
        double mejor = 1e9;
        for (int m = 0; m < 1000; m++) {
            double t0 = GT_NowMs();
            GBA_BuildOccluded(CAJA, &big);
            double dt = GT_NowMs() - t0;
            if (dt < mejor) mejor = dt;
        }
#ifdef __SANITIZE_ADDRESS__
        GT_Budget(t, "BuildOccluded 10k depth 640x360 (relajado ASan)", mejor, 4.00);
        printf("nota ASan U-9: limite relajado x4; medicion = %.6f ms\n", mejor);
#else
        GT_Budget(t, "BuildOccluded 10k depth 640x360", mejor, 1.00);
        printf("presupuesto U-9: BuildOccluded 10k depth 640x360 (min de 1000) = %.6f ms (<= 1.00)\n",
               mejor);
#endif
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
