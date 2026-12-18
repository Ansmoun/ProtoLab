/* gbatch_core.c — núcleo de gbatch (F1 #5). Sin malloc, single-hilo,
 * determinista. Contratos: docs/DISENO.md. */
#include "gbatch.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    GBADrawable draw[GBA_MAX_DRAWABLES];
    uint32_t    orderA[GBA_MAX_DRAWABLES];
    uint32_t    orderB[GBA_MAX_DRAWABLES];
    uint32_t    bins[65536];
    GBABatch    batches[GBA_MAX_BATCHES];
    GBAStats    stats;
    float       occMax[GBA_OCC_MAX_GRID * GBA_OCC_MAX_GRID];
    uint32_t    occFrame[GBA_MAX_DRAWABLES];
    uint8_t     occStreak[GBA_MAX_DRAWABLES];
    uint8_t     occResult[GBA_MAX_DRAWABLES];
    uint32_t    occLastFrame;
    uint32_t    occGridW, occGridH;
    int         nDraw;
    int         nOrder;
    int         batchCount;
    int         frameOpen;
    int         built;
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
    memset(&gba, 0, sizeof gba);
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

static int gba_occ_prepare(const GBAOcclusion *occ)
{
    if (!occ || !occ->depth || occ->width == 0 || occ->height == 0 ||
        occ->width > 1024 || occ->height > 1024 || occ->frame == 0) {
        gba_err("BuildOccluded: occ/depth/dimensiones/frame inválidos");
        return GBA_ERR_ARG;
    }
    for (int i = 0; i < 16; i++) {
        if (!isfinite(occ->viewProj[i])) {
            gba_err("BuildOccluded: matriz no finita");
            return GBA_ERR_ARG;
        }
    }
    uint32_t gw = occ->width < GBA_OCC_MAX_GRID ? occ->width : GBA_OCC_MAX_GRID;
    uint32_t gh = occ->height < GBA_OCC_MAX_GRID ? occ->height : GBA_OCC_MAX_GRID;
    for (uint32_t cy = 0; cy < gh; cy++) {
        uint32_t y0 = (uint32_t)(((uint64_t)cy * occ->height) / gh);
        uint32_t y1 = (uint32_t)(((uint64_t)(cy + 1) * occ->height) / gh);
        for (uint32_t cx = 0; cx < gw; cx++) {
            uint32_t x0 = (uint32_t)(((uint64_t)cx * occ->width) / gw);
            uint32_t x1 = (uint32_t)(((uint64_t)(cx + 1) * occ->width) / gw);
            float cellMax = 0.0f;
            for (uint32_t y = y0; y < y1; y++) {
                const float *row = occ->depth + (size_t)y * occ->width;
                for (uint32_t x = x0; x < x1; x++) {
                    float v = row[x];
                    if (!(v >= 0.0f && v <= 1.0f)) {
                        gba_err("BuildOccluded: depth fuera de [0,1]");
                        return GBA_ERR_ARG;
                    }
                    if (v > cellMax) cellMax = v;
                }
            }
            gba.occMax[(size_t)cy * gw + cx] = cellMax;
        }
    }
    gba.occGridW = gw;
    gba.occGridH = gh;
    return GBA_OK;
}

static void gba_interval(float c, float r, float cw, float rw,
                         float *lo, float *hi)
{
    float w0 = cw - rw, w1 = cw + rw;
    float a = (c - r) / w0, b = (c - r) / w1;
    float d = (c + r) / w0, e = (c + r) / w1;
    *lo = fminf(fminf(a, b), fminf(d, e));
    *hi = fmaxf(fmaxf(a, b), fmaxf(d, e));
}

static int gba_occ_test(const GBADrawable *d, const GBAOcclusion *occ)
{
    const float *m = occ->viewProj;
    float center[4] = {
        m[0] * d->x + m[1] * d->y + m[2] * d->z + m[3],
        m[4] * d->x + m[5] * d->y + m[6] * d->z + m[7],
        m[8] * d->x + m[9] * d->y + m[10] * d->z + m[11],
        m[12] * d->x + m[13] * d->y + m[14] * d->z + m[15]
    };
    float dx[4] = { m[0] * d->radius, m[4] * d->radius,
                    m[8] * d->radius, m[12] * d->radius };
    float dy[4] = { m[1] * d->radius, m[5] * d->radius,
                    m[9] * d->radius, m[13] * d->radius };
    float dz[4] = { m[2] * d->radius, m[6] * d->radius,
                    m[10] * d->radius, m[14] * d->radius };
    float r[4];
    for (int j = 0; j < 4; j++) {
        r[j] = fabsf(dx[j]) + fabsf(dy[j]) + fabsf(dz[j]);
        if (!isfinite(center[j]) || !isfinite(r[j])) return 0;
    }
    if (center[3] - r[3] <= 0.0f) return 0;
    float xlo, xhi, ylo, yhi, zlo, zhi;
    gba_interval(center[0], r[0], center[3], r[3], &xlo, &xhi);
    gba_interval(center[1], r[1], center[3], r[3], &ylo, &yhi);
    gba_interval(center[2], r[2], center[3], r[3], &zlo, &zhi);
    if (!isfinite(xlo) || !isfinite(xhi) || !isfinite(ylo) || !isfinite(yhi) ||
        !isfinite(zlo) || !isfinite(zhi) || zlo < -1.0f || zhi > 1.0f) return 0;
    float minSX = (0.5f * xlo + 0.5f) * (float)(occ->width - 1);
    float maxSX = (0.5f * xhi + 0.5f) * (float)(occ->width - 1);
    float minSY = (0.5f - 0.5f * yhi) * (float)(occ->height - 1);
    float maxSY = (0.5f - 0.5f * ylo) * (float)(occ->height - 1);
    float zNear = 0.5f * zlo + 0.5f;
    if (zNear < 0.0f || zNear > 1.0f) return 0;
    if (maxSX < 0.0f || minSX > (float)(occ->width - 1) ||
        maxSY < 0.0f || minSY > (float)(occ->height - 1)) return 0;
    if (minSX < 0.0f) minSX = 0.0f;
    if (maxSX > (float)(occ->width - 1)) maxSX = (float)(occ->width - 1);
    if (minSY < 0.0f) minSY = 0.0f;
    if (maxSY > (float)(occ->height - 1)) maxSY = (float)(occ->height - 1);
    int cx0 = (int)(minSX * (float)gba.occGridW / (float)occ->width);
    int cx1 = (int)(maxSX * (float)gba.occGridW / (float)occ->width);
    int cy0 = (int)(minSY * (float)gba.occGridH / (float)occ->height);
    int cy1 = (int)(maxSY * (float)gba.occGridH / (float)occ->height);
    if (cx0 < 0) cx0 = 0;
    if (cy0 < 0) cy0 = 0;
    if (cx0 >= (int)gba.occGridW) cx0 = (int)gba.occGridW - 1;
    if (cy0 >= (int)gba.occGridH) cy0 = (int)gba.occGridH - 1;
    if (cx1 < cx0) cx1 = cx0;
    if (cy1 < cy0) cy1 = cy0;
    if (cx1 >= (int)gba.occGridW) cx1 = (int)gba.occGridW - 1;
    if (cy1 >= (int)gba.occGridH) cy1 = (int)gba.occGridH - 1;
    for (int cy = cy0; cy <= cy1; cy++) {
        for (int cx = cx0; cx <= cx1; cx++) {
            float cellMax = gba.occMax[(size_t)cy * gba.occGridW + (uint32_t)cx];
            if (cellMax >= zNear - 1.0e-6f) return 0;
        }
    }
    return 1;
}

static int gba_occ_decide(uint32_t id, int occNow, uint32_t frame)
{
    if (gba.occFrame[id] == frame) return gba.occResult[id];
    if (gba.occFrame[id] + 1u == frame) {
        if (occNow) {
            if (gba.occStreak[id] < 255u) gba.occStreak[id]++;
        } else {
            gba.occStreak[id] = 0;
        }
    } else {
        gba.occStreak[id] = occNow ? 1u : 0u;
    }
    gba.occFrame[id] = frame;
    gba.occResult[id] = (occNow && gba.occStreak[id] >= 2u) ? 1u : 0u;
    return gba.occResult[id];
}

static int gba_build(const float planes[GBA_PLANES][4], const GBAOcclusion *occ)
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
    if (occ && occ->frame < gba.occLastFrame) {
        gba_err("BuildOccluded: la secuencia de frames retrocede");
        return GBA_ERR_STATE;
    }
    if (occ && gba_occ_prepare(occ) != GBA_OK) return GBA_ERR_ARG;
    if (occ) gba.occLastFrame = occ->frame;

    int n = 0;
    int frustumCulled = 0;
    for (int i = 0; i < gba.nDraw; i++) {
        const GBADrawable *d = &gba.draw[i];
        int visible = 1;
        for (int p = 0; p < GBA_PLANES && visible; p++) {
            float dist = planes[p][0] * d->x + planes[p][1] * d->y +
                         planes[p][2] * d->z + planes[p][3];
            if (dist < -d->radius) visible = 0;
        }
        if (visible) {
            gba.orderA[n++] = (uint32_t)i;
        } else {
            frustumCulled++;
            if (occ) (void)gba_occ_decide((uint32_t)i, 0, occ->frame);
        }
    }

    int occluded = 0;
    if (occ) {
        int m = 0;
        for (int i = 0; i < n; i++) {
            uint32_t id = gba.orderA[i];
            int now = gba_occ_test(&gba.draw[id], occ);
            if (gba_occ_decide(id, now, occ->frame)) {
                occluded++;
            } else {
                gba.orderA[m++] = id;
            }
        }
        n = m;
    }
    gba.nOrder = n;

    gba_cs(gba.orderA, gba.orderB, n, 0);
    gba_cs(gba.orderB, gba.orderA, n, 1);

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
    gba.stats.frustumCulled = (uint32_t)frustumCulled;
    gba.stats.occluded = (uint32_t)occluded;
    gba.stats.batches = (uint32_t)nb;
    gba.stats.instancedBatches = inst;
    gba.stats.drawCalls = calls;
    gba.frameOpen = 0;
    gba.built     = 1;
    gba_err("ok");
    return GBA_OK;
}

int GBA_Build(const float planes[GBA_PLANES][4])
{
    return gba_build(planes, NULL);
}

int GBA_BuildOccluded(const float planes[GBA_PLANES][4], const GBAOcclusion *occ)
{
    return gba_build(planes, occ);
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
