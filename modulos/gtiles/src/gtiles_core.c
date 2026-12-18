/* gtiles_core.c — núcleo del módulo gtiles (C99 puro). */
#include "gtiles.h"

#include <stdlib.h>
#include <string.h>

#define GTL_MAX_LAYERS 8

typedef struct GTLCell {
    uint16_t tile;   /* GTL_EMPTY = vacía                                */
    uint8_t  mask;
    uint8_t  pad;
} GTLCell;

struct GTLWorld {
    /* config */
    uint16_t mapW, mapH;
    uint8_t  layerCount;
    int32_t  texId;
    uint16_t tileW, tileH, margin, spacing, atlasW, atlasH;

    /* tileset */
    GTLTile  tiles[GTL_MAX_TILES];
    uint16_t tileCount;

    /* mapa: arrays planos por capa (Defold)                               */
    GTLCell* layers[GTL_MAX_LAYERS];

    /* regiones sucias por capa (bitmask compacta)                         */
    uint8_t* dirty[GTL_MAX_LAYERS]; /* [(rx*regionsY+ry) >> 3]             */
    uint16_t regionsX, regionsY, dirtyBytes;

    uint32_t dirtyCount; /* regiones sucias ahora (cacheada)               */

    /* v0.5.0 (F0): cull padding (PH1) y visibilidad por capa (D3)         */
    uint8_t  padX, padY;
    uint8_t  visibleMask; /* bit l = capa l visible; 0xFF en New           */
};

/* ----------------------------------------------------------------- util */

GTLWorld* GTL_New(const GTLConfig* cfg)
{
    if (!cfg || cfg->mapW == 0 || cfg->mapH == 0)
        return NULL;
    if (cfg->layerCount == 0 || cfg->layerCount > GTL_MAX_LAYERS)
        return NULL;

    GTLWorld* w = (GTLWorld*)calloc(1, sizeof(GTLWorld));
    if (!w)
        return NULL;

    w->mapW = cfg->mapW;
    w->mapH = cfg->mapH;
    w->layerCount = cfg->layerCount;
    w->texId = cfg->texId;
    w->tileW = cfg->tileW ? cfg->tileW : 16;
    w->tileH = cfg->tileH ? cfg->tileH : 16;
    w->margin = cfg->margin;
    w->spacing = cfg->spacing;
    w->atlasW = cfg->atlasW;
    w->atlasH = cfg->atlasH;

    w->regionsX = (w->mapW + GTL_REGION - 1) / GTL_REGION;
    w->regionsY = (w->mapH + GTL_REGION - 1) / GTL_REGION;
    w->dirtyBytes = (uint16_t)((w->regionsX * w->regionsY + 7) / 8);
    if (w->dirtyBytes == 0)
        w->dirtyBytes = 1;
    w->padX = 0;
    w->padY = 0;
    w->visibleMask = 0xFF;

    for (int l = 0; l < w->layerCount; l++) {
        w->layers[l] = (GTLCell*)calloc((size_t)w->mapW * w->mapH, sizeof(GTLCell));
        w->dirty[l] = (uint8_t*)calloc(w->dirtyBytes, 1);
        if (!w->layers[l] || !w->dirty[l]) {
            GTL_Free(w);
            return NULL;
        }
    }
    return w;
}

void GTL_Free(GTLWorld* w)
{
    if (!w)
        return;
    for (int l = 0; l < GTL_MAX_LAYERS; l++) {
        free(w->layers[l]);
        free(w->dirty[l]);
    }
    free(w);
}

/* ------------------------------------------------------------- tileset */

uint16_t GTL_AddTile(GTLWorld* w, int16_t atlasX, int16_t atlasY)
{
    if (!w || w->tileCount >= GTL_MAX_TILES)
        return GTL_EMPTY;
    GTLTile* t = &w->tiles[w->tileCount];
    memset(t, 0, sizeof(*t));
    t->atlasX = atlasX;
    t->atlasY = atlasY;
    return ++w->tileCount; /* índice 1..N; 0 es vacío                       */
}

const GTLTile* GTL_Tile(GTLWorld* w, uint16_t tile)
{
    if (!w || tile == GTL_EMPTY || tile > w->tileCount)
        return NULL;
    return &w->tiles[tile - 1];
}

void GTL_SetSolid(GTLWorld* w, uint16_t tile, bool solid, bool oneWay)
{
    GTLTile* t = (GTLTile*)GTL_Tile(w, tile);
    if (!t)
        return;
    t->solid = solid ? 1 : 0;
    t->oneWay = (solid && oneWay) ? 1 : 0;
}

void GTL_SetCustom(GTLWorld* w, uint16_t tile, int32_t custom)
{
    GTLTile* t = (GTLTile*)GTL_Tile(w, tile);
    if (t)
        t->custom = custom;
}

void GTL_SetTerrain(GTLWorld* w, uint16_t tile, uint8_t terrain, uint8_t pattern)
{
    GTLTile* t = (GTLTile*)GTL_Tile(w, tile);
    if (t) {
        t->terrain = terrain;
        t->pattern = pattern;
    }
}

void GTL_SetAnim(GTLWorld* w, uint16_t tile, float fps,
                 const uint16_t* frames, uint8_t count)
{
    GTLTile* t = (GTLTile*)GTL_Tile(w, tile);
    if (!t || count == 0 || count > GTL_MAX_ANIM || !frames)
        return;
    t->animFps = (fps > 0.0f) ? fps : 1.0f;
    t->animFrames = count;
    memcpy(t->anim, frames, count * sizeof(uint16_t));
}

void GTL_SetWang(GTLWorld* w, uint16_t tile, const uint8_t wang[8])
{
    GTLTile* t = (GTLTile*)GTL_Tile(w, tile);
    if (!t || !wang)
        return;
    memcpy(t->wang, wang, 8);
}

/* --------------------------------------------------- regiones sucias */

static void mark_dirty(GTLWorld* w, int layer, uint16_t x, uint16_t y)
{
    uint16_t rx = x / GTL_REGION, ry = y / GTL_REGION;
    uint32_t bit = (uint32_t)rx * w->regionsY + ry;
    w->dirty[layer][bit >> 3] |= (uint8_t)(1u << (bit & 7));
}

int GTL_DirtyRegions(GTLWorld* w, GTLRegion* out, int max)
{
    if (!w || !out)
        return 0;
    int n = 0;
    for (int l = 0; l < w->layerCount && n < max; l++) {
        for (uint32_t b = 0; b < (uint32_t)w->regionsX * w->regionsY && n < max; b++) {
            if (w->dirty[l][b >> 3] & (1u << (b & 7))) {
                out[n].layer = (uint8_t)l;
                out[n].rx = (uint16_t)(b / w->regionsY);
                out[n].ry = (uint16_t)(b % w->regionsY);
                n++;
            }
        }
    }
    return n;
}

void GTL_ClearDirty(GTLWorld* w)
{
    if (!w)
        return;
    for (int l = 0; l < w->layerCount; l++)
        memset(w->dirty[l], 0, w->dirtyBytes);
}

void GTL_SetLayerVisible(GTLWorld* w, uint8_t layer, bool visible)
{
    if (!w || layer >= w->layerCount || layer >= 8)
        return;
    if (visible)
        w->visibleMask |= (uint8_t)(1u << layer);
    else
        w->visibleMask &= (uint8_t)~(1u << layer);
}

void GTL_SetCullPad(GTLWorld* w, uint8_t padX, uint8_t padY)
{
    if (!w)
        return;
    w->padX = padX;
    w->padY = padY;
}

/* ---------------------------------------------------------------- mapa */

static bool in_map(GTLWorld* w, uint16_t x, uint16_t y)
{
    return x < w->mapW && y < w->mapH;
}

void GTL_SetTile(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y,
                 uint16_t tile, uint8_t mask)
{
    if (!w || layer >= w->layerCount || !in_map(w, x, y))
        return;
    if (tile != GTL_EMPTY && !GTL_Tile(w, tile))
        return;
    GTLCell* c = &w->layers[layer][(size_t)y * w->mapW + x];
    c->tile = tile;
    c->mask = (uint8_t)(mask & (GTL_FLIP_H | GTL_FLIP_V | GTL_ROT90));
    mark_dirty(w, layer, x, y);
}

uint16_t GTL_TileAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y)
{
    if (!w || layer >= w->layerCount || !in_map(w, x, y))
        return GTL_EMPTY;
    return w->layers[layer][(size_t)y * w->mapW + x].tile;
}

uint8_t GTL_MaskAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y)
{
    if (!w || layer >= w->layerCount || !in_map(w, x, y))
        return 0;
    return w->layers[layer][(size_t)y * w->mapW + x].mask;
}

void GTL_Fill(GTLWorld* w, uint8_t layer, uint16_t x0, uint16_t y0,
              uint16_t x1, uint16_t y1, uint16_t tile, uint8_t mask)
{
    if (!w || layer >= w->layerCount)
        return;
    if (x1 >= w->mapW)
        x1 = (uint16_t)(w->mapW - 1);
    if (y1 >= w->mapH)
        y1 = (uint16_t)(w->mapH - 1);
    for (uint16_t y = y0; y <= y1; y++)
        for (uint16_t x = x0; x <= x1; x++)
            GTL_SetTile(w, layer, x, y, tile, mask);
}

/* ------------------------------------------------------------ autotile */

/* bits de vecinos: N=1 NE=2 E=4 SE=8 S=16 SW=32 W=64 NW=128              */
static const int8_t NX[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
static const int8_t NY[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };

static uint8_t neighbor_mask(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y,
                             uint8_t terrain)
{
    uint8_t m = 0;
    for (int i = 0; i < 8; i++) {
        int nx = (int)x + NX[i];
        int ny = (int)y + NY[i];
        if (nx < 0 || ny < 0 || nx >= (int)w->mapW || ny >= (int)w->mapH) {
            m |= (uint8_t)(1u << i); /* fuera del mapa casa (bordes limpios) */
            continue;
        }
        uint16_t t = GTL_TileAt(w, layer, (uint16_t)nx, (uint16_t)ny);
        const GTLTile* def = GTL_Tile(w, t);
        if (def && def->terrain == terrain)
            m |= (uint8_t)(1u << i);
    }
    return m;
}

static uint8_t popcount8(uint8_t v)
{
    uint8_t n = 0;
    while (v) {
        n = (uint8_t)(n + (v & 1));
        v >>= 1;
    }
    return n;
}

int GTL_Autotile(GTLWorld* w, uint8_t layer, uint16_t x0, uint16_t y0,
                 uint16_t x1, uint16_t y1, uint8_t terrain)
{
    if (!w || layer >= w->layerCount || terrain == 0)
        return 0;
    if (x1 >= w->mapW)
        x1 = (uint16_t)(w->mapW - 1);
    if (y1 >= w->mapH)
        y1 = (uint16_t)(w->mapH - 1);

    int painted = 0;
    for (uint16_t y = y0; y <= y1; y++) {
        for (uint16_t x = x0; x <= x1; x++) {
            uint8_t want = neighbor_mask(w, layer, x, y, terrain);
            uint16_t best = GTL_EMPTY;
            uint8_t bestScore = 0;
            for (uint16_t t = 1; t <= w->tileCount; t++) {
                const GTLTile* def = &w->tiles[t - 1];
                if (def->terrain != terrain)
                    continue;
                /* bits de la vecindad que el pattern acierta               */
                uint8_t equal = (uint8_t)~(def->pattern ^ want);
                uint8_t hits = popcount8(equal);
                if (best == GTL_EMPTY || hits > bestScore
                    || (hits == bestScore && t < best)) {
                    best = t;
                    bestScore = hits;
                }
            }
            if (best != GTL_EMPTY) {
                GTL_SetTile(w, layer, x, y, best, 0);
                painted++;
            }
        }
    }
    return painted;
}

/* ---------------------------------------------------- autotile wang F0 */

static bool wang_nonzero(const uint8_t wang[8])
{
    for (int i = 0; i < 8; i++)
        if (wang[i])
            return true;
    return false;
}

int GTL_AutotileWang(GTLWorld* w, uint8_t layer, uint16_t x0, uint16_t y0,
                     uint16_t x1, uint16_t y1)
{
    if (!w || layer >= w->layerCount)
        return 0;
    if (!(w->visibleMask & (1u << layer)))
        return 0;
    if (x1 >= w->mapW)
        x1 = (uint16_t)(w->mapW - 1);
    if (y1 >= w->mapH)
        y1 = (uint16_t)(w->mapH - 1);

    int painted = 0;
    for (uint16_t y = y0; y <= y1; y++) {
        for (uint16_t x = x0; x <= x1; x++) {
            /* color exigido en el bit i: el vecino colocado en la dirección
             * i exige en el bit opuesto (i+4)%8. Vecino vacío o fuera del
             * mapa = color 0 (nada ahí); vecino colocado sin wang = any
             * (no restringe); vecino con wang = su color opuesto.        */
            uint8_t req[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
            bool any[8] = { false, false, false, false,
                            false, false, false, false };
            for (int i = 0; i < 8; i++) {
                int nx = (int)x + NX[i];
                int ny = (int)y + NY[i];
                if (nx < 0 || ny < 0 || nx >= (int)w->mapW || ny >= (int)w->mapH)
                    continue;
                const GTLTile* nd = GTL_Tile(w,
                    GTL_TileAt(w, layer, (uint16_t)nx, (uint16_t)ny));
                if (!nd)
                    continue;
                if (!wang_nonzero(nd->wang))
                    any[i] = true;
                else
                    req[i] = nd->wang[(i + 4) & 7];
            }
            uint16_t best = GTL_EMPTY;
            uint8_t bestScore = 0;
            for (uint16_t t = 1; t <= w->tileCount; t++) {
                const GTLTile* def = &w->tiles[t - 1];
                if (!wang_nonzero(def->wang))
                    continue;
                uint8_t score = 0;
                bool ok = true;
                for (int i = 0; i < 8; i++) {
                    if (def->wang[i] == 0)
                        continue;                 /* sin requisito ahí     */
                    if (any[i] || def->wang[i] == req[i])
                        score++;                  /* restricción satisfecha*/
                    else {
                        ok = false;               /* exige color que no hay*/
                        break;
                    }
                }
                if (!ok)
                    continue;
                if (best == GTL_EMPTY || score > bestScore
                    || (score == bestScore && t < best)) {
                    best = t;
                    bestScore = score;
                }
            }
            if (best != GTL_EMPTY) {
                GTL_SetTile(w, layer, x, y, best, 0);
                painted++;
            }
        }
    }
    return painted;
}

/* ------------------------------------------------ weighted randomize F0 */

static uint32_t xorshift32(uint32_t* s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

int GTL_WeightedRandomize(GTLWorld* w, uint8_t layer,
                          uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                          const GTLWeight* e, int count, uint32_t* rngInOut)
{
    if (!w || !e || !rngInOut || count <= 0 || layer >= w->layerCount)
        return 0;
    uint64_t total = 0;
    for (int i = 0; i < count; i++)
        if (GTL_Tile(w, e[i].tile))
            total += e[i].weight;
    if (total == 0)
        return 0;
    if (x1 >= w->mapW)
        x1 = (uint16_t)(w->mapW - 1);
    if (y1 >= w->mapH)
        y1 = (uint16_t)(w->mapH - 1);

    int painted = 0;
    for (uint16_t y = y0; y <= y1; y++) {
        for (uint16_t x = x0; x <= x1; x++) {
            uint32_t r = xorshift32(rngInOut) % (uint32_t)total;
            uint16_t chosen = GTL_EMPTY;
            for (int i = 0; i < count; i++) {
                if (!GTL_Tile(w, e[i].tile))
                    continue;
                if (r < e[i].weight) {
                    chosen = e[i].tile;
                    break;
                }
                r -= e[i].weight;
            }
            if (chosen != GTL_EMPTY) {
                GTL_SetTile(w, layer, x, y, chosen, 0);
                painted++;
            }
        }
    }
    return painted;
}

/* ---------------------------------------------------------- colisiones */

bool GTL_SolidAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y)
{
    const GTLTile* t = GTL_Tile(w, GTL_TileAt(w, layer, x, y));
    return t ? t->solid != 0 : false;
}

bool GTL_OneWayAt(GTLWorld* w, uint8_t layer, uint16_t x, uint16_t y)
{
    const GTLTile* t = GTL_Tile(w, GTL_TileAt(w, layer, x, y));
    return t ? t->oneWay != 0 : false;
}

bool GTL_SolidRect(GTLWorld* w, uint8_t layer, const GTLRect* r)
{
    if (!w || !r || layer >= w->layerCount || r->w <= 0.0f || r->h <= 0.0f)
        return false;

    int16_t x0 = (int16_t)(r->x / w->tileW);
    int16_t y0 = (int16_t)(r->y / w->tileH);
    int16_t x1 = (int16_t)((r->x + r->w - 0.001f) / w->tileW);
    int16_t y1 = (int16_t)((r->y + r->h - 0.001f) / w->tileH);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= (int16_t)w->mapW) x1 = (int16_t)(w->mapW - 1);
    if (y1 >= (int16_t)w->mapH) y1 = (int16_t)(w->mapH - 1);

    for (int16_t y = y0; y <= y1; y++)
        for (int16_t x = x0; x <= x1; x++)
            if (GTL_SolidAt(w, layer, (uint16_t)x, (uint16_t)y))
                return true;
    return false;
}

bool GTL_OneWayRect(GTLWorld* w, uint8_t layer, const GTLRect* r)
{
    if (!w || !r || layer >= w->layerCount || r->w <= 0.0f || r->h <= 0.0f)
        return false;
    int16_t x0 = (int16_t)(r->x / w->tileW);
    int16_t y0 = (int16_t)(r->y / w->tileH);
    int16_t x1 = (int16_t)((r->x + r->w - 0.001f) / w->tileW);
    int16_t y1 = (int16_t)((r->y + r->h - 0.001f) / w->tileH);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= (int16_t)w->mapW) x1 = (int16_t)(w->mapW - 1);
    if (y1 >= (int16_t)w->mapH) y1 = (int16_t)(w->mapH - 1);
    for (int16_t y = y0; y <= y1; y++)
        for (int16_t x = x0; x <= x1; x++)
            if (GTL_OneWayAt(w, layer, (uint16_t)x, (uint16_t)y))
                return true;
    return false;
}

uint8_t GTL_MoveBox(GTLWorld* w, uint8_t layer, const GTLRect* r,
                    float dx, float dy, float* outX, float* outY)
{
    if (!w || !r || layer >= w->layerCount) {
        if (outX) *outX = r ? r->x : 0.0f;
        if (outY) *outY = r ? r->y : 0.0f;
        return 0;
    }
    uint8_t blocked = 0;
    float x = r->x, y = r->y;
    GTLRect box = *r;
    if (dx != 0.0f) {
        box.x = x + dx;
        if (GTL_SolidRect(w, layer, &box)) blocked |= GTL_BLOCK_X;
        else x = box.x;
    }
    if (dy != 0.0f) {
        box.x = x; box.y = y + dy;
        if (GTL_SolidRect(w, layer, &box)) blocked |= GTL_BLOCK_Y;
        else y = box.y;
    }
    if (outX) *outX = x;
    if (outY) *outY = y;
    return blocked;
}

int GTL_QuerySolids(GTLWorld* w, uint8_t layer, const GTLRect* r,
                    GTLRect* out, int max)
{
    if (!w || !r || !out || max <= 0 || layer >= w->layerCount)
        return 0;

    int16_t x0 = (int16_t)(r->x / w->tileW);
    int16_t y0 = (int16_t)(r->y / w->tileH);
    int16_t x1 = (int16_t)((r->x + r->w - 0.001f) / w->tileW);
    int16_t y1 = (int16_t)((r->y + r->h - 0.001f) / w->tileH);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= (int16_t)w->mapW) x1 = (int16_t)(w->mapW - 1);
    if (y1 >= (int16_t)w->mapH) y1 = (int16_t)(w->mapH - 1);

    int n = 0;
    for (int16_t y = y0; y <= y1 && n < max; y++) {
        for (int16_t x = x0; x <= x1 && n < max; x++) {
            const GTLTile* t = GTL_Tile(w, GTL_TileAt(w, layer, (uint16_t)x, (uint16_t)y));
            if (!t || !t->solid)
                continue;
            out[n].x = (float)x * w->tileW;
            out[n].y = (float)y * w->tileH;
            out[n].w = (float)w->tileW;
            out[n].h = (float)w->tileH;
            n++;
        }
    }
    return n;
}

/* ------------------------------------------------------------- render */

int GTL_Cull(GTLWorld* w, uint8_t layer, const GTLRect* view, double time,
             GTLQuad* out, int max)
{
    if (!w || !view || !out || max <= 0 || layer >= w->layerCount)
        return 0;
    if (!(w->visibleMask & (1u << layer)))
        return 0;

    int16_t x0 = (int16_t)((int16_t)(view->x / w->tileW) - (int16_t)w->padX);
    int16_t y0 = (int16_t)((int16_t)(view->y / w->tileH) - (int16_t)w->padY);
    int16_t x1 = (int16_t)((int16_t)((view->x + view->w - 0.001f) / w->tileW)
                           + (int16_t)w->padX);
    int16_t y1 = (int16_t)((int16_t)((view->y + view->h - 0.001f) / w->tileH)
                           + (int16_t)w->padY);

    int n = 0;
    for (int16_t y = y0; y <= y1 && n < max; y++) {
        if (y < 0)
            continue;
        if (y >= (int16_t)w->mapH)
            break;
        for (int16_t x = x0; x <= x1 && n < max; x++) {
            if (x < 0)
                continue;
            if (x >= (int16_t)w->mapW)
                break;
            const GTLCell* c = &w->layers[layer][(size_t)y * w->mapW + x];
            if (c->tile == GTL_EMPTY)
                continue;

            uint16_t shown = c->tile;
            const GTLTile* def = &w->tiles[c->tile - 1];
            if (def->animFrames > 1) {
                int f = (int)(time * def->animFps);
                f %= def->animFrames;
                if (f < 0)
                    f += def->animFrames;
                shown = def->anim[f];
                def = &w->tiles[shown - 1];
            }

            float cw = (float)w->tileW, ch = (float)w->tileH;
            float tx = (float)(w->margin + def->atlasX * (w->tileW + w->spacing));
            float ty = (float)(w->margin + def->atlasY * (w->tileH + w->spacing));

            out[n].x = (float)x * w->tileW;
            out[n].y = (float)y * w->tileH;
            out[n].w = cw;
            out[n].h = ch;
            out[n].u0 = tx;
            out[n].v0 = ty;
            out[n].u1 = tx + cw;
            out[n].v1 = ty + ch;
            out[n].mask = c->mask;
            out[n].layer = layer;
            out[n].tile = shown;
            n++;
        }
    }
    return n;
}

/* ---------------------------------------------------------------- stats */

void GTL_GetStats(GTLWorld* w, GTLStats* out)
{
    if (!out)
        return;
    memset(out, 0, sizeof(*out));
    if (!w)
        return;

    out->layers = w->layerCount;
    out->tiles = w->tileCount;
    for (uint16_t t = 1; t <= w->tileCount; t++)
        if (w->tiles[t - 1].solid)
            out->solidTiles++;
    for (int l = 0; l < w->layerCount; l++) {
        size_t n = (size_t)w->mapW * w->mapH;
        for (size_t i = 0; i < n; i++)
            if (w->layers[l][i].tile != GTL_EMPTY)
                out->cells++;
    }
    GTLRegion tmp[64];
    int total = 0, got;
    do {
        got = GTL_DirtyRegions(w, tmp, 64);
        total += got;
    } while (got == 64);
    out->dirtyRegions = (uint32_t)total;
}

/* ------------------------------------------ serialización GTLD1 (v0.3) */

static void put16(uint8_t* p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t* p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}
static uint16_t get16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t get32(const uint8_t* p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t gtld1_size(const GTLWorld* w)
{
    uint32_t n = 4 + 2 + 2 + 1 + 4 + 12 + 2;   /* header */
    n += (uint32_t)w->tileCount * (2 + 2 + 5 + 4 + 2 + GTL_MAX_ANIM * 2); /* defs */
    n += (uint32_t)w->mapW * w->mapH * w->layerCount * 3;      /* celdas */
    return n;
}

int GTL_Save(const GTLWorld* w, void* buf, uint32_t cap, uint32_t* sizeOut)
{
    if (!w || !buf) return -1;
    uint32_t need = gtld1_size(w);
    if (sizeOut) *sizeOut = need;
    if (cap < need) return -2;
    uint8_t* p = (uint8_t*)buf;
    put32(p, GTLD1_MAGIC); p += 4;
    put16(p, w->mapW); p += 2;
    put16(p, w->mapH); p += 2;
    *p++ = w->layerCount;
    put32(p, (uint32_t)w->texId); p += 4;
    put16(p, w->tileW); p += 2;  put16(p, w->tileH); p += 2;
    put16(p, w->margin); p += 2; put16(p, w->spacing); p += 2;
    put16(p, w->atlasW); p += 2; put16(p, w->atlasH); p += 2;
    put16(p, w->tileCount); p += 2;
    for (uint32_t t = 0; t < w->tileCount; t++) {
        const GTLTile* d = &w->tiles[t];
        put16(p, (uint16_t)d->atlasX); p += 2;
        put16(p, (uint16_t)d->atlasY); p += 2;
        *p++ = d->solid; *p++ = d->oneWay; *p++ = d->terrain;
        *p++ = d->pattern; *p++ = d->animFrames;
        put32(p, (uint32_t)d->custom); p += 4;
        put16(p, (uint16_t)(d->animFps * 1000.0f)); p += 2;
        for (int a = 0; a < GTL_MAX_ANIM; a++) { put16(p, d->anim[a]); p += 2; }
    }
    for (uint8_t l = 0; l < w->layerCount; l++) {
        const GTLCell* cells = w->layers[l];
        for (uint32_t i = 0; i < (uint32_t)w->mapW * w->mapH; i++) {
            put16(p, cells[i].tile); p += 2;
            *p++ = cells[i].mask;
        }
    }
    return 0;
}

int GTL_Load(GTLWorld* w, const void* buf, uint32_t size)
{
    if (!w || !buf || size < 27) return -1;
    const uint8_t* p = (const uint8_t*)buf;
    const uint8_t* end = p + size;
    if (get32(p) != GTLD1_MAGIC) return -3;
    p += 4;
    uint16_t mapW = get16(p); p += 2;
    uint16_t mapH = get16(p); p += 2;
    uint8_t  layerCount = *p++;
    uint32_t texId = get32(p); p += 4;
    if (mapW != w->mapW || mapH != w->mapH || layerCount != w->layerCount)
        return -3;                        /* config distinta               */
    w->texId = (int32_t)texId;
    w->tileW = get16(p); p += 2;  w->tileH = get16(p); p += 2;
    w->margin = get16(p); p += 2; w->spacing = get16(p); p += 2;
    w->atlasW = get16(p); p += 2; w->atlasH = get16(p); p += 2;
    uint16_t tileCount = get16(p); p += 2;
    if (tileCount > GTL_MAX_TILES) return -3;
    if ((size_t)(end - p) < (size_t)tileCount * (2 + 2 + 5 + 4 + 2 + GTL_MAX_ANIM * 2))
        return -3;
    w->tileCount = tileCount;
    for (uint32_t t = 0; t < tileCount; t++) {
        GTLTile* d = &w->tiles[t];
        memset(d, 0, sizeof *d);
        d->atlasX = (int16_t)get16(p); p += 2;
        d->atlasY = (int16_t)get16(p); p += 2;
        d->solid = *p++; d->oneWay = *p++; d->terrain = *p++;
        d->pattern = *p++; d->animFrames = *p++;
        d->custom = (int32_t)get32(p); p += 4;
        d->animFps = (float)get16(p) / 1000.0f; p += 2;
        for (int a = 0; a < GTL_MAX_ANIM; a++) { d->anim[a] = get16(p); p += 2; }
    }
    for (uint8_t l = 0; l < w->layerCount; l++) {
        GTLCell* cells = w->layers[l];
        for (uint32_t i = 0; i < (uint32_t)w->mapW * w->mapH; i++) {
            if (p + 3 > end) return -3;
            cells[i].tile = get16(p); p += 2;
            cells[i].mask = *p++;
        }
        memset(w->dirty[l], 0, w->dirtyBytes);   /* cargado = limpio      */
    }
    w->dirtyCount = 0;
    return 0;
}
