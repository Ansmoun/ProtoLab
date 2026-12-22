/* fuzz_gbatch.c — fuzz determinista (gtest) de gbatch: 12k frames LCG
 * (drawables con posición/radio/material/textura/mesh variados, culling
 * contra caja fija de 6 planos unitarios) con MODELO ESPEJO
 * independiente e invariantes POR ITERACIÓN: el orden del motor es el
 * modelo estable por clave (material,texture,seq) — insertion sort de
 * claves únicas —, los lotes son carreras consecutivas de
 * (material,texture) en ese orden con instancing por mesh común, y las
 * stats cuadran exacto. Golden byte a byte del último frame. Sale 0
 * solo si TODO pasó. */
#include "../../modules/gbatch/src/gbatch.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

#define ITERS 12000u

static const float CAJA[GBA_PLANES][4] = {
    { 1, 0, 0, 10 }, { -1, 0, 0, 10 },
    { 0, 1, 0, 10 }, { 0, -1, 0, 10 },
    { 0, 0, 1, 10 }, { 0, 0, -1, 10 }
};

typedef struct {
    GBADrawable d[GBA_MAX_DRAWABLES];
    int n;
    int vis[GBA_MAX_DRAWABLES];   /* ids visibles en orden de inserción */
    int nVis;
    uint8_t snap[64 * 4 + 64 * 17 + 8]; /* último frame serializado */
    int snapLen;
} Ctx;

static void dump_u32(uint8_t *b, int *n, uint32_t v)
{
    b[(*n)++] = (uint8_t)(v & 0xFF);
    b[(*n)++] = (uint8_t)((v >> 8) & 0xFF);
    b[(*n)++] = (uint8_t)((v >> 16) & 0xFF);
    b[(*n)++] = (uint8_t)((v >> 24) & 0xFF);
}

/* modelo del culling: fórmula del CONTRATO, escrita aparte del núcleo */
static int visibleModelo(const GBADrawable *d)
{
    for (int p = 0; p < GBA_PLANES; p++) {
        float dist = CAJA[p][0] * d->x + CAJA[p][1] * d->y +
                     CAJA[p][2] * d->z + CAJA[p][3];
        if (dist < -d->radius) return 0;
    }
    return 1;
}

/* clave de orden del contrato: material | textura | seq (48 bits) */
static uint64_t clave(const Ctx *c, int id, uint32_t seq)
{
    return ((uint64_t)c->d[id].material << 32) |
           ((uint64_t)c->d[id].texture << 16) | (uint64_t)seq;
}

static int fuzz_frame(uint32_t caso, uint32_t a, uint32_t b, void *ud)
{
    Ctx *c = (Ctx *)ud;
    (void)caso;
    uint32_t rng = a ^ (b * 2654435761u) ^ 0x853C49E7u;
#define RND() (rng = rng * 1664525u + 1013904223u)

    GBA_BeginFrame();
    int n = (int)(RND() % 64u) + 1;
    if (n > GBA_MAX_DRAWABLES) n = GBA_MAX_DRAWABLES;
    c->n = n;
    for (int i = 0; i < n; i++) {
        /* posiciones que cruzan la caja: unas dentro, otras fuera */
        float x = (float)(RND() % 2501) / 100.0f - 12.5f;
        float y = (float)(RND() % 2501) / 100.0f - 12.5f;
        float z = (float)(RND() % 2501) / 100.0f - 12.5f;
        float r = (float)(RND() % 26) / 10.0f; /* 0..2.5 */
        c->d[i].x = x; c->d[i].y = y; c->d[i].z = z; c->d[i].radius = r;
        c->d[i].material = RND() % 5u;
        c->d[i].texture = RND() % 4u;
        c->d[i].mesh = RND() % 4u;
        c->d[i].flags = 0;
        if (GBA_Add(&c->d[i]) != i) {
            printf("fuzz caso %u: Add(%d) rechazado\n", caso, i);
            return 1;
        }
    }
    if (GBA_Build(CAJA) != GBA_OK) {
        printf("fuzz caso %u: Build != OK\n", caso);
        return 2;
    }

    /* modelo: visibles en orden de inserción, luego orden estable por
     * clave (insertion sort: claves ÚNICAS porque seq es única) */
    c->nVis = 0;
    for (int i = 0; i < n; i++)
        if (visibleModelo(&c->d[i])) c->vis[c->nVis++] = i;
    for (int i = 1; i < c->nVis; i++) {
        int id = c->vis[i];
        uint64_t k = clave(c, id, (uint32_t)i);
        int j = i - 1;
        while (j >= 0 && clave(c, c->vis[j], (uint32_t)j) > k) {
            c->vis[j + 1] = c->vis[j];
            j--;
        }
        c->vis[j + 1] = id;
    }

    const uint32_t *ord = GBA_Order();
    for (int i = 0; i < c->nVis; i++) {
        if (ord[i] != (uint32_t)c->vis[i]) {
            printf("fuzz caso %u: orden[%d] motor=%u modelo=%u\n", caso, i,
                   ord[i], (uint32_t)c->vis[i]);
            return 3;
        }
    }

    /* modelo de lotes: carreras de (material,texture) en ese orden */
    int nb = 0, i = 0;
    uint32_t drawCalls = 0, instBatches = 0;
    while (i < c->nVis) {
        int j = i + 1;
        uint32_t mesh0 = c->d[c->vis[i]].mesh;
        int instanced = 1;
        while (j < c->nVis &&
               c->d[c->vis[j]].material == c->d[c->vis[i]].material &&
               c->d[c->vis[j]].texture == c->d[c->vis[i]].texture) {
            if (c->d[c->vis[j]].mesh != mesh0) instanced = 0;
            j++;
        }
        GBABatch bt;
        if (GBA_GetBatch(nb, &bt) != GBA_OK) {
            printf("fuzz caso %u: faltó lote %d\n", caso, nb);
            return 4;
        }
        if (bt.material != c->d[c->vis[i]].material ||
            bt.texture != c->d[c->vis[i]].texture || bt.first != (uint32_t)i ||
            bt.count != (uint32_t)(j - i) || bt.instanced != (uint8_t)instanced ||
            (instanced && bt.mesh != mesh0) || (!instanced && bt.mesh != 0)) {
            printf("fuzz caso %u: lote %d no cuadra con el modelo\n", caso, nb);
            return 5;
        }
        drawCalls += instanced ? 1u : (uint32_t)(j - i);
        instBatches += (uint32_t)instanced;
        nb++;
        i = j;
    }
    if (GBA_BatchCount() != nb) {
        printf("fuzz caso %u: batches motor=%d modelo=%d\n", caso,
               GBA_BatchCount(), nb);
        return 6;
    }
    const GBAStats *st = GBA_Stats();
    if (st->added != (uint32_t)n || st->visible != (uint32_t)c->nVis ||
        st->culled != (uint32_t)(n - c->nVis) || st->batches != (uint32_t)nb ||
        st->instancedBatches != instBatches || st->drawCalls != drawCalls) {
        printf("fuzz caso %u: stats no cuadran con el modelo\n", caso);
        return 7;
    }

    /* snapshot del último frame para la golden (campo a campo, sin padding) */
    c->snapLen = 0;
    dump_u32(c->snap, &c->snapLen, (uint32_t)c->nVis);
    dump_u32(c->snap, &c->snapLen, (uint32_t)nb);
    for (int k = 0; k < c->nVis; k++)
        dump_u32(c->snap, &c->snapLen, ord[k]);
    for (int k = 0; k < nb; k++) {
        GBABatch bt;
        GBA_GetBatch(k, &bt);
        dump_u32(c->snap, &c->snapLen, bt.material);
        dump_u32(c->snap, &c->snapLen, bt.texture);
        dump_u32(c->snap, &c->snapLen, bt.first);
        dump_u32(c->snap, &c->snapLen, bt.count);
        dump_u32(c->snap, &c->snapLen, bt.mesh);
        c->snap[c->snapLen++] = bt.instanced;
    }
#undef RND
    return 0;
}

int main(void)
{
    GTTester *t = GT_New("gbatch-fuzz");
    static Ctx ctx;
    memset(&ctx, 0, sizeof ctx);

    GT_CheckEqI64(t, GBA_Init(), GBA_OK, "Init para fuzz");
    GT_Fuzz(t, "gbatch frames", 0x6742BA1u, ITERS, fuzz_frame, &ctx);
    GT_CheckEqU64(t, (uint64_t)ctx.snapLen > 8 ? 1 : 0, 1,
                  "snapshot del último frame capturado");
    GT_Golden(t, "../../test/gbatch/golden/fuzz_frame_v1.bin", ctx.snap,
              (size_t)ctx.snapLen);
    GBA_Shutdown();

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
