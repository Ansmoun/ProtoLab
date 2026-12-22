/* test_gbatch.c — oráculo de gbatch sobre gtest (framework de la casa).
 * Checks exactos de validación, culling en puntos calibrados (dentro /
 * fuera / interseca), orden estable con intercalado conocido, lotes e
 * instancing exactos (10k del mismo mesh), errores como valores,
 * idempotencia de Build, gemelas A/B byte a byte + golden binaria del
 * frame + presupuesto GT_Budget (§5: 10k drawables <= 1.00 ms).
 * Determinista, sin reloj en la lógica. */
#include "../../modulos/gbatch/src/gbatch.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* Caja de referencia: |x|,|y|,|z| <= 10 para un punto (radio aparte). */
static const float CAJA[GBA_PLANES][4] = {
    { 1, 0, 0, 10 }, { -1, 0, 0, 10 },
    { 0, 1, 0, 10 }, { 0, -1, 0, 10 },
    { 0, 0, 1, 10 }, { 0, 0, -1, 10 }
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

/* GBA_Add toma puntero: helper para literales construidos por dr() */
static int agrega(GBADrawable d) { return GBA_Add(&d); }

/* Serialización determinista del frame (orden + lotes campo a campo:
 * jamás structs crudos con padding). */
typedef struct { uint8_t b[GBA_MAX_DRAWABLES * 4 + GBA_MAX_BATCHES * 17 + 8]; int n; } Dump;

static void dump_u32(Dump *d, uint32_t v)
{
    d->b[d->n++] = (uint8_t)(v & 0xFF);
    d->b[d->n++] = (uint8_t)((v >> 8) & 0xFF);
    d->b[d->n++] = (uint8_t)((v >> 16) & 0xFF);
    d->b[d->n++] = (uint8_t)((v >> 24) & 0xFF);
}

static void dump_frame(Dump *d)
{
    d->n = 0;
    const uint32_t *ord = GBA_Order();
    dump_u32(d, (uint32_t)GBA_Count());
    dump_u32(d, (uint32_t)GBA_BatchCount());
    for (int i = 0; i < GBA_Count(); i++) dump_u32(d, ord ? ord[i] : 0xDEADBEEFu);
    for (int i = 0; i < GBA_BatchCount(); i++) {
        GBABatch b;
        if (GBA_GetBatch(i, &b) != GBA_OK) break;
        dump_u32(d, b.material); dump_u32(d, b.texture);
        dump_u32(d, b.first); dump_u32(d, b.count); dump_u32(d, b.mesh);
        d->b[d->n++] = b.instanced;
    }
}

int main(void)
{
    GTTester *t = GT_New("gbatch");
    Dump a, b2;

    /* Planos inválidos: |n| = 2 en el plano 3. */
    const float MALOS[GBA_PLANES][4] = {
        { 1, 0, 0, 10 }, { -1, 0, 0, 10 },
        { 0, 1, 0, 10 }, { 0, -2, 0, 10 },
        { 0, 0, 1, 10 }, { 0, 0, -1, 10 }
    };

    /* ---- 1. Init y validación de Add (errores como valores) ---- */
    GT_CheckEqI64(t, GBA_Init(), GBA_OK, "Init ok");
    GT_CheckEqI64(t, GBA_Add(NULL), GBA_ERR_ARG, "Add(NULL) = ARG");
    GBADrawable d = dr(0, 0, 0, NAN, 1, 1, 0);
    GT_CheckEqI64(t, GBA_Add(&d), GBA_ERR_ARG, "radius NaN = ARG");
    d = dr(0, 0, 0, INFINITY, 1, 1, 0);
    GT_CheckEqI64(t, GBA_Add(&d), GBA_ERR_ARG, "radius inf = ARG");
    d = dr(0, 0, 0, -0.5f, 1, 1, 0);
    GT_CheckEqI64(t, GBA_Add(&d), GBA_ERR_ARG, "radius negativo = ARG");
    d = dr(0, 0, 0, 1, 0x10000, 1, 0);
    GT_CheckEqI64(t, GBA_Add(&d), GBA_ERR_ARG, "material > 0xFFFF = ARG");
    d = dr(0, 0, 0, 1, 1, 0x20000, 0);
    GT_CheckEqI64(t, GBA_Add(&d), GBA_ERR_ARG, "texture > 0xFFFF = ARG");
    d = dr(0, 0, 0, 1, 1, 1, 0);
    d.flags = 1;
    GT_CheckEqI64(t, GBA_Add(&d), GBA_ERR_ARG, "flags != 0 = ARG");
    GT_CheckEqI64(t, GBA_Add(&(GBADrawable){0}), 0, "Add cero válido: id 0");
    GT_CheckEqI64(t, GBA_Count(), 1, "Count tras 1 Add");

    /* ---- 2. Culling en puntos calibrados (caja ±10) ---- */
    GBA_BeginFrame();
    GT_CheckEqI64(t, agrega(dr(0, 0, 0, 1, 0, 0, 0)), 0, "centro: id 0");
    GT_CheckEqI64(t, agrega(dr(12, 0, 0, 1, 0, 0, 0)), 1, "fuera +x: id 1");
    GT_CheckEqI64(t, agrega(dr(0, 0, -12, 1, 0, 0, 0)), 2, "fuera -z: id 2");
    GT_CheckEqI64(t, agrega(dr(10.5f, 0, 0, 1, 0, 0, 0)), 3, "borde +x: interseca");
    GT_CheckEqI64(t, agrega(dr(12, 0, 0, 2.5f, 0, 0, 0)), 4, "fuera pero radio alcanza");
    GT_CheckEqI64(t, agrega(dr(0, -20, 0, 1, 0, 0, 0)), 5, "fuera -y: id 5");
    GT_CheckEqI64(t, GBA_Build(CAJA), GBA_OK, "Build caja");
    const GBAStats *st = GBA_Stats();
    GT_CheckEqU64(t, st->added, 6, "added=6");
    GT_CheckEqU64(t, st->visible, 3, "visible=3 (centro, borde, radio alcanza)");
    GT_CheckEqU64(t, st->culled, 3, "culled=3");
    const uint32_t *ord = GBA_Order();
    GT_CheckEqU64(t, ord[0], 0, "orden[0] = centro (seq)");
    GT_CheckEqU64(t, ord[1], 3, "orden[1] = borde");
    GT_CheckEqU64(t, ord[2], 4, "orden[2] = radio alcanza");

    /* ---- 3. Orden estable: intercalado conocido ---- */
    GBA_BeginFrame();
    /* seq: mat/tex en orden (1,2) (0,1) (1,1) (0,2) (1,2) (0,1) */
    GT_CheckEqI64(t, agrega(dr(0, 0, 0, 1, 1, 2, 9)), 0, "s0 m1 t2");
    GT_CheckEqI64(t, agrega(dr(0, 0, 0, 1, 0, 1, 9)), 1, "s1 m0 t1");
    GT_CheckEqI64(t, agrega(dr(0, 0, 0, 1, 1, 1, 9)), 2, "s2 m1 t1");
    GT_CheckEqI64(t, agrega(dr(0, 0, 0, 1, 0, 2, 9)), 3, "s3 m0 t2");
    GT_CheckEqI64(t, agrega(dr(0, 0, 0, 1, 1, 2, 9)), 4, "s4 m1 t2");
    GT_CheckEqI64(t, agrega(dr(0, 0, 0, 1, 0, 1, 9)), 5, "s5 m0 t1");
    GT_CheckEqI64(t, GBA_Build(CAJA), GBA_OK, "Build intercalado");
    ord = GBA_Order();
    {
        const uint32_t want[6] = { 1, 5, 3, 2, 0, 4 }; /* m0t1,m0t2,m1t1,m1t2, seq */
        GT_CheckBytes(t, ord, want, sizeof want, "orden estable exacto");
    }

    /* ---- 4. Lotes exactos ---- */
    GT_CheckEqU64(t, GBA_Stats()->batches, 4, "4 lotes por (mat,tex)");
    GBABatch bt;
    GT_CheckEqI64(t, GBA_GetBatch(0, &bt), GBA_OK, "GetBatch(0)");
    GT_CheckEqU64(t, bt.material, 0, "lote0 material 0");
    GT_CheckEqU64(t, bt.texture, 1, "lote0 texture 1");
    GT_CheckEqU64(t, bt.first, 0, "lote0 first 0");
    GT_CheckEqU64(t, bt.count, 2, "lote0 count 2");
    GT_CheckEqU64(t, bt.instanced, 1, "lote0 instanced (mismo mesh 9)");
    GT_CheckEqU64(t, GBA_GetBatch(3, &bt), GBA_OK, "GetBatch(3)");
    GT_CheckEqU64(t, bt.material, 1, "lote3 material 1");
    GT_CheckEqU64(t, bt.texture, 2, "lote3 texture 2");
    GT_CheckEqU64(t, bt.first, 4, "lote3 first 4");
    GT_CheckEqU64(t, bt.count, 2, "lote3 count 2");
    GT_CheckEqU64(t, GBA_Stats()->drawCalls, 4,
                  "drawCalls = suma (instanced ? 1 : count) = 4 lotes");
    GT_CheckEqU64(t, GBA_Stats()->instancedBatches, 4, "4 lotes instanciados");
    GT_CheckEqI64(t, GBA_GetBatch(4, &bt), GBA_ERR_ARG, "GetBatch fuera de rango = ARG");
    GT_CheckEqI64(t, GBA_GetBatch(0, NULL), GBA_ERR_ARG, "GetBatch(NULL) = ARG");

    /* ---- 5. Instancing roto por mesh distinto + 10k mismo mesh ---- */
    GBA_BeginFrame();
    GT_CheckEqI64(t, agrega(dr(0, 0, 0, 1, 5, 5, 1)), 0, "i0 mesh 1");
    GT_CheckEqI64(t, agrega(dr(1, 0, 0, 1, 5, 5, 2)), 1, "i1 mesh 2");
    GT_CheckEqI64(t, GBA_Build(CAJA), GBA_OK, "Build meshes mixtos");
    GT_CheckEqI64(t, GBA_GetBatch(0, &bt), GBA_OK, "GetBatch lote mixto");
    GT_CheckEqU64(t, bt.count, 2, "lote mixto count 2");
    GT_CheckEqU64(t, bt.instanced, 0, "lote mixto NO instanciado");
    GT_CheckEqU64(t, GBA_Stats()->drawCalls, 2, "mixto: 2 draw calls");
    GT_CheckEqU64(t, GBA_Stats()->instancedBatches, 0, "mixto: 0 instanciados");

    GBA_BeginFrame();
    for (int i = 0; i < 10000; i++)
        GT_CheckEqI64(t, agrega(dr((float)(i % 9) - 4.0f, 0, 0, 0.5f, 7, 7, 42)),
                      i, "10k mismo mesh: id i");
    GT_CheckEqI64(t, GBA_Build(CAJA), GBA_OK, "Build 10k mismo mesh");
    GT_CheckEqU64(t, GBA_Stats()->batches, 1, "10k mismo mesh: 1 lote");
    GT_CheckEqU64(t, GBA_Stats()->instancedBatches, 1, "10k mismo mesh: instanciado");
    GT_CheckEqU64(t, GBA_Stats()->drawCalls, 1, "10k mismo mesh: 1 draw call");
    GT_CheckEqU64(t, GBA_Stats()->visible, 10000, "10k visibles");

    /* ---- 6. Errores de Build / estados ---- */
    GBA_BeginFrame();
    GT_CheckEqI64(t, agrega(dr(0, 0, 0, 1, 0, 0, 0)), 0, "estado: Add id 0");
    float malos[GBA_PLANES][4];
    memcpy(malos, MALOS, sizeof malos);
    GT_CheckEqI64(t, GBA_Build(malos), GBA_ERR_ARG, "plano |n|!=1 = ARG");
    GT_CheckEqI64(t, GBA_Build(NULL), GBA_ERR_ARG, "Build(NULL) = ARG");
    GT_CheckEqI64(t, GBA_Build(CAJA), GBA_OK, "Build válido tras Build(ARG) (frame abierto)");
    GT_CheckEqI64(t, agrega(dr(0, 0, 0, 1, 0, 0, 0)), GBA_ERR_STATE,
                  "Add tras Build = STATE (frame sellado)");
    dump_frame(&a);
    GT_CheckEqI64(t, GBA_Build(CAJA), GBA_OK, "Build ×2 permitido (idempotente)");
    dump_frame(&b2);
    GT_CheckEqI64(t, memcmp(a.b, b2.b, (size_t)(a.n > b2.n ? a.n : b2.n)) == 0 ? 1 : 0, 1,
                  "Build ×2 idempotente byte a byte");
    GBA_Shutdown();
    GT_CheckEqI64(t, GBA_Build(CAJA), GBA_ERR_STATE, "Build tras Shutdown = STATE");
    GT_CheckEqI64(t, GBA_BeginFrame(), GBA_ERR_STATE, "BeginFrame tras Shutdown = STATE");
    GT_CheckEqI64(t, GBA_Init(), GBA_OK, "re-Init ok");

    /* ---- 7. BeginFrame reinicia TODO (presupuesto por frame, T7) ---- */
    GT_CheckEqI64(t, agrega(dr(0, 0, 0, 1, 3, 3, 3)), 0, "frame 2: Add id 0");
    GT_CheckEqI64(t, GBA_Build(CAJA), GBA_OK, "frame 2: Build");
    GT_CheckEqI64(t, GBA_BeginFrame(), GBA_OK, "BeginFrame");
    GT_CheckEqI64(t, GBA_Count(), 0, "BeginFrame: tabla vacía");
    GT_CheckEqU64(t, GBA_Stats()->added, 0, "BeginFrame: stats.added 0");
    GT_CheckEqU64(t, GBA_Stats()->drawCalls, 0, "BeginFrame: stats.drawCalls 0");
    GT_CheckEqU64(t, GBA_BatchCount(), 0, "BeginFrame: lotes 0");
    GT_Check(t, GBA_Order() == NULL, "BeginFrame: Order NULL sin frame construido");
    /* El frame abierto tras BeginFrame: Build sin drawables = 0 lotes */
    GT_CheckEqI64(t, GBA_Build(CAJA), GBA_OK, "Build vacío ok");
    GT_CheckEqU64(t, GBA_BatchCount(), 0, "Build vacío: 0 lotes");
    GT_CheckEqU64(t, GBA_Stats()->visible, 0, "Build vacío: 0 visibles");

    /* ---- 8. Gemelas A/B byte a byte ---- */
    for (int gemela = 0; gemela < 2; gemela++) {
        GBA_BeginFrame();
        for (int i = 0; i < 64; i++) {
            float x = (float)((i * 37) % 21) - 10.0f;
            uint32_t mat = (uint32_t)(i % 4), tex = (uint32_t)((i / 4) % 3);
            uint32_t mesh = (uint32_t)(i % 5);
            GT_CheckEqI64(t, agrega(dr(x, 0.5f, (float)(i % 7) - 3.0f, 1.0f,
                                         mat, tex, mesh)),
                          i, "gemela: Add i");
        }
        GT_CheckEqI64(t, GBA_Build(CAJA), GBA_OK, "gemela: Build");
        dump_frame(gemela == 0 ? &a : &b2);
    }
    GT_CheckEqI64(t, memcmp(a.b, b2.b, (size_t)a.n) == 0 ? 1 : 0, 1,
                  "gemelas A/B byte a byte");

    /* ---- 9. Golden binaria del frame de gemela ---- */
    GT_Golden(t, "../../test/gbatch/golden/frame_v1.bin", a.b, (size_t)a.n);

    /* ---- 10. Presupuesto §5: 10k drawables, Build <= 1.00 ms ---- */
    {
        GBA_BeginFrame();
        uint32_t rng = 0x9E3779B9u;
        for (int i = 0; i < 10000; i++) {
            rng = rng * 1664525u + 1013904223u;
            float x = (float)(rng % 2001) / 100.0f - 10.0f;
            rng = rng * 1664525u + 1013904223u;
            float y = (float)(rng % 2001) / 100.0f - 10.0f;
            rng = rng * 1664525u + 1013904223u;
            float z = (float)(rng % 2001) / 100.0f - 10.0f;
            GT_CheckEqI64(t, agrega(dr(x, y, z, 0.75f, rng % 8, (rng >> 8) % 8,
                                         rng % 512)),
                          i, "presupuesto: Add i");
        }
        GT_CheckEqI64(t, GBA_Build(CAJA), GBA_OK, "presupuesto: Build de calentamiento");
        double mejor = 1e9;
        for (int m = 0; m < 1000; m++) {
            double t0 = GT_NowMs();
            GBA_Build(CAJA);
            double dt = GT_NowMs() - t0;
            if (dt < mejor) mejor = dt;
        }
#ifdef __SANITIZE_ADDRESS__
        GT_Budget(t, "Build 10k drawables (relajado ASan)", mejor, 4.00);
        printf("nota ASan: limite relajado x4 bajo sanitizers (metodo de la casa, "
               "precedente goctree/texturas); medicion de ESTA corrida (ASan) = "
               "%.6f ms; el limite duro 1.00 ms §5 se mide nativo a -O2\n", mejor);
#else
        GT_Budget(t, "Build 10k drawables", mejor, 1.00);
        printf("presupuesto: Build 10k drawables (min de 1000) = %.6f ms (<= 1.00)\n",
               mejor);
#endif
        double t0 = GT_NowMs();
        for (int m = 0; m < 10000; m++) GBA_BeginFrame();
        double per = (GT_NowMs() - t0) / 10000.0;
        GBA_BeginFrame();
        GT_Budget(t, "BeginFrame (reset por frame)", per, 0.05);
        printf("presupuesto: BeginFrame = %.6f ms (<= 0.05)\n", per);
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
