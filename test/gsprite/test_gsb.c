/* test_gsb.c — oráculo de gsprite (R1, F0: bajo gtest): lotes ordenados
 * por estado. Determinista, sin reloj, sin malloc en el camino del test. */
#include "../../modules/gsprite/src/gsb.h"
#include "../../modules/gtest/src/gtest.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GTTester* g_t;
#define CHECK(cond) GT_Check(g_t, !!(cond), #cond)

static GSB_Batcher b;

static void add(int layer, int tex, float x)
{
    GSB_Sprite s;
    memset(&s, 0, sizeof s);
    s.x = x; s.w = 10; s.h = 10;
    s.layer = (uint8_t)layer; s.tex = (uint8_t)tex;
    CHECK(GSB_Add(&b, &s) >= 0);
}

/* -------- F0: fuzz gtest 20k (modelo exacto) + presupuesto + golden ----
 * Cada iteración = UN FRAME: N sprites (capa/tex/x/y del LCG), End, y
 * verificación BIT A BIT contra el modelo (counting sort estable por
 * (capa, tex): batches exactos y orden de sprites). Digest FNV de los
 * lotes de todos los frames con golden. */
static GSB_Batcher g_b;

static int f_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)caso;
    uint64_t* digest = (uint64_t*)ud;

    enum { MAXF = 128 };
    GSB_Sprite modelo[MAXF];
    int n = (int)(a % MAXF) + 1;
    uint32_t s = a ^ (b * 2654435761u);

    GSB_Begin(&g_b);
    for (int i = 0; i < n; i++) {
        s = s * 1103515245u + 12345u;
        GSB_Sprite sp;
        memset(&sp, 0, sizeof sp);
        sp.x = (float)(i); sp.y = (float)((s >> 16) & 255u);
        sp.w = 16; sp.h = 16;
        sp.layer = (uint8_t)((s >> 8) % GSB_MAX_LAYERS);
        sp.tex = (uint8_t)((s >> 20) % GSB_MAX_TEXTURES);
        sp.flip = (uint8_t)((s >> 24) & 3u);
        if (GSB_Add(&g_b, &sp) < 0) return 1;
        modelo[i] = sp;
    }
    GSB_End(&g_b);
    if (GSB_BatchCount(&g_b) <= 0) return 2;

    /* modelo: counting sort estable por clave (layer, tex) */
    GSB_Sprite ord[MAXF];
    int idx = 0;
    for (int L = 0; L < GSB_MAX_LAYERS; L++) {
        for (int T = 0; T < GSB_MAX_TEXTURES; T++) {
            for (int i = 0; i < n; i++) {
                if (modelo[i].layer == L && modelo[i].tex == T)
                    ord[idx++] = modelo[i];
            }
        }
    }
    if (idx != n) return 3;

    /* verificación del orden de sprites bit a bit */
    for (int i = 0; i < n; i++) {
        const GSB_Sprite* p = GSB_SpriteAt(&g_b, i);
        if (!p || p->layer != ord[i].layer || p->tex != ord[i].tex ||
            p->x != ord[i].x || p->y != ord[i].y ||
            p->flip != ord[i].flip) return 4;
    }

    /* verificación de lotes = runs contiguos exactos */
    int nb = GSB_BatchCount(&g_b);
    int i = 0;
    uint64_t dig = 0xcbf29ce484222325ull;
    for (int bt = 0; bt < nb; bt++) {
        const GSB_Batch* B = GSB_BatchAt(&g_b, bt);
        if (!B || B->count == 0) return 5;
        if (i + B->count > n) return 5;
        for (int j = 0; j < B->count; j++) {
            const GSB_Sprite* p = GSB_SpriteAt(&g_b, i + j);
            if (p->layer != B->layer || p->tex != B->tex) return 5;
        }
        if (bt > 0) {
            const GSB_Batch* P = GSB_BatchAt(&g_b, bt - 1);
            if (P->layer > B->layer ||
                (P->layer == B->layer && P->tex >= B->tex)) return 6;
        }
        dig ^= ((uint64_t)B->layer << 24) | ((uint64_t)B->tex << 16)
             | (uint64_t)B->count;
        dig *= 0x100000001b3ull;
        i += B->count;
    }
    if (i != n) return 5;
    *digest ^= dig;
    *digest *= 0x100000001b3ull;
    return 0;
}

static void test_fuzz_gtest(void)
{
    /* presupuesto duro: Begin + Add×5000 + End (contrato MOTOR.md) */
    static GSB_Batcher bb;
    GSB_Init(&bb);
    double t0 = GT_NowMs();
    GSB_Begin(&bb);
    for (int i = 0; i < 5000; i++) {
        GSB_Sprite sp;
        memset(&sp, 0, sizeof sp);
        sp.x = (float)i; sp.w = 16; sp.h = 16;
        sp.layer = (uint8_t)(i % GSB_MAX_LAYERS);
        sp.tex = (uint8_t)((i * 7) % GSB_MAX_TEXTURES);
        GSB_Add(&bb, &sp);
    }
    GSB_End(&bb);
    double msFrame = GT_NowMs() - t0;
    /* Bajo ASan/UBSan (-O1 instrumentado) el presupuesto se certifica a
     * -O2 (método de la casa, cf. telemetry): el target asan exporta
     * GT_ASAN=1 y aquí solo se REPORTA la medición. */
    if (getenv("GT_ASAN")) {
        printf("coste (ASan, SOLO reporte): Begin+Add×5000+End = %.4f ms "
               "(certificado a -O2 <= 0.1)\n", msFrame);
    } else {
        printf("coste: Begin+Add×5000+End = %.4f ms (<= 0.1)\n", msFrame);
        GT_Budget(g_t, "Begin+Add×5000+End", msFrame, 0.1);
    }

    static uint64_t digest;
    digest = 0xcbf29ce484222325ull;
    GSB_Init(&g_b);
    GT_Fuzz(g_t, "gsprite", 0x6B07u, 20000u, f_op, &digest);
    GT_Golden(g_t, "../../test/gsprite/golden/fuzz_lotes_v1.bin", &digest,
              sizeof digest);
}

int main(void)
{
    g_t = GT_New("gsprite oráculo");

    /* ---- vacío: 0 lotes ---- */
    GSB_Init(&b);
    GSB_Begin(&b);
    GSB_End(&b);
    CHECK(GSB_BatchCount(&b) == 0);
    CHECK(GSB_BatchAt(&b, 0) == NULL);
    CHECK(GSB_SpriteAt(&b, 0) == NULL);

    /* ---- inserción desordenada: lotes exactos por (capa, tex) ---- */
    GSB_Begin(&b);
    add(1, 2, 0); add(0, 3, 1); add(1, 2, 2); add(0, 1, 3);
    add(1, 0, 4); add(0, 3, 5); add(1, 2, 6);
    GSB_End(&b);
    /* orden: (0,1)x1, (0,3)x2, (1,0)x1, (1,2)x3 = 4 lotes */
    CHECK(GSB_BatchCount(&b) == 4);
    CHECK(GSB_BatchAt(&b, 0)->layer == 0 && GSB_BatchAt(&b, 0)->tex == 1);
    CHECK(GSB_BatchAt(&b, 0)->first == 0 && GSB_BatchAt(&b, 0)->count == 1);
    CHECK(GSB_BatchAt(&b, 1)->layer == 0 && GSB_BatchAt(&b, 1)->tex == 3);
    CHECK(GSB_BatchAt(&b, 1)->first == 1 && GSB_BatchAt(&b, 1)->count == 2);
    CHECK(GSB_BatchAt(&b, 2)->layer == 1 && GSB_BatchAt(&b, 2)->tex == 0);
    CHECK(GSB_BatchAt(&b, 2)->first == 3 && GSB_BatchAt(&b, 2)->count == 1);
    CHECK(GSB_BatchAt(&b, 3)->layer == 1 && GSB_BatchAt(&b, 3)->tex == 2);
    CHECK(GSB_BatchAt(&b, 3)->first == 4 && GSB_BatchAt(&b, 3)->count == 3);
    CHECK(GSB_BatchAt(&b, 4) == NULL);
    CHECK(GSB_BatchCount(&b) == 4);

    /* ---- orden estable: empates conservan orden de inserción ---- */
    /* los (1,2) se insertaron x=0,2,6 en ese orden */
    CHECK(GSB_SpriteAt(&b, 4)->x == 0.0f);
    CHECK(GSB_SpriteAt(&b, 5)->x == 2.0f);
    CHECK(GSB_SpriteAt(&b, 6)->x == 6.0f);
    /* los (0,3): x=1 y 5 */
    CHECK(GSB_SpriteAt(&b, 1)->x == 1.0f);
    CHECK(GSB_SpriteAt(&b, 2)->x == 5.0f);
    CHECK(GSB_SpriteAt(&b, 7) == NULL);

    /* ---- capas y texturas fuera de rango se recortan ---- */
    GSB_Begin(&b);
    GSB_Sprite s;
    memset(&s, 0, sizeof s);
    s.layer = 200; s.tex = 250;
    CHECK(GSB_Add(&b, &s) == 0);
    GSB_End(&b);
    CHECK(GSB_BatchCount(&b) == 1);
    CHECK(GSB_BatchAt(&b, 0)->layer == GSB_MAX_LAYERS - 1);
    CHECK(GSB_BatchAt(&b, 0)->tex == GSB_MAX_TEXTURES - 1);

    /* ---- End idempotente por frame ---- */
    CHECK(GSB_BatchCount(&b) == 1);
    GSB_End(&b);
    CHECK(GSB_BatchCount(&b) == 1);

    /* ---- lleno: Add rechaza ---- */
    GSB_Init(&b);
    GSB_Begin(&b);
    for (int i = 0; i < GSB_MAX_SPRITES; i++) add(0, 0, (float)i);
    s.layer = 0; s.tex = 1;
    CHECK(GSB_Add(&b, &s) == -1);
    CHECK(GSB_Add(NULL, &s) == -1);
    CHECK(GSB_Add(&b, NULL) == -1);
    GSB_End(&b);
    CHECK(GSB_BatchCount(&b) == 1);          /* todo (0,0) = un lote */
    CHECK(GSB_BatchAt(&b, 0)->count == GSB_MAX_SPRITES);

    /* ---- determinismo ×2: 5000 sprites, orden byte a byte ---- */
    {
        static GSB_Batcher b1, b2;
        GSB_Init(&b1);
        GSB_Init(&b2);
        unsigned seed = 12345;
        for (int rep = 0; rep < 2; rep++) {
            GSB_Batcher *B = rep ? &b2 : &b1;
            GSB_Begin(B);
            seed = 12345;
            for (int i = 0; i < 5000; i++) {
                seed = seed * 1103515245u + 12345u;
                GSB_Sprite sp;
                memset(&sp, 0, sizeof sp);
                sp.x = (float)(i); sp.y = (float)(seed >> 16 & 255);
                sp.w = 16; sp.h = 16;
                sp.layer = (uint8_t)((seed >> 8) % GSB_MAX_LAYERS);
                sp.tex = (uint8_t)((seed >> 20) % GSB_MAX_TEXTURES);
                CHECK(GSB_Add(B, &sp) >= 0);
            }
            GSB_End(B);
        }
        CHECK(b1.nb == b2.nb);
        CHECK(memcmp(b1.batches, b2.batches,
                     sizeof(GSB_Batch) * (size_t)b1.nb) == 0);
        CHECK(memcmp(b1.spr, b2.spr, sizeof(GSB_Sprite) * 5000) == 0);
        CHECK(b1.nb > 1);   /* la mezcla produce varios lotes */
    }

    test_fuzz_gtest();

    GT_Summary(g_t);
    return GT_ExitCode(g_t);
}
