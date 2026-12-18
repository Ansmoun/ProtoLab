/* gbatch_core.c — núcleo de gbatch (F1 #5). Sin malloc, single-hilo,
 * determinista. Contratos: docs/DISENO.md. */
#include "gbatch.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    GBADrawable draw[GBA_MAX_DRAWABLES];
    uint32_t    orderA[GBA_MAX_DRAWABLES]; /* radix: lista de entrada */
    uint32_t    orderB[GBA_MAX_DRAWABLES]; /* radix: lista de salida  */
    uint32_t    bins[65536];
    GBABatch    batches[GBA_MAX_BATCHES];
    GBAStats    stats;
    int         nDraw;        /* drawables en la tabla este frame */
    int         nOrder;       /* visibles tras culling */
    int         batchCount;
    int         frameOpen;    /* BeginFrame hecho y Build no */
    int         built;        /* hay orden+lotes válidos */
    int         inited;
    char        err[96];
} GBAState;

static GBAState gba;

static void gba_err(const char *msg) { snprintf(gba.err, sizeof gba.err, "%s", msg); }

int GBA_Init(void)
{
    memset(&gba, 0, sizeof gba);
    gba.frameOpen = 1;
    gba.inited    = 1;
    gba_err("ok");
    return GBA_OK;
}

void GBA_Shutdown(void)
{
    gba.inited    = 0;
    gba.frameOpen = 0;
    gba.built     = 0;
    gba.nDraw     = 0;
    gba.batchCount = 0;
    gba_err("apagado");
}

int GBA_BeginFrame(void)
{
    if (!gba.inited) { gba_err("BeginFrame sin Init"); return GBA_ERR_STATE; }
    gba.nDraw      = 0;
    gba.nOrder     = 0;
    gba.batchCount = 0;
    gba.built      = 0;
    gba.frameOpen  = 1;
    memset(&gba.stats, 0, sizeof gba.stats);
    gba_err("ok");
    return GBA_OK;
}

int GBA_Count(void) { return gba.nDraw; }

int GBA_Add(const GBADrawable *d)
{
    if (!gba.inited || !gba.frameOpen) {
        gba_err("Add fuera de frame (¿falta BeginFrame?)");
        return GBA_ERR_STATE;
    }
    if (!d) { gba_err("Add(NULL)"); return GBA_ERR_ARG; }
    if (!(d->radius >= 0.0f) || !isfinite(d->radius)) {
        gba_err("Add: radius NaN/inf/negativo");
        return GBA_ERR_ARG;
    }
    if (d->material > 0xFFFFu || d->texture > 0xFFFFu) {
        gba_err("Add: material/textura no caben en 16 bits");
        return GBA_ERR_ARG;
    }
    if (d->flags != 0u) { gba_err("Add: flags reservado debe ser 0"); return GBA_ERR_ARG; }
    if (gba.nDraw >= GBA_MAX_DRAWABLES) {
        gba_err("Add: tabla de drawables llena");
        return GBA_ERR_FULL;
    }
    gba.draw[gba.nDraw] = *d;
    return gba.nDraw++;
}

/* Counting sort estable de in[] (n ids) al dígito sel(*), salida out[]. */
static void gba_cs(const uint32_t *in, uint32_t *out, int n, int porMaterial)
{
    memset(gba.bins, 0, sizeof gba.bins);
    for (int i = 0; i < n; i++) {
        const GBADrawable *d = &gba.draw[in[i]];
        gba.bins[porMaterial ? d->material : d->texture]++;
    }
    uint32_t acc = 0;
    for (int v = 0; v < 65536; v++) {
        uint32_t c = gba.bins[v];
        gba.bins[v] = acc;
        acc += c;
    }
    for (int i = 0; i < n; i++) {
        const GBADrawable *d = &gba.draw[in[i]];
        out[gba.bins[porMaterial ? d->material : d->texture]++] = in[i];
    }
}

int GBA_Build(const float planes[GBA_PLANES][4])
{
    if (!gba.inited) { gba_err("Build sin Init"); return GBA_ERR_STATE; }
    if (!gba.frameOpen && !gba.built) {
        gba_err("Build sin BeginFrame del frame");
        return GBA_ERR_STATE;
    }
    if (!planes) { gba_err("Build(NULL)"); return GBA_ERR_ARG; }
    for (int p = 0; p < GBA_PLANES; p++) {
        float a = planes[p][0], b = planes[p][1], c = planes[p][2];
        float len = sqrtf(a * a + b * b + c * c);
        if (!(fabsf(len - 1.0f) <= 1e-3f)) {
            gba_err("Build: plano con |n| != 1 (contrato camera)");
            return GBA_ERR_ARG;
        }
    }

    /* Culling: primer plano que excluye decide (DISENO §4). */
    int n = 0;
    for (int i = 0; i < gba.nDraw; i++) {
        const GBADrawable *d = &gba.draw[i];
        int visible = 1;
        for (int p = 0; p < GBA_PLANES && visible; p++) {
            float dist = planes[p][0] * d->x + planes[p][1] * d->y +
                         planes[p][2] * d->z + planes[p][3];
            if (dist < -d->radius) visible = 0;
        }
        if (visible) gba.orderA[n++] = (uint32_t)i;
    }
    gba.nOrder = n;

    /* LSD radix estable: textura (poco significativa) y material.
     * La tercera pasada sería sobre seq, que ya está ordenada. */
    gba_cs(gba.orderA, gba.orderB, n, 0);
    gba_cs(gba.orderB, gba.orderA, n, 1);

    /* Lotes por cambio de (material, texture). */
    int nb = 0;
    for (int i = 0; i < n; i++) {
        const GBADrawable *d = &gba.draw[gba.orderA[i]];
        if (i == 0 || d->material != gba.draw[gba.orderA[i - 1]].material ||
            d->texture != gba.draw[gba.orderA[i - 1]].texture) {
            if (nb >= GBA_MAX_BATCHES) {
                gba.batchCount = 0;
                gba.built      = 0;
                memset(&gba.stats, 0, sizeof gba.stats);
                gba_err("Build: drawable sin lote posible (tabla llena)");
                return GBA_ERR_FULL;
            }
            gba.batches[nb].material = d->material;
            gba.batches[nb].texture  = d->texture;
            gba.batches[nb].first    = (uint32_t)i;
            gba.batches[nb].count    = 1;
            gba.batches[nb].mesh     = d->mesh;
            gba.batches[nb].instanced = 1;
            nb++;
        } else {
            GBABatch *b = &gba.batches[nb - 1];
            b->count++;
            if (b->mesh != d->mesh) { b->instanced = 0; b->mesh = 0; }
        }
    }

    uint32_t calls = 0, inst = 0;
    for (int b = 0; b < nb; b++) {
        if (gba.batches[b].instanced) inst++;
        calls += gba.batches[b].instanced ? 1u : gba.batches[b].count;
    }

    gba.batchCount   = nb;
    gba.stats.added  = (uint32_t)gba.nDraw;
    gba.stats.visible = (uint32_t)n;
    gba.stats.culled = (uint32_t)(gba.nDraw - n);
    gba.stats.batches = (uint32_t)nb;
    gba.stats.instancedBatches = inst;
    gba.stats.drawCalls = calls;
    gba.frameOpen = 0;
    gba.built     = 1;
    gba_err("ok");
    return GBA_OK;
}

int GBA_BatchCount(void) { return gba.built ? gba.batchCount : 0; }

int GBA_GetBatch(int i, GBABatch *out)
{
    if (!out || i < 0 || i >= gba.batchCount || !gba.built) {
        gba_err("GetBatch: índice/puntero malo o frame sin Build");
        return GBA_ERR_ARG;
    }
    *out = gba.batches[i];
    return GBA_OK;
}

const uint32_t *GBA_Order(void) { return gba.built ? gba.orderA : NULL; }

const GBAStats *GBA_Stats(void) { return gba.inited ? &gba.stats : NULL; }

const char *GBA_GetError(void) { return gba.err; }
