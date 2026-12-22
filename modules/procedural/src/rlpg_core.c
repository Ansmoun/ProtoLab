/* rlpg_core.c — nucleo de Generacion Procedural (9): xorshift64*, streams,
 * value noise entero, fBm y mazos de Rogue. Todo entero: determinista en
 * cualquier maquina. Ver docs/ENGINE.md.
 */
#include "rlpg.h"

#include <math.h>
#include <string.h>

#ifndef RLPG_DISABLED

/* ---------------- PRNG: xorshift64* -------------------------------- */
void RLPG_Seed(RLPG_Rng *rng, uint64_t seed) {
    if (!rng) return;
    rng->state = seed ? seed : 0x9E3779B97F4A7C15ull;
}

uint32_t RLPG_NextU32(RLPG_Rng *rng) {
    if (!rng) return 0;
    uint64_t x = rng->state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng->state = x;
    return (uint32_t)((x * 0x2545F4914F6CDD1Dull) >> 32);
}

float RLPG_NextFloat(RLPG_Rng *rng) {
    return (float)(RLPG_NextU32(rng) >> 8) * (1.0f / 16777216.0f);
}

int RLPG_NextRange(RLPG_Rng *rng, int lo, int hi) {
    if (hi <= lo) return lo;
    uint32_t r = RLPG_NextU32(rng);
    return lo + (int)(r % (uint32_t)(hi - lo + 1));
}

/* ---------------- streams ------------------------------------------- */
void RLPG_Stream(RLPG_Rng *rng, uint64_t masterSeed, uint32_t id) {
    /* splitmix64 para derivar: los streams son independientes entre si */
    uint64_t z = masterSeed ^ (0x9E3779B97F4A7C15ull * (uint64_t)(id + 1));
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    RLPG_Seed(rng, z);
}

void RLPG_PairInit(RLPG_Pair *p, uint64_t masterSeed) {
    if (!p) return;
    RLPG_Stream(&p->layout, masterSeed, 0x4C41594Fu);
    RLPG_Stream(&p->paint, masterSeed, 0x5041494Eu);
}

uint32_t RLPG_LayoutNext(RLPG_Pair *p) {
    return p ? RLPG_NextU32(&p->layout) : 0;
}

uint32_t RLPG_PaintNext(RLPG_Pair *p) {
    return p ? RLPG_NextU32(&p->paint) : 0;
}

/* ---------------- value noise entero --------------------------------- */
/* hash entero 2D/3D (portable, sin trig): [0,1) */
static float rlpg_hash2(uint64_t seed, int x, int y) {
    uint64_t h = seed;
    h ^= (uint64_t)(uint32_t)x * 0x9E3779B97F4A7C15ull;
    h ^= (uint64_t)(uint32_t)y * 0xC2B2AE3D27D4EB4Full;
    h ^= h >> 33;
    h *= 0xFF51AFD7ED558CCDull;
    h ^= h >> 33;
    return (float)(uint32_t)(h >> 32) * (1.0f / 4294967296.0f);
}

static float rlpg_hash3(uint64_t seed, int x, int y, int z) {
    uint64_t h = seed;
    h ^= (uint64_t)(uint32_t)x * 0x9E3779B97F4A7C15ull;
    h ^= (uint64_t)(uint32_t)y * 0xC2B2AE3D27D4EB4Full;
    h ^= (uint64_t)(uint32_t)z * 0x165667B19E3779F9ull;
    h ^= h >> 33;
    h *= 0xFF51AFD7ED558CCDull;
    h ^= h >> 33;
    return (float)(uint32_t)(h >> 32) * (1.0f / 4294967296.0f);
}

static inline float rlpg_fade(float t) { return t * t * (3.0f - 2.0f * t); }

float RLPG_Noise2(uint64_t seed, float x, float y) {
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float tx = rlpg_fade(x - (float)xi);
    float ty = rlpg_fade(y - (float)yi);
    float a = rlpg_hash2(seed, xi,     yi);
    float b = rlpg_hash2(seed, xi + 1, yi);
    float c = rlpg_hash2(seed, xi,     yi + 1);
    float d = rlpg_hash2(seed, xi + 1, yi + 1);
    return (a + (b - a) * tx) * (1.0f - ty) +
           (c + (d - c) * tx) * ty;
}

float RLPG_Noise3(uint64_t seed, float x, float y, float z) {
    int xi = (int)floorf(x), yi = (int)floorf(y), zi = (int)floorf(z);
    float tx = rlpg_fade(x - (float)xi);
    float ty = rlpg_fade(y - (float)yi);
    float tz = rlpg_fade(z - (float)zi);
    float c000 = rlpg_hash3(seed, xi,   yi,   zi);
    float c100 = rlpg_hash3(seed, xi+1, yi,   zi);
    float c010 = rlpg_hash3(seed, xi,   yi+1, zi);
    float c110 = rlpg_hash3(seed, xi+1, yi+1, zi);
    float c001 = rlpg_hash3(seed, xi,   yi,   zi+1);
    float c101 = rlpg_hash3(seed, xi+1, yi,   zi+1);
    float c011 = rlpg_hash3(seed, xi,   yi+1, zi+1);
    float c111 = rlpg_hash3(seed, xi+1, yi+1, zi+1);
    float x00 = c000 + (c100 - c000) * tx;
    float x10 = c010 + (c110 - c010) * tx;
    float x01 = c001 + (c101 - c001) * tx;
    float x11 = c011 + (c111 - c011) * tx;
    float y0 = x00 + (x10 - x00) * ty;
    float y1 = x01 + (x11 - x01) * ty;
    return y0 + (y1 - y0) * tz;
}

float RLPG_Fbm2(uint64_t seed, float x, float y, int octaves, float pers) {
    if (octaves < 1) octaves = 1;
    if (octaves > 8) octaves = 8;
    float sum = 0.0f, amp = 1.0f, norm = 0.0f;
    float fx = x, fy = y;
    for (int o = 0; o < octaves; o++) {
        sum += RLPG_Noise2(seed + (uint64_t)o * 0x2545F491ull, fx, fy) * amp;
        norm += amp;
        amp *= pers;
        fx *= 2.0f; fy *= 2.0f;
    }
    return norm > 0 ? sum / norm : 0.0f;
}

/* Campo fBm optimizado (la epoca: hashear la REJILLA una vez por octava
 * e interpolar por pixel — no hashear por pixel). Mismo resultado que
 * llamar RLPG_Fbm2 por punto (misma semilla base por octava). */
void RLPG_Fbm2Field(uint64_t seed, float ox, float oy, float scale,
                    int octaves, float pers, float *out, int w, int h) {
    if (!out || w <= 0 || h <= 0 || scale <= 0) return;
    if (octaves < 1) octaves = 1;
    if (octaves > 8) octaves = 8;
    memset(out, 0, sizeof(float) * (size_t)w * h);
    float amp = 1.0f, norm = 0.0f;
    for (int o = 0; o < octaves; o++) {
        norm += amp;
        amp *= pers;
    }
    amp = 1.0f;
    for (int o = 0; o < octaves; o++) {
        uint64_t oseed = seed + (uint64_t)o * 0x2545F491ull;
        float freq = (float)(1 << o);
        float stepPx = scale / freq;                   /* pixeles por celda */
        if (stepPx < 1.0f) stepPx = 1.0f;
        float baseX = ox * freq, baseY = oy * freq;
        int xi0 = (int)floorf(baseX), yi0 = (int)floorf(baseY);
        int lw = (int)(w / stepPx) + 3;                /* celdas + margen   */
        int lh = (int)(h / stepPx) + 3;
        if (lw > 66) lw = 66;
        if (lh > 66) lh = 66;
        static float lat[66 * 66];
        for (int j = 0; j < lh; j++)
            for (int i = 0; i < lw; i++)
                lat[j*66+i] = rlpg_hash2(oseed, xi0 + i, yi0 + j);
        float fpx = 1.0f / stepPx;
        float oxl = baseX - (float)xi0;                /* offset local [0,1) */
        float oyl = baseY - (float)yi0;
        float ampN = amp / norm;
        for (int j = 0; j < h; j++) {
            float gy = oyl + j * fpx;
            int yi = (int)gy;
            float ty = rlpg_fade(gy - (float)yi);
            if (yi > lh - 2) yi = lh - 2;
            const float *rowA = &lat[(size_t)yi * 66];
            const float *rowB = rowA + 66;
            float *row = &out[(size_t)j * w];
            float gx = oxl;
            for (int i = 0; i < w; i++) {
                int xi = (int)gx;
                float tx = rlpg_fade(gx - (float)xi);
                gx += fpx;
                if (xi > lw - 2) xi = lw - 2;
                float a = rowA[xi], b = rowA[xi+1];
                float c = rowB[xi], d = rowB[xi+1];
                float v = (a + (b - a) * tx) * (1.0f - ty) +
                          (c + (d - c) * tx) * ty;
                row[i] += v * ampN;
            }
        }
        amp *= pers;
    }
}

/* ---------------- flow noise (warping de dominio) --------------------- */
float RLPG_Fbm2Warped(uint64_t seed, float x, float y,
                      int octaves, float pers,
                      float warpAmp, float warpScale) {
    if (warpAmp <= 0.0f) return RLPG_Fbm2(seed, x, y, octaves, pers);
    float wx = RLPG_Fbm2(seed ^ 0xA5A5A5A5ull,
                         x * warpScale + 11.3f, y * warpScale + 7.7f, 3, 0.5f)
             - 0.5f;
    float wy = RLPG_Fbm2(seed ^ 0x5A5A5A5Aull,
                         x * warpScale + 3.1f, y * warpScale + 13.7f, 3, 0.5f)
             - 0.5f;
    return RLPG_Fbm2(seed, x + warpAmp * wx, y + warpAmp * wy,
                     octaves, pers);
}

void RLPG_Fbm2WarpedField(uint64_t seed, float ox, float oy, float scale,
                          int octaves, float pers,
                          float warpAmp, float warpScale,
                          float *out, int w, int h) {
    /* por-punto a propósito: el camino rapido de Fbm2Field no puede
     * representar frecuencias > 1 celda/pixel (stepPx se clampa a 1) y el
     * warp escala la frecuencia hacia abajo. Correcto > rapido. */
    if (!out || w <= 0 || h <= 0 || scale <= 0) return;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            out[(size_t)j * w + i] =
                RLPG_Fbm2Warped(seed, ox + i * scale, oy + j * scale,
                                octaves, pers, warpAmp, warpScale);
}

/* ---------------- biomas por capas ------------------------------------ */
void RLPG_BiomeDefault(RLPG_BiomeTable *t) {
    if (!t) return;
    t->seaLevel = 0.30f;
    t->beach    = 0.38f;
    t->rock     = 0.72f;
    t->snow     = 0.85f;
    t->tempHot  = 0.75f;
    t->humidWet = 0.62f;
}

RLPG_Biome RLPG_BiomeAt(const RLPG_BiomeTable *t,
                        float height, float temp, float humid) {
    if (!t) return RLPG_BIOME_GRASS;
    if (height < t->seaLevel) return RLPG_BIOME_WATER;
    if (height < t->beach)    return RLPG_BIOME_SAND;
    if (height > t->snow)     return RLPG_BIOME_SNOW;
    if (height > t->rock)     return RLPG_BIOME_ROCK;
    if (temp > t->tempHot)    return RLPG_BIOME_DESERT;
    if (humid > t->humidWet)  return RLPG_BIOME_FOREST;
    return RLPG_BIOME_GRASS;
}

void RLPG_BiomeField(const RLPG_BiomeTable *t,
                     const float *height, const float *temp,
                     const float *humid, uint8_t *out, int w, int h) {
    if (!t || !height || !out || w <= 0 || h <= 0) return;
    int useTemp = temp != 0, useHumid = humid != 0;
    for (int i = 0; i < w * h; i++)
        out[i] = (uint8_t)RLPG_BiomeAt(t, height[i],
                                       useTemp ? temp[i] : 0.0f,
                                       useHumid ? humid[i] : 0.0f);
}

/* ---------------- mazo de Rogue -------------------------------------- */
int RLPG_DungeonGen(uint64_t seed, const RLPG_DungeonCfg *cfg, RLPG_Dungeon *out) {
    if (!cfg || !out || cfg->gw <= 4 || cfg->gh <= 4) return 0;
    if (cfg->gw > RLPG_MAX_GRID || cfg->gh > RLPG_MAX_GRID) return 0;
    RLPG_Rng rng;
    RLPG_Stream(&rng, seed, 0xD00Du);
    memset(out, 0, sizeof(*out));
    out->gw = cfg->gw;
    out->gh = cfg->gh;
    int placed = 0;
    int tries = cfg->tries > 0 ? cfg->tries : 40;
    for (int attempt = 0; attempt < cfg->roomTarget * tries && placed < cfg->roomTarget; attempt++) {
        int rw = RLPG_NextRange(&rng, cfg->minW > 2 ? cfg->minW : 2, cfg->maxW);
        int rh = RLPG_NextRange(&rng, cfg->minH > 2 ? cfg->minH : 2, cfg->maxH);
        int rx = RLPG_NextRange(&rng, 1, cfg->gw - rw - 1);
        int ry = RLPG_NextRange(&rng, 1, cfg->gh - rh - 1);
        if (rx < 1 || ry < 1 || rx + rw >= cfg->gw || ry + rh >= cfg->gh) continue;
        /* solape con margen 1: la epoca deja muros entre salas */
        bool overlap = false;
        for (int r = 0; r < placed && !overlap; r++) {
            RLPG_Room *o = &out->rooms[r];
            if (rx - 1 < o->x + o->w + 1 && rx + rw + 1 > o->x - 1 &&
                ry - 1 < o->y + o->h + 1 && ry + rh + 1 > o->y - 1)
                overlap = true;
        }
        if (overlap) continue;
        out->rooms[placed].x = rx; out->rooms[placed].y = ry;
        out->rooms[placed].w = rw; out->rooms[placed].h = rh;
        placed++;
    }
    out->roomCount = placed;
    /* pintar salas */
    for (int r = 0; r < placed; r++) {
        RLPG_Room *o = &out->rooms[r];
        for (int y = o->y; y < o->y + o->h; y++)
            for (int x = o->x; x < o->x + o->w; x++)
                out->grid[y * out->gw + x] = 1;
    }
    /* pasillos en L: sala i conecta con la i+1 (por el centro) */
    for (int r = 0; r + 1 < placed; r++) {
        int ax = out->rooms[r].x + out->rooms[r].w / 2;
        int ay = out->rooms[r].y + out->rooms[r].h / 2;
        int bx = out->rooms[r+1].x + out->rooms[r+1].w / 2;
        int by = out->rooms[r+1].y + out->rooms[r+1].h / 2;
        int x = ax, y = ay;
        while (x != bx) {
            out->grid[y * out->gw + x] = out->grid[y * out->gw + x] ? 1 : 2;
            x += bx > x ? 1 : -1;
        }
        while (y != by) {
            out->grid[y * out->gw + x] = out->grid[y * out->gw + x] ? 1 : 2;
            y += by > y ? 1 : -1;
        }
        out->grid[by * out->gw + bx] = 1;
    }
    return placed;
}

bool RLPG_DungeonConnected(const RLPG_Dungeon *d) {
    if (!d || d->roomCount < 1) return false;
    static uint8_t vis[RLPG_MAX_GRID * RLPG_MAX_GRID];
    static int q[RLPG_MAX_GRID * RLPG_MAX_GRID];
    memset(vis, 0, (size_t)d->gw * d->gh);
    int qh = 0, qt = 0;
    const RLPG_Room *first = &d->rooms[0];
    q[qt++] = (first->y + first->h/2) * d->gw + first->x + first->w/2;
    vis[q[0]] = 1;
    while (qh < qt) {
        int cur = q[qh++];
        int cx = cur % d->gw, cy = cur / d->gw;
        static const int dx[4] = { 1, -1, 0, 0 };
        static const int dy[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++) {
            int nx = cx + dx[k], ny = cy + dy[k];
            if (nx < 0 || ny < 0 || nx >= d->gw || ny >= d->gh) continue;
            int ni = ny * d->gw + nx;
            if (vis[ni] || d->grid[ni] == 0) continue;
            vis[ni] = 1;
            q[qt++] = ni;
        }
    }
    /* todas las celdas de sala deben ser alcanzables */
    for (int r = 0; r < d->roomCount; r++) {
        const RLPG_Room *o = &d->rooms[r];
        for (int y = o->y; y < o->y + o->h; y++)
            for (int x = o->x; x < o->x + o->w; x++)
                if (!vis[y * d->gw + x]) return false;
    }
    return true;
}

/* ---------------- poblado del mazo ------------------------------------ */
int RLPG_Populate(const RLPG_Dungeon *d, uint64_t seed,
                  int chestsPerRoom, int enemiesPerRoom,
                  RLPG_Prop *out, int max) {
    if (!d || !out || max <= 0 || d->roomCount <= 0) return 0;
    if (chestsPerRoom < 0) chestsPerRoom = 0;
    if (enemiesPerRoom < 0) enemiesPerRoom = 0;
    int n = 0;
    for (int r = 0; r < d->roomCount; r++) {
        RLPG_Rng rng;
        RLPG_Stream(&rng, seed, (uint32_t)(r + 1));   /* stream POR SALA */
        const RLPG_Room *o = &d->rooms[r];
        for (int c = 0; c < chestsPerRoom + enemiesPerRoom; c++) {
            if (n >= max) return n;
            int x = o->x + RLPG_NextRange(&rng, 0, o->w - 1);
            int y = o->y + RLPG_NextRange(&rng, 0, o->h - 1);
            if (d->grid[y * d->gw + x] == 0) continue; /* celda libre sola */
            out[n].room = r;
            out[n].x = x;
            out[n].y = y;
            out[n].kind = c < chestsPerRoom ? RLPG_PROP_CHEST
                                            : RLPG_PROP_ENEMY;
            n++;
        }
    }
    return n;
}

/* ---------------- Wave Function Collapse ------------------------------ */
/* Máscara de candidatos: bit i = el tile i sigue posible en la celda. */
static int rlpg_wfc_popcount(uint16_t m) {
    int c = 0;
    while (m) { c += m & 1; m >>= 1; }
    return c;
}

static int rlpg_wfc_ctz(uint16_t m) {
    int c = 0;
    while (!(m & 1)) { m >>= 1; c++; }
    return c;
}

/* propaga las celdas encoladas recien fijadas; -1 si contradiccion.
 * comp[k][a]: máscara de tiles permitidos como vecino k de a
 * (k: 0=derecha, 1=izquierda, 2=debajo, 3=encima), precalculada. */
static int rlpg_wfc_propagate(const uint16_t comp[4][RLPG_WFC_MAX_TILES],
                              uint16_t *cand, int w, int h,
                              int *queue, int *qhead, int *qtail, int qcap) {
    static const int dx[4] = { 1, -1, 0, 0 };
    static const int dy[4] = { 0, 0, 1, -1 };
    while (*qhead < *qtail) {
        int cur = queue[(*qhead)++];
        int cx = cur % w, cy = cur / w;
        for (int k = 0; k < 4; k++) {
            int nx = cx + dx[k], ny = cy + dy[k];
            if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
            int ni = ny * w + nx;
            if (rlpg_wfc_popcount(cand[ni]) == 1) continue; /* ya fijo */
            uint16_t allowed = 0;
            uint16_t m = cand[cur];
            while (m) {
                int a = rlpg_wfc_ctz(m);
                m &= (uint16_t)(m - 1);
                allowed |= comp[k][a];
            }
            uint16_t next = cand[ni] & allowed;
            if (next == 0) return -1;
            if (next != cand[ni]) {
                cand[ni] = next;
                if (rlpg_wfc_popcount(next) == 1 && *qtail < qcap)
                    queue[(*qtail)++] = ni;
            }
        }
    }
    return 0;
}

int RLPG_WfcRun(const RLPG_WfcTile *tiles, int nTiles,
                int w, int h, uint64_t seed, uint8_t *out) {
    if (!tiles || !out || nTiles <= 0 || nTiles > RLPG_WFC_MAX_TILES ||
        w <= 0 || h <= 0 || w * h > 1024) return -1;
    static uint16_t comp[4][RLPG_WFC_MAX_TILES];
    for (int k = 0; k < 4; k++)
        for (int a = 0; a < nTiles; a++) comp[k][a] = 0;
    for (int a = 0; a < nTiles; a++)
        for (int t = 0; t < nTiles; t++) {
            if (tiles[a].e == tiles[t].w) comp[0][a] |= 1u << t;
            if (tiles[a].w == tiles[t].e) comp[1][a] |= 1u << t;
            if (tiles[a].s == tiles[t].n) comp[2][a] |= 1u << t;
            if (tiles[a].n == tiles[t].s) comp[3][a] |= 1u << t;
        }
    uint16_t full = (uint16_t)((1u << nTiles) - 1);
    static uint16_t cand[1024];
    static int queue[2048];
    /* sin retroceso: si un intento cae en contradicción, se reinicia con
     * la semilla derivada del intento (determinista igualmente) */
    for (int attempt = 0; attempt < 8; attempt++) {
        int qhead = 0, qtail = 0;
        for (int i = 0; i < w * h; i++) { cand[i] = full; out[i] = 0xFF; }
        RLPG_Rng rng;
        RLPG_Stream(&rng, seed + (uint64_t)attempt * 0x9E3779B97F4A7C15ull,
                    0xC011u);
        int failed = 0;
        for (;;) {
            int pick = -1, best = nTiles + 1, remaining = 0;
            for (int i = 0; i < w * h; i++) {
                int pc = rlpg_wfc_popcount(cand[i]);
                if (pc > 1) { remaining++; if (pc < best) { best = pc; pick = i; } }
            }
            if (remaining == 0) break;
            if (pick < 0) { failed = 1; break; }
            int pc = rlpg_wfc_popcount(cand[pick]);
            int nth = RLPG_NextRange(&rng, 0, pc - 1);
            int tile = rlpg_wfc_ctz((uint16_t)(cand[pick] >> nth));
            for (int t = 0, seen = 0; t < nTiles; t++)
                if (cand[pick] & (1u << t))
                    if (seen++ == nth) { tile = t; break; }
            cand[pick] = (uint16_t)(1u << tile);
            qhead = 0; qtail = 0;
            queue[qtail++] = pick;
            if (rlpg_wfc_propagate(comp, cand, w, h,
                                   queue, &qhead, &qtail, 2048) != 0) {
                failed = 1; break;
            }
        }
        if (failed) continue;
        for (int i = 0; i < w * h; i++)
            out[i] = (uint8_t)rlpg_wfc_ctz(cand[i]);
        return 0;
    }
    return -1;
}

/* ---------------- cuevas: automatas celulares ------------------------ */
void RLPG_CavesDefault(RLPG_CavesCfg *c) {
    if (!c) return;
    c->w = 48; c->h = 48;
    c->fill = 0.46f; c->steps = 5;
    c->birth = 5; c->survive = 4;
    c->fbmBias = 0.35f; c->fbmScale = 0.09f;
    c->border = 1;
}

void RLPG_CavesGen(uint64_t seed, const RLPG_CavesCfg *cfg, uint8_t *out) {
    if (!cfg || !out) return;
    const int w = cfg->w, h = cfg->h;
    if (w <= 0 || h <= 0 || w > RLPG_CAVES_MAX || h > RLPG_CAVES_MAX) return;

    static uint8_t bufs[2][RLPG_CAVES_MAX * RLPG_CAVES_MAX];
    uint8_t *a = bufs[0], *b = bufs[1];

    RLPG_Rng rng;
    RLPG_Stream(&rng, seed, 0xCAFEu);

    /* siembra: umbral por celda desplazado por fBm (estratos) */
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float p = cfg->fill;
            if (cfg->fbmBias > 0.0f) {
                float f = RLPG_Fbm2(seed ^ 0x5EEDCAFEull,
                                    (float)x * cfg->fbmScale,
                                    (float)y * cfg->fbmScale, 4, 0.5f);
                p += cfg->fbmBias * (f - 0.5f);
            }
            if (p < 0.05f) p = 0.05f;
            if (p > 0.95f) p = 0.95f;
            a[y * w + x] = (RLPG_NextFloat(&rng) < p) ? 1 : 0;
        }
    }
    if (cfg->border) {
        for (int x = 0; x < w; x++) { a[x] = 1; a[(h - 1) * w + x] = 1; }
        for (int y = 0; y < h; y++) { a[y * w] = 1; a[y * w + w - 1] = 1; }
    }

    /* smoothing: regla de vida/muerte con vecindario de Moore (8) */
    for (int s = 0; s < cfg->steps; s++) {
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                int n = 0;
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if (dx == 0 && dy == 0) continue;
                        int nx = x + dx, ny = y + dy;
                        if (nx < 0 || ny < 0 || nx >= w || ny >= h) {
                            if (cfg->border) n++;   /* fuera = roca   */
                        } else if (a[ny * w + nx]) {
                            n++;
                        }
                    }
                }
                uint8_t me = a[y * w + x];
                b[y * w + x] = (uint8_t)(me ? (n >= cfg->survive)
                                            : (n >= cfg->birth));
            }
        }
        uint8_t *tmp = a; a = b; b = tmp;
    }
    memcpy(out, a, (size_t)(w * h));
}

/* ---------------- semillas legibles ---------------------------------- */
static const char RLPG_B32[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";

void RLPG_SeedEncode(uint64_t seed, char *out) {
    if (!out) return;
    char code[14];
    for (int i = 12; i >= 0; i--)
        code[i] = RLPG_B32[(seed >> (5 * (12 - i))) & 31];
    code[13] = 0;
    int p = 0;
    for (int i = 0; i < 13; i++) {
        if (i == 5 || i == 9) out[p++] = '-';
        out[p++] = code[i];
    }
    out[p] = 0;
}

int RLPG_SeedDecode(const char *code, uint64_t *out) {
    if (!code || !out) return -1;
    uint64_t v = 0;
    int n = 0;
    for (const char *p = code; *p; p++) {
        char c = *p;
        if (c == '-') continue;
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        if (c == 'O') c = '0';
        if (c == 'I' || c == 'L') c = '1';
        if (c == 'U') c = 'V';
        int idx = -1;
        for (int i = 0; i < 32; i++)
            if (RLPG_B32[i] == c) { idx = i; break; }
        if (idx < 0) return -1;
        v = (v << 5) | (uint64_t)idx;
        n++;
    }
    if (n != 13) return -1;
    *out = v;
    return 0;
}

uint64_t RLPG_SeedFromText(const char *text) {
    if (!text) return 0;
    uint64_t h = 0xCBF29CE484222325ull;   /* FNV-1a 64 */
    for (const unsigned char *p = (const unsigned char *)text; *p; p++) {
        h ^= (uint64_t)*p;
        h *= 0x100000001B3ull;
    }
    return h ? h : 0x9E3779B97F4A7C15ull;
}

#else /* RLPG_DISABLED: stubs vacios */

void RLPG_Seed(RLPG_Rng *rng, uint64_t seed) { (void)rng;(void)seed; }
uint32_t RLPG_NextU32(RLPG_Rng *rng) { (void)rng; return 0; }
float RLPG_NextFloat(RLPG_Rng *rng) { (void)rng; return 0.0f; }
int RLPG_NextRange(RLPG_Rng *rng, int lo, int hi) { (void)rng;(void)lo;(void)hi; return lo; }
void RLPG_Stream(RLPG_Rng *rng, uint64_t masterSeed, uint32_t id) { (void)rng;(void)masterSeed;(void)id; }
void RLPG_PairInit(RLPG_Pair *p, uint64_t masterSeed) { (void)p;(void)masterSeed; }
uint32_t RLPG_LayoutNext(RLPG_Pair *p) { (void)p; return 0; }
uint32_t RLPG_PaintNext(RLPG_Pair *p) { (void)p; return 0; }
float RLPG_Noise2(uint64_t seed, float x, float y) { (void)seed;(void)x;(void)y; return 0.0f; }
float RLPG_Noise3(uint64_t seed, float x, float y, float z) { (void)seed;(void)x;(void)y;(void)z; return 0.0f; }
float RLPG_Fbm2(uint64_t seed, float x, float y, int o, float p) { (void)seed;(void)x;(void)y;(void)o;(void)p; return 0.0f; }
void RLPG_Fbm2Field(uint64_t seed, float ox, float oy, float s, int o, float p, float *out, int w, int h) { (void)seed;(void)ox;(void)oy;(void)s;(void)o;(void)p;(void)out;(void)w;(void)h; }
float RLPG_Fbm2Warped(uint64_t seed, float x, float y, int o, float p, float wa, float ws) { (void)seed;(void)x;(void)y;(void)o;(void)p;(void)wa;(void)ws; return 0.0f; }
void RLPG_Fbm2WarpedField(uint64_t seed, float ox, float oy, float s, int o, float p, float wa, float ws, float *out, int w, int h) { (void)seed;(void)ox;(void)oy;(void)s;(void)o;(void)p;(void)wa;(void)ws;(void)out;(void)w;(void)h; }
void RLPG_BiomeDefault(RLPG_BiomeTable *t) { (void)t; }
RLPG_Biome RLPG_BiomeAt(const RLPG_BiomeTable *t, float h, float te, float hu) { (void)t;(void)h;(void)te;(void)hu; return RLPG_BIOME_GRASS; }
void RLPG_BiomeField(const RLPG_BiomeTable *t, const float *he, const float *te, const float *hu, uint8_t *o, int w, int h) { (void)t;(void)he;(void)te;(void)hu;(void)o;(void)w;(void)h; }
int RLPG_DungeonGen(uint64_t seed, const RLPG_DungeonCfg *cfg, RLPG_Dungeon *out) { (void)seed;(void)cfg;(void)out; return 0; }
bool RLPG_DungeonConnected(const RLPG_Dungeon *d) { (void)d; return false; }
int RLPG_Populate(const RLPG_Dungeon *d, uint64_t seed, int c, int e, RLPG_Prop *out, int max) { (void)d;(void)seed;(void)c;(void)e;(void)out;(void)max; return 0; }
int RLPG_WfcRun(const RLPG_WfcTile *t, int n, int w, int h, uint64_t seed, uint8_t *out) { (void)t;(void)n;(void)w;(void)h;(void)seed;(void)out; return -1; }
void RLPG_CavesDefault(RLPG_CavesCfg *c) { (void)c; }
void RLPG_CavesGen(uint64_t seed, const RLPG_CavesCfg *cfg, uint8_t *out) { (void)seed;(void)cfg;(void)out; }
void RLPG_SeedEncode(uint64_t seed, char *out) { (void)seed;(void)out; }
int RLPG_SeedDecode(const char *code, uint64_t *out) { (void)code;(void)out; return -1; }
uint64_t RLPG_SeedFromText(const char *text) { (void)text; return 0; }

#endif /* RLPG_DISABLED */
