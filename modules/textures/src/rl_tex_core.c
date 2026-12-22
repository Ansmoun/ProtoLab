/* rltx_core.c — nucleo de Texturas/decals (5): entidades con transform,
 * picking, persistencia y compositor software de validacion.
 * Puro, determinista, sin malloc. Ver docs/MOTOR.md.
 */
#include "rltx.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef RLTX_DISABLED

#ifndef RLTX_PI
#define RLTX_PI 3.14159265358979f
#endif

#define RLTX_MAGIC   0x58544C52u   /* "RLTX" little-endian */
#define RLTX_VERSION 1u

static int rltx_quality = 3;
static int rltx_texCount = 0;
static int rltx_decalCount = 0;

typedef struct RLTX_Tex {
    int      used;
    int      w, h;
    uint8_t  px[RLTX_MAX_TEXSIZE * RLTX_MAX_TEXSIZE * 4];
} RLTX_Tex;

static RLTX_Tex  g_tex[RLTX_MAX_TEXTURES];
static RLTX_Decal g_decals[RLTX_MAX_DECALS];

#ifndef RLTX_MAX_ANIMS
#define RLTX_MAX_ANIMS 16
#endif
typedef struct RLTX_AnimS {
    int      used;
    int      playing;
    int      decalId;
    RLTX_Decal a, b;
    float    duration;
    int      ease;
    float    t;          /* fases acumuladas (ciclos completos) */
} RLTX_AnimS;
static RLTX_AnimS g_anims[RLTX_MAX_ANIMS];
static int rltx_animCount = 0;

/* ---------------- CRC32 (tabla menor, sin malloc) ------------------ */
static uint32_t rltx_crc32(const uint8_t *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(crc & 1)));
    }
    return ~crc;
}

/* ---------------- ciclo de vida ------------------------------------ */
int RLTX_Init(uint32_t seed) {
    (void)seed;
    rltx_quality = 3;
    rltx_texCount = 0;
    rltx_decalCount = 0;
    memset(g_tex, 0, sizeof(g_tex));
    memset(g_decals, 0, sizeof(g_decals));
    return 0;
}

void RLTX_Shutdown(void) {
    rltx_texCount = 0;
    rltx_decalCount = 0;
    memset(g_tex, 0, sizeof(g_tex));
    memset(g_decals, 0, sizeof(g_decals));
}

/* ---------------- texturas ----------------------------------------- */
int RLTX_AddTexture(const uint8_t *rgba, int w, int h) {
    if (!rgba || w <= 0 || h <= 0) return -1;
    if (w > RLTX_MAX_TEXSIZE || h > RLTX_MAX_TEXSIZE) return -1;
    if (rltx_texCount >= RLTX_MAX_TEXTURES) return -1;
    RLTX_Tex *t = &g_tex[rltx_texCount];
    t->used = 1;
    t->w = w;
    t->h = h;
    memcpy(t->px, rgba, (size_t)w * h * 4);
    return rltx_texCount++;
}

int RLTX_TextureCount(void) { return rltx_texCount; }

int RLTX_TextureSize(int texId, int *w, int *h) {
    if (texId < 0 || texId >= rltx_texCount) return -1;
    if (w) *w = g_tex[texId].w;
    if (h) *h = g_tex[texId].h;
    return 0;
}

const uint8_t *RLTX_TexturePixels(int texId) {
    if (texId < 0 || texId >= rltx_texCount) return 0;
    return g_tex[texId].px;
}

/* ---------------- decals ------------------------------------------- */
int RLTX_AddDecal(const RLTX_Decal *cfg) {
    if (!cfg || rltx_decalCount >= RLTX_MAX_DECALS) return -1;
    RLTX_Decal d = *cfg;
    if (d.texId >= rltx_texCount) return -1;
    if (d.w <= 0 || d.h <= 0) return -1;
    /* normalizacion suave: mantener en el lienzo, no rechazar */
    if (d.u < 0) d.u = 0;
    if (d.u > 1) d.u = 1;
    if (d.v < 0) d.v = 0;
    if (d.v > 1) d.v = 1;
    g_decals[rltx_decalCount] = d;
    return rltx_decalCount++;
}

int RLTX_DecalCount(void) { return rltx_decalCount; }

const RLTX_Decal *RLTX_GetDecal(int id) {
    if (id < 0 || id >= rltx_decalCount) return 0;
    return &g_decals[id];
}

void RLTX_SetDecal(int id, const RLTX_Decal *cfg) {
    if (id < 0 || id >= rltx_decalCount || !cfg) return;
    RLTX_Decal d = *cfg;
    if (d.texId >= rltx_texCount) return;
    if (d.w <= 0 || d.h <= 0) return;
    if (d.u < 0) d.u = 0;
    if (d.u > 1) d.u = 1;
    if (d.v < 0) d.v = 0;
    if (d.v > 1) d.v = 1;
    g_decals[id] = d;
}

void RLTX_RemoveDecal(int id) {
    if (id < 0 || id >= rltx_decalCount) return;
    g_decals[id] = g_decals[rltx_decalCount - 1];
    rltx_decalCount--;
}

/* ---------------- animacion por capas (v0.6) ----------------------- */
int RLTX_AddAnim(const RLTX_Anim *cfg) {
    if (!cfg || rltx_animCount >= RLTX_MAX_ANIMS) return -1;
    if (cfg->duration <= 0.0f) return -1;
    if (cfg->ease < RLTX_EASE_LINEAR || cfg->ease > RLTX_EASE_SMOOTH) return -1;
    RLTX_AnimS *s = &g_anims[rltx_animCount];
    s->used = 1;
    s->playing = cfg->playing ? 1 : 0;
    s->decalId = cfg->decalId;
    s->a = cfg->a;
    s->b = cfg->b;
    s->duration = cfg->duration;
    s->ease = (int)cfg->ease;
    s->t = 0.0f;
    return rltx_animCount++;
}

void RLTX_SetAnim(int id, const RLTX_Anim *cfg) {
    if (id < 0 || id >= rltx_animCount || !cfg) return;
    if (cfg->duration <= 0.0f) return;
    if (cfg->ease < RLTX_EASE_LINEAR || cfg->ease > RLTX_EASE_SMOOTH) return;
    RLTX_AnimS *s = &g_anims[id];
    s->playing = cfg->playing ? 1 : 0;
    s->decalId = cfg->decalId;
    s->a = cfg->a;
    s->b = cfg->b;
    s->duration = cfg->duration;
    s->ease = (int)cfg->ease;
    s->t = 0.0f;
}

void RLTX_RemoveAnim(int id) {
    if (id < 0 || id >= rltx_animCount) return;
    g_anims[id] = g_anims[rltx_animCount - 1];
    memset(&g_anims[rltx_animCount - 1], 0, sizeof(RLTX_AnimS));
    rltx_animCount--;
}

int RLTX_AnimCount(void) { return rltx_animCount; }

void RLTX_AnimTick(float dt) {
    if (dt <= 0) return;
    for (int i = 0; i < rltx_animCount; i++) {
        RLTX_AnimS *s = &g_anims[i];
        if (!s->used || !s->playing) continue;
        if (s->decalId < 0 || s->decalId >= rltx_decalCount) continue;
        /* reloj propio: fase ping-pong en [0,1] */
        s->t += dt / s->duration;
        float x = s->t - floorf(s->t);
        float tri = (x < 0.5f) ? x * 2.0f : 2.0f - x * 2.0f;
        float p = (s->ease == RLTX_EASE_SMOOTH)
                ? tri * tri * (3.0f - 2.0f * tri) : tri;
        RLTX_Decal d = s->a;
        d.u      = s->a.u      + (s->b.u      - s->a.u)      * p;
        d.v      = s->a.v      + (s->b.v      - s->a.v)      * p;
        d.w      = s->a.w      + (s->b.w      - s->a.w)      * p;
        d.h      = s->a.h      + (s->b.h      - s->a.h)      * p;
        d.rotDeg = s->a.rotDeg + (s->b.rotDeg - s->a.rotDeg) * p;
        RLTX_SetDecal(s->decalId, &d);
    }
}

/* ---------------- atlas dinamico (v0.7) ----------------------------- */
static uint8_t g_atlas[RLTX_ATLAS_SIZE * RLTX_ATLAS_SIZE * 4];
static int rltx_atlasReady = 0;
static struct { int x, y, w, h; } rltx_atlasReg[RLTX_MAX_TEXTURES];

int RLTX_AtlasBuild(void) {
    if (rltx_texCount <= 0) { rltx_atlasReady = 0; return -1; }
    memset(g_atlas, 0, sizeof(g_atlas));
    memset(rltx_atlasReg, 0, sizeof(rltx_atlasReg));
    int cx = 0, cy = 0, shelfH = 0;
    for (int i = 0; i < rltx_texCount; i++) {
        int tw = g_tex[i].w, th = g_tex[i].h;
        if (cx + tw > RLTX_ATLAS_SIZE) {       /* shelf nueva */
            cx = 0;
            cy += shelfH;
            shelfH = 0;
        }
        if (cy + th > RLTX_ATLAS_SIZE) { rltx_atlasReady = 0; return -1; }
        for (int j = 0; j < th; j++)
            memcpy(&g_atlas[(((size_t)(cy + j) * RLTX_ATLAS_SIZE) + cx) * 4],
                   &g_tex[i].px[((size_t)j * tw) * 4],
                   (size_t)tw * 4);
        rltx_atlasReg[i].x = cx;
        rltx_atlasReg[i].y = cy;
        rltx_atlasReg[i].w = tw;
        rltx_atlasReg[i].h = th;
        cx += tw;
        if (th > shelfH) shelfH = th;          /* altura de la shelf */
    }
    rltx_atlasReady = 1;
    return 0;
}

const uint8_t *RLTX_AtlasPixels(void) {
    return rltx_atlasReady ? g_atlas : 0;
}

int RLTX_AtlasSize(void) { return RLTX_ATLAS_SIZE; }

int RLTX_AtlasRegion(int texId, float *u0, float *v0,
                     float *w, float *h) {
    if (!rltx_atlasReady || texId < 0 || texId >= rltx_texCount) return -1;
    const float S = (float)RLTX_ATLAS_SIZE;
    if (u0) *u0 = (float)rltx_atlasReg[texId].x / S;
    if (v0) *v0 = (float)rltx_atlasReg[texId].y / S;
    if (w)  *w  = (float)rltx_atlasReg[texId].w / S;
    if (h)  *h  = (float)rltx_atlasReg[texId].h / S;
    return 0;
}

/* ---------------- interaccion: picking ------------------------------ */
/* punto UV -> espacio local del decal (rectangulo unitario rotado) */
static bool rltx_hit(const RLTX_Decal *d, float u, float v) {
    float du = u - d->u, dv = v - d->v;
    float rad = -d->rotDeg * (RLTX_PI / 180.0f);
    float c = cosf(rad), s = sinf(rad);
    float lu =  du * c - dv * s;
    float lv =  du * s + dv * c;
    return fabsf(lu) <= d->w * 0.5f && fabsf(lv) <= d->h * 0.5f;
}

int RLTX_Pick(float u, float v) {
    int best = -1;
    int bestLayer = -1;
    for (int i = 0; i < rltx_decalCount; i++) {
        const RLTX_Decal *d = &g_decals[i];
        if (!d->visible || !rltx_hit(d, u, v)) continue;
        if (d->layer >= bestLayer) { bestLayer = d->layer; best = i; }
    }
    return best;
}

/* ---------------- persistencia -------------------------------------- */
#include <stdint.h>
static bool rltx_write(FILE *f, const void *p, size_t n) {
    return fwrite(p, 1, n, f) == n;
}
static bool rltx_read(FILE *f, void *p, size_t n) {
    return fread(p, 1, n, f) == n;
}

int RLTX_Save(const char *path) {
    if (!path) return -1;
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    uint8_t buf[16];
    uint32_t magic = RLTX_MAGIC, ver = RLTX_VERSION;
    uint32_t nt = (uint32_t)rltx_texCount, nd = (uint32_t)rltx_decalCount;
    bool ok = rltx_write(f, &magic, 4) && rltx_write(f, &ver, 4)
           && rltx_write(f, &nt, 4);
    for (int i = 0; ok && i < rltx_texCount; i++) {
        uint32_t w = (uint32_t)g_tex[i].w, h = (uint32_t)g_tex[i].h;
        ok = rltx_write(f, &w, 4) && rltx_write(f, &h, 4)
           && rltx_write(f, g_tex[i].px, (size_t)w * h * 4);
    }
    ok = ok && rltx_write(f, &nd, 4);
    for (int i = 0; ok && i < rltx_decalCount; i++) {
        const RLTX_Decal *d = &g_decals[i];
        memset(buf, 0, sizeof(buf));
        int32_t tex = d->texId, layer = d->layer, blend = (int32_t)d->blend;
        int32_t vis = d->visible ? 1 : 0;
        ok = rltx_write(f, &tex, 4) && rltx_write(f, &d->u, 4)
           && rltx_write(f, &d->v, 4) && rltx_write(f, &d->w, 4)
           && rltx_write(f, &d->h, 4) && rltx_write(f, &d->rotDeg, 4)
           && rltx_write(f, &layer, 4) && rltx_write(f, &blend, 4)
           && rltx_write(f, &vis, 4);
    }
    if (ok) {
        /* CRC sobre todo lo escrito: releer es caro; CRC del estado vivo */
        uint32_t crc = rltx_crc32((const uint8_t *)g_decals,
                                  sizeof(RLTX_Decal) * (size_t)rltx_decalCount);
        ok = rltx_write(f, &crc, 4);
    }
    fclose(f);
    return ok ? 0 : -1;
}

int RLTX_Load(const char *path) {
    if (!path) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    uint32_t magic = 0, ver = 0, nt = 0, nd = 0;
    bool ok = rltx_read(f, &magic, 4) && rltx_read(f, &ver, 4);
    if (!ok || magic != RLTX_MAGIC || ver != RLTX_VERSION) { fclose(f); return -2; }
    ok = rltx_read(f, &nt, 4);
    if (!ok || nt > RLTX_MAX_TEXTURES) { fclose(f); return -2; }
    rltx_texCount = 0;
    memset(g_tex, 0, sizeof(g_tex));
    for (uint32_t i = 0; ok && i < nt; i++) {
        uint32_t w = 0, h = 0;
        ok = rltx_read(f, &w, 4) && rltx_read(f, &h, 4);
        if (ok && (w == 0 || h == 0 || w > RLTX_MAX_TEXSIZE || h > RLTX_MAX_TEXSIZE)) {
            ok = false;
            break;
        }
        ok = rltx_read(f, g_tex[rltx_texCount].px, (size_t)w * h * 4);
        if (ok) { g_tex[rltx_texCount].w = (int)w; g_tex[rltx_texCount].h = (int)h; rltx_texCount++; }
    }
    ok = ok && rltx_read(f, &nd, 4);
    if (!ok || nd > RLTX_MAX_DECALS) { fclose(f); return -2; }
    rltx_decalCount = 0;
    memset(g_decals, 0, sizeof(g_decals));
    for (uint32_t i = 0; ok && i < nd; i++) {
        RLTX_Decal *d = &g_decals[rltx_decalCount];
        int32_t tex, layer, blend, vis;
        ok = rltx_read(f, &tex, 4) && rltx_read(f, &d->u, 4)
           && rltx_read(f, &d->v, 4) && rltx_read(f, &d->w, 4)
           && rltx_read(f, &d->h, 4) && rltx_read(f, &d->rotDeg, 4)
           && rltx_read(f, &layer, 4) && rltx_read(f, &blend, 4)
           && rltx_read(f, &vis, 4);
        if (!ok) break;
        if (tex < -1 || tex >= (int32_t)rltx_texCount || blend < 0 || blend > 2) {
            ok = false;
            break;
        }
        d->texId = tex; d->layer = layer; d->blend = (RLTX_Blend)blend;
        d->visible = vis != 0;
        rltx_decalCount++;
    }
    if (ok) {
        uint32_t crcFile = 0;
        ok = rltx_read(f, &crcFile, 4);
        if (ok) {
            uint32_t crc = rltx_crc32((const uint8_t *)g_decals,
                                      sizeof(RLTX_Decal) * (size_t)rltx_decalCount);
            if (crc != crcFile) ok = false;
        }
    }
    fclose(f);
    if (!ok) { rltx_decalCount = 0; return -2; }
    return 0;
}

/* ---------------- compositor software (validacion) ------------------ */
void RLTX_SetQuality(int q) {
    if (q < 0) q = 0;
    if (q > 3) q = 3;
    rltx_quality = q;
}

static inline unsigned rltx_clamp255(int v) {
    return (unsigned)(v < 0 ? 0 : (v > 255 ? 255 : v));
}

/* Compositor por scanline afin (la epoca: PSX/N64 mapean texturas asi).
 * Cada decal es un quad rotado: por linea de canvas se intersecta el
 * quad (4 aristas), se interpolan las coordenadas de textura de extremo
 * a extremo y se pinta el tramo — sin rechazar muestras. */
void RLTX_Compose(uint8_t *canvas, int w, int h) {
    if (!canvas || w <= 0 || h <= 0) return;
    int step = (rltx_quality >= 2) ? 1 : (rltx_quality == 1 ? 2 : 4);
    for (int i = 0; i < rltx_decalCount; i++) {
        const RLTX_Decal *d = &g_decals[i];
        if (!d->visible || d->texId < 0 || d->texId >= rltx_texCount) continue;
        const RLTX_Tex *t = &g_tex[d->texId];

        /* 4 esquinas locales (UV, centro=0) -> canvas (pixeles) */
        float rad = d->rotDeg * (RLTX_PI / 180.0f);
        float cR = cosf(rad), sR = sinf(rad);
        float hw = d->w * 0.5f, hh = d->h * 0.5f;
        float lx[4] = { -hw,  hw,  hw, -hw };
        float ly[4] = { -hh, -hh,  hh,  hh };
        float px[4], py[4], lvx[4], lvy[4];
        float ymin = 1e9f, ymax = -1e9f;
        for (int k = 0; k < 4; k++) {
            float ru = lx[k] * cR - ly[k] * sR;
            float rv = lx[k] * sR + ly[k] * cR;
            px[k] = (d->u + ru) * w;
            py[k] = (d->v + rv) * h;
            lvx[k] = lx[k];
            lvy[k] = ly[k];
            if (py[k] < ymin) ymin = py[k];
            if (py[k] > ymax) ymax = py[k];
        }
        int y0 = (int)(ymin - 0.5f);
        int y1 = (int)(ymax + 0.5f) + 1;
        if (!d->wrap) { if (y0 < 0) y0 = 0; if (y1 > h) y1 = h; }

        for (int y = y0; y < y1; y += step) {
            int yr = y;
            if (d->wrap) { yr %= h; if (yr < 0) yr += h; }
            float yc = y + 0.5f;
            float xe[2], ux[2], vx[2];
            int n = 0;
            for (int e = 0; e < 4 && n < 2; e++) {
                int a = e, b = (e + 1) & 3;
                float ay = py[a], by = py[b];
                if ((ay <= yc && by > yc) || (by <= yc && ay > yc)) {
                    float tt = (yc - ay) / (by - ay);
                    xe[n] = px[a] + tt * (px[b] - px[a]);
                    ux[n] = lvx[a] + tt * (lvx[b] - lvx[a]);
                    vx[n] = lvy[a] + tt * (lvy[b] - lvy[a]);
                    n++;
                }
            }
            if (n < 2) continue;
            if (xe[0] > xe[1]) {
                float tmp;
                tmp = xe[0]; xe[0] = xe[1]; xe[1] = tmp;
                tmp = ux[0]; ux[0] = ux[1]; ux[1] = tmp;
                tmp = vx[0]; vx[0] = vx[1]; vx[1] = tmp;
            }
            int x0 = (int)(xe[0] + 0.5f);
            int x1 = (int)(xe[1] - 0.5f);
            if (d->wrap) {
                if (x1 - x0 >= w) { x0 = 0; x1 = w - 1; }  /* span gigante */
            } else {
                if (x0 < 0) x0 = 0;
                if (x1 >= w) x1 = w - 1;
            }
            if (x0 > x1) continue;
            if (x1 < x0) continue;
            float span = xe[1] - xe[0];
            float du = span > 1e-6f ? (ux[1] - ux[0]) / span : 0.0f;
            float dv = span > 1e-6f ? (vx[1] - vx[0]) / span : 0.0f;
            float lu = ux[0] + ((float)x0 + 0.5f - xe[0]) * du;
            float lvv = vx[0] + ((float)x0 + 0.5f - xe[0]) * dv;
            uint8_t *row = &canvas[(size_t)yr * w * 4];
            float invWd = 1.0f / d->w, invHd = 1.0f / d->h;
            for (int x = x0; x <= x1; x += step) {
                int xc = x;
                if (d->wrap) { xc %= w; if (xc < 0) xc += w; }
                int tx = (int)((lu * invWd + 0.5f) * t->w);
                int ty = (int)((lvv * invHd + 0.5f) * t->h);
                lu += du * step;
                lvv += dv * step;
                if (tx < 0) tx = 0; else if (tx >= t->w) tx = t->w - 1;
                if (ty < 0) ty = 0; else if (ty >= t->h) ty = t->h - 1;
                const uint8_t *sp = &t->px[((size_t)ty * t->w + tx) * 4];
                uint8_t *dp = &row[(size_t)xc * 4];
                int alpha = sp[3];
                if (alpha == 0) continue;
                if (d->blend == RLTX_BLEND_ALPHA) {
                    if (alpha == 255) {
                        dp[0] = sp[0]; dp[1] = sp[1]; dp[2] = sp[2];
                    } else {
                        float a = alpha / 255.0f;
                        dp[0] = (uint8_t)rltx_clamp255((int)(sp[0]*a + dp[0]*(1-a)));
                        dp[1] = (uint8_t)rltx_clamp255((int)(sp[1]*a + dp[1]*(1-a)));
                        dp[2] = (uint8_t)rltx_clamp255((int)(sp[2]*a + dp[2]*(1-a)));
                    }
                } else if (d->blend == RLTX_BLEND_ADD) {
                    float a = alpha / 255.0f;
                    dp[0] = (uint8_t)rltx_clamp255(dp[0] + (int)(sp[0]*a));
                    dp[1] = (uint8_t)rltx_clamp255(dp[1] + (int)(sp[1]*a));
                    dp[2] = (uint8_t)rltx_clamp255(dp[2] + (int)(sp[2]*a));
                } else {
                    float a = alpha / 255.0f;
                    dp[0] = (uint8_t)rltx_clamp255((int)(dp[0]*(1-a) + dp[0]*(sp[0]/255.0f)*a));
                    dp[1] = (uint8_t)rltx_clamp255((int)(dp[1]*(1-a) + dp[1]*(sp[1]/255.0f)*a));
                    dp[2] = (uint8_t)rltx_clamp255((int)(dp[2]*(1-a) + dp[2]*(sp[2]/255.0f)*a));
                }
            }
        }
    }
}

/* ---------------- streaming de atlas (R8, v0.9.0) ------------------- */

void RLTX_StreamInit(RLTX_Stream *s)
{
    if (!s) return;
    memset(s, 0, sizeof *s);
    s->pagePx = RLTX_STREAM_PAGE;
    s->grid   = RLTX_STREAM_GRID;
    s->maxEvict = 2;
    for (int i = 0; i < RLTX_STREAM_PAGES; i++) s->owner[i] = -1;
}

void RLTX_StreamBudget(RLTX_Stream *s, int maxEvict)
{
    if (!s || maxEvict < 1) return;
    s->maxEvict = maxEvict;
}

static int rltx_stream_find_owner(const RLTX_Stream *s, int32_t user)
{
    for (int i = 0; i < RLTX_STREAM_PAGES; i++)
        if (s->owner[i] == user) return i;
    return -1;
}

static int rltx_stream_find_lru(const RLTX_Stream *s)
{
    int best = 0;
    for (int i = 1; i < RLTX_STREAM_PAGES; i++)
        if (s->lastUse[i] < s->lastUse[best]) best = i;   /* empate: gana el menor */
    return best;
}

int RLTX_StreamAcquire(RLTX_Stream *s, int32_t user, int *pageOut)
{
    if (!s) return -1;
    /* hit: el dueno ya tiene pagina */
    int p = rltx_stream_find_owner(s, user);
    if (p >= 0) {
        s->lastUse[p] = s->frame;
        if (pageOut) *pageOut = p;
        return 0;
    }
    /* libre mas baja (determinista) */
    for (int i = 0; i < RLTX_STREAM_PAGES; i++) {
        if (s->owner[i] < 0) {
            s->owner[i] = user;
            s->lastUse[i] = s->frame;
            if (pageOut) *pageOut = i;
            return 0;
        }
    }
    /* eviccion LRU con presupuesto por frame */
    if (s->evictedLast >= s->maxEvict) { s->refusedLast++; return -1; }
    p = rltx_stream_find_lru(s);
    s->owner[p] = user;
    s->lastUse[p] = s->frame;
    s->evictions++;
    s->evictedLast++;
    if (pageOut) *pageOut = p;
    return 0;
}

void RLTX_StreamTouch(RLTX_Stream *s, int page)
{
    if (!s || page < 0 || page >= RLTX_STREAM_PAGES) return;
    s->lastUse[page] = s->frame;
}

void RLTX_StreamRelease(RLTX_Stream *s, int page)
{
    if (!s || page < 0 || page >= RLTX_STREAM_PAGES) return;
    s->owner[page] = -1;
}

void RLTX_StreamFrame(RLTX_Stream *s)
{
    if (!s) return;
    s->frame++;
    s->evictedLast = 0;
    s->refusedLast = 0;
}

int RLTX_StreamRegion(const RLTX_Stream *s, int page, int *x, int *y)
{
    if (!s || page < 0 || page >= RLTX_STREAM_PAGES) return -1;
    if (x) *x = (page % s->grid) * s->pagePx;
    if (y) *y = (page / s->grid) * s->pagePx;
    return 0;
}

int RLTX_StreamOwner(const RLTX_Stream *s, int page)
{
    if (!s || page < 0 || page >= RLTX_STREAM_PAGES) return -1;
    return s->owner[page];
}

int RLTX_StreamFree(const RLTX_Stream *s)
{
    if (!s) return 0;
    int n = 0;
    for (int i = 0; i < RLTX_STREAM_PAGES; i++)
        if (s->owner[i] < 0) n++;
    return n;
}

#else /* RLTX_DISABLED: stubs vacios */

int      RLTX_Init(uint32_t seed) { (void)seed; return 0; }
void     RLTX_Shutdown(void) {}
int      RLTX_AddTexture(const uint8_t *rgba, int w, int h) { (void)rgba;(void)w;(void)h; return -1; }
int      RLTX_TextureCount(void) { return 0; }
int      RLTX_TextureSize(int texId, int *w, int *h) { (void)texId;(void)w;(void)h; return -1; }
const uint8_t *RLTX_TexturePixels(int texId) { (void)texId; return 0; }
int      RLTX_AddDecal(const RLTX_Decal *cfg) { (void)cfg; return -1; }
int      RLTX_DecalCount(void) { return 0; }
const RLTX_Decal *RLTX_GetDecal(int id) { (void)id; return 0; }
void     RLTX_SetDecal(int id, const RLTX_Decal *cfg) { (void)id;(void)cfg; }
void     RLTX_RemoveDecal(int id) { (void)id; }
int      RLTX_Pick(float u, float v) { (void)u;(void)v; return -1; }
int      RLTX_Save(const char *path) { (void)path; return -1; }
int      RLTX_Load(const char *path) { (void)path; return -1; }
void     RLTX_Compose(uint8_t *canvas, int w, int h) { (void)canvas;(void)w;(void)h; }
void     RLTX_SetQuality(int q) { (void)q; }
int      RLTX_AtlasBuild(void) { return -1; }
const uint8_t *RLTX_AtlasPixels(void) { return 0; }
int      RLTX_AtlasSize(void) { return 0; }
int      RLTX_AtlasRegion(int id, float *a, float *b, float *c, float *d) { (void)id;(void)a;(void)b;(void)c;(void)d; return -1; }
int      RLTX_AddAnim(const RLTX_Anim *c) { (void)c; return -1; }
void     RLTX_SetAnim(int id, const RLTX_Anim *c) { (void)id;(void)c; }
void     RLTX_RemoveAnim(int id) { (void)id; }
int      RLTX_AnimCount(void) { return 0; }
void     RLTX_AnimTick(float dt) { (void)dt; }

void     RLTX_StreamInit(RLTX_Stream *s) { (void)s; }
int      RLTX_StreamAcquire(RLTX_Stream *s, int32_t u, int *p) { (void)s;(void)u;(void)p; return -1; }
void     RLTX_StreamTouch(RLTX_Stream *s, int p) { (void)s;(void)p; }
void     RLTX_StreamRelease(RLTX_Stream *s, int p) { (void)s;(void)p; }
void     RLTX_StreamFrame(RLTX_Stream *s) { (void)s; }
void     RLTX_StreamBudget(RLTX_Stream *s, int m) { (void)s;(void)m; }
int      RLTX_StreamRegion(const RLTX_Stream *s, int p, int *x, int *y) { (void)s;(void)p;(void)x;(void)y; return -1; }
int      RLTX_StreamOwner(const RLTX_Stream *s, int p) { (void)s;(void)p; return -1; }
int      RLTX_StreamFree(const RLTX_Stream *s) { (void)s; return RLTX_STREAM_PAGES; }

#endif /* RLTX_DISABLED */
