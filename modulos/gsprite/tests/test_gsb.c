/* test_gsb.c — oráculo de gsprite (R1): lotes ordenados por estado.
 * Determinista, sin reloj, sin malloc en el camino del test. */
#include "../src/gsb.h"
#include <stdio.h>
#include <string.h>

static int checks, fails;
#define CHECK(cond) do { checks++; if (!(cond)) { fails++; \
    printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

static GSB_Batcher b;

static void add(int layer, int tex, float x)
{
    GSB_Sprite s;
    memset(&s, 0, sizeof s);
    s.x = x; s.w = 10; s.h = 10;
    s.layer = (uint8_t)layer; s.tex = (uint8_t)tex;
    CHECK(GSB_Add(&b, &s) >= 0);
}

int main(void)
{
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

    printf("%d/%d checks en verde\n", checks - fails, checks);
    return fails ? 1 : 0;
}
