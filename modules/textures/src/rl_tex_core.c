/* rl_tex_core.c — nucleo de Texturas/decals (5): entidades con transform,
 * picking, persistencia y compositor software de validacion.
 * Puro, determinista, sin malloc. Ver docs/ENGINE.md.
 */
#include "rl_tex.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef RL_TEX_DISABLED

#ifndef RL_TEX_PI
#define RL_TEX_PI 3.14159265358979f
#endif

#define RL_TEX_MAGIC   0x58544C52u   /* "RL_TEX" little-endian */
#define RL_TEX_VERSION 1u

static int rl_tex_quality = 3;
static int rl_tex_texCount = 0;
static int rl_tex_decalCount = 0;

typedef struct RL_TEX_Tex {
    int      used;
    int      w, h;
    uint8_t  px[RL_TEX_MAX_TEXSIZE * RL_TEX_MAX_TEXSIZE * 4];
} RL_TEX_Tex;

static RL_TEX_Tex  g_tex[RL_TEX_MAX_TEXTURES];
static RL_TEX_Decal g_decals[RL_TEX_MAX_DECALS];

#ifndef RL_TEX_MAX_ANIMS
#define RL_TEX_MAX_ANIMS 16
#endif
typedef struct RL_TEX_AnimS {
    int      used;
    int      playing;
    int      decalId;
    RL_TEX_Decal a, b;
    float    duration;
    int      ease;
    float    t;          /* fases acumuladas (ciclos completos) */
} RL_TEX_AnimS;
static RL_TEX_AnimS g_anims[RL_TEX_MAX_ANIMS];
static int rl_tex_animCount = 0;

/* ---------------- CRC32 (tabla menor, sin malloc) ------------------ */
static uint32_t rl_tex_crc32(const uint8_t *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(crc & 1)));
    }
    return ~crc;
}

/* ---------------- ciclo de vida ------------------------------------ */
int RL_TEX_Init(uint32_t seed) {
    (void)seed;
    rl_tex_quality = 3;
    rl_tex_texCount = 0;
    rl_tex_decalCount = 0;
    memset(g_tex, 0, sizeof(g_tex));
    memset(g_decals, 0, sizeof(g_decals));
    return 0;
}

void RL_TEX_Shutdown(void) {
    rl_tex_texCount = 0;
    rl_tex_decalCount = 0;
    memset(g_tex, 0, sizeof(g_tex));
    memset(g_decals, 0, sizeof(g_decals));
}

/* ---------------- textures ----------------------------------------- */
int RL_TEX_AddTexture(const uint8_t *rgba, int w, int h) {
    if (!rgba || w <= 0 || h <= 0) return -1;
    if (w > RL_TEX_MAX_TEXSIZE || h > RL_TEX_MAX_TEXSIZE) return -1;
    if (rl_tex_texCount >= RL_TEX_MAX_TEXTURES) return -1;
    RL_TEX_Tex *t = &g_tex[rl_tex_texCount];
    t->used = 1;
    t->w = w;
    t->h = h;
    memcpy(t->px, rgba, (size_t)w * h * 4);
    return rl_tex_texCount++;
}

int RL_TEX_TextureCount(void) { return rl_tex_texCount; }

int RL_TEX_TextureSize(int texId, int *w, int *h) {
    if (texId < 0 || texId >= rl_tex_texCount) return -1;
    if (w) *w = g_tex[texId].w;
    if (h) *h = g_tex[texId].h;
    return 0;
}

const uint8_t *RL_TEX_TexturePixels(int texId) {
    if (texId < 0 || texId >= rl_tex_texCount) return 0;
    return g_tex[texId].px;
}

/* ---------------- decals ------------------------------------------- */
int RL_TEX_AddDecal(const RL_TEX_Decal *cfg) {
    if (!cfg || rl_tex_decalCount >= RL_TEX_MAX_DECALS) return -1;
    RL_TEX_Decal d = *cfg;
    if (d.texId >= rl_tex_texCount) return -1;
    if (d.w <= 0 || d.h <= 0) return -1;
    /* normalizacion suave: mantener en el lienzo, no rechazar */
    if (d.u < 0) d.u = 0;
    if (d.u > 1) d.u = 1;
    if (d.v < 0) d.v = 0;
    if (d.v > 1) d.v = 1;
    g_decals[rl_tex_decalCount] = d;
    return rl_tex_decalCount++;
}

int RL_TEX_DecalCount(void) { return rl_tex_decalCount; }

const RL_TEX_Decal *RL_TEX_GetDecal(int id) {
    if (id < 0 || id >= rl_tex_decalCount) return 0;
    return &g_decals[id];
}

void RL_TEX_SetDecal(int id, const RL_TEX_Decal *cfg) {
    if (id < 0 || id >= rl_tex_decalCount || !cfg) return;
    RL_TEX_Decal d = *cfg;
    if (d.texId >= rl_tex_texCount) return;
    if (d.w <= 0 || d.h <= 0) return;
    if (d.u < 0) d.u = 0;
    if (d.u > 1) d.u = 1;
    if (d.v < 0) d.v = 0;
    if (d.v > 1) d.v = 1;
    g_decals[id] = d;
}

void RL_TEX_RemoveDecal(int id) {
    if (id < 0 || id >= rl_tex_decalCount) return;
    g_decals[id] = g_decals[rl_tex_decalCount - 1];
    rl_tex_decalCount--;
}

/* ---------------- animacion por capas (v0.6) ----------------------- */
int RL_TEX_AddAnim(const RL_TEX_Anim *cfg) {
    if (!cfg || rl_tex_animCount >= RL_TEX_MAX_ANIMS) return -1;
    if (cfg->duration <= 0.0f) return -1;
    if (cfg->ease < RL_TEX_EASE_LINEAR || cfg->ease > RL_TEX_EASE_SMOOTH) return -1;
    RL_TEX_AnimS *s = &g_anims[rl_tex_animCount];
    s->used = 1;
    s->playing = cfg->playing ? 1 : 0;
    s->decalId = cfg->decalId;
    s->a = cfg->a;
    s->b = cfg->b;
    s->duration = cfg->duration;
    s->ease = (int)cfg->ease;
    s->t = 0.0f;
    return rl_tex_animCount++;
}

void RL_TEX_SetAnim(int id, const RL_TEX_Anim *cfg) {
    if (id < 0 || id >= rl_tex_animCount || !cfg) return;
    if (cfg->duration <= 0.0f) return;
    if (cfg->ease < RL_TEX_EASE_LINEAR || cfg->ease > RL_TEX_EASE_SMOOTH) return;
    RL_TEX_AnimS *s = &g_anims[id];
    s->playing = cfg->playing ? 1 : 0;
    s->decalId = cfg->decalId;
    s->a = cfg->a;
    s->b = cfg->b;
    s->duration = cfg->duration;
    s->ease = (int)cfg->ease;
    s->t = 0.0f;
}

void RL_TEX_RemoveAnim(int id) {
    if (id < 0 || id >= rl_tex_animCount) return;
    g_anims[id] = g_anims[rl_tex_animCount - 1];
    memset(&g_anims[rl_tex_animCount - 1], 0, sizeof(RL_TEX_AnimS));
    rl_tex_animCount--;
}

int RL_TEX_AnimCount(void) { return rl_tex_animCount; }

void RL_TEX_AnimTick(float dt) {
    if (dt <= 0) return;
    for (int i = 0; i < rl_tex_animCount; i++) {
        RL_TEX_AnimS *s = &g_anims[i];
        if (!s->used || !s->playing) continue;
        if (s->decalId < 0 || s->decalId >= rl_tex_decalCount) continue;
        /* reloj propio: fase ping-pong en [0,1] */
        s->t += dt / s->duration;
        float x = s->t - floorf(s->t);
        float tri = (x < 0.5f) ? x * 2.0f : 2.0f - x * 2.0f;
        float p = (s->ease == RL_TEX_EASE_SMOOTH)
                ? tri * tri * (3.0f - 2.0f * tri) : tri;
        RL_TEX_Decal d = s->a;
        d.u      = s->a.u      + (s->b.u      - s->a.u)      * p;
        d.v      = s->a.v      + (s->b.v      - s->a.v)      * p;
        d.w      = s->a.w      + (s->b.w      - s->a.w)      * p;
        d.h      = s->a.h      + (s->b.h      - s->a.h)      * p;
        d.rotDeg = s->a.rotDeg + (s->b.rotDeg - s->a.rotDeg) * p;
        RL_TEX_SetDecal(s->decalId, &d);
    }
}

/* ---------------- atlas dinamico (v0.7) ----------------------------- */
static uint8_t g_atlas[RL_TEX_ATLAS_SIZE * RL_TEX_ATLAS_SIZE * 4];
static int rl_tex_atlasReady = 0;
static struct { int x, y, w, h; } rl_tex_atlasReg[RL_TEX_MAX_TEXTURES];

int RL_TEX_AtlasBuild(void) {
    if (rl_tex_texCount <= 0) { rl_tex_atlasReady = 0; return -1; }
    memset(g_atlas, 0, sizeof(g_atlas));
    memset(rl_tex_atlasReg, 0, sizeof(rl_tex_atlasReg));
    int cx = 0, cy = 0, shelfH = 0;
    for (int i = 0; i < rl_tex_texCount; i++) {
        int tw = g_tex[i].w, th = g_tex[i].h;
        if (cx + tw > RL_TEX_ATLAS_SIZE) {       /* shelf nueva */
            cx = 0;
            cy += shelfH;
            shelfH = 0;
        }
        if (cy + th > RL_TEX_ATLAS_SIZE) { rl_tex_atlasReady = 0; return -1; }
        for (int j = 0; j < th; j++)
            memcpy(&g_atlas[(((size_t)(cy + j) * RL_TEX_ATLAS_SIZE) + cx) * 4],
                   &g_tex[i].px[((size_t)j * tw) * 4],
                   (size_t)tw * 4);
        rl_tex_atlasReg[i].x = cx;
        rl_tex_atlasReg[i].y = cy;
        rl_tex_atlasReg[i].w = tw;
        rl_tex_atlasReg[i].h = th;
        cx += tw;
        if (th > shelfH) shelfH = th;          /* altura de la shelf */
    }
    rl_tex_atlasReady = 1;
    return 0;
}

const uint8_t *RL_TEX_AtlasPixels(void) {
    return rl_tex_atlasReady ? g_atlas : 0;
}

int RL_TEX_AtlasSize(void) { return RL_TEX_ATLAS_SIZE; }

int RL_TEX_AtlasRegion(int texId, float *u0, float *v0,
                     float *w, float *h) {
    if (!rl_tex_atlasReady || texId < 0 || texId >= rl_tex_texCount) return -1;
    const float S = (float)RL_TEX_ATLAS_SIZE;
    if (u0) *u0 = (float)rl_tex_atlasReg[texId].x / S;
    if (v0) *v0 = (float)rl_tex_atlasReg[texId].y / S;
    if (w)  *w  = (float)rl_tex_atlasReg[texId].w / S;
    if (h)  *h  = (float)rl_tex_atlasReg[texId].h / S;
    return 0;
}

/* ---------------- interaccion: picking ------------------------------ */
/* punto UV -> espacio local del decal (rectangulo unitario rotado) */
static bool rl_tex_hit(const RL_TEX_Decal *d, float u, float v) {
    float du = u - d->u, dv = v - d->v;
    float rad = -d->rotDeg * (RL_TEX_PI / 180.0f);
    float c = cosf(rad), s = sinf(rad);
    float lu =  du * c - dv * s;
    float lv =  du * s + dv * c;
    return fabsf(lu) <= d->w * 0.5f && fabsf(lv) <= d->h * 0.5f;
}

int RL_TEX_Pick(float u, float v) {
    int best = -1;
    int bestLayer = -1;
    for (int i = 0; i < rl_tex_decalCount; i++) {
        const RL_TEX_Decal *d = &g_decals[i];
        if (!d->visible || !rl_tex_hit(d, u, v)) continue;
        if (d->layer >= bestLayer) { bestLayer = d->layer; best = i; }
    }
    return best;
}

/* ---------------- persistencia -------------------------------------- */
#include <stdint.h>
static bool rl_tex_write(FILE *f, const void *p, size_t n) {
    return fwrite(p, 1, n, f) == n;
}
static bool rl_tex_read(FILE *f, void *p, size_t n) {
    return fread(p, 1, n, f) == n;
}

int RL_TEX_Save(const char *path) {
    if (!path) return -1;
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    uint8_t buf[16];
    uint32_t magic = RL_TEX_MAGIC, ver = RL_TEX_VERSION;
    uint32_t nt = (uint32_t)rl_tex_texCount, nd = (uint32_t)rl_tex_decalCount;
    bool ok = rl_tex_write(f, &magic, 4) && rl_tex_write(f, &ver, 4)
           && rl_tex_write(f, &nt, 4);
    for (int i = 0; ok && i < rl_tex_texCount; i++) {
        uint32_t w = (uint32_t)g_tex[i].w, h = (uint32_t)g_tex[i].h;
        ok = rl_tex_write(f, &w, 4) && rl_tex_write(f, &h, 4)
           && rl_tex_write(f, g_tex[i].px, (size_t)w * h * 4);
    }
    ok = ok && rl_tex_write(f, &nd, 4);
    for (int i = 0; ok && i < rl_tex_decalCount; i++) {
        const RL_TEX_Decal *d = &g_decals[i];
        memset(buf, 0, sizeof(buf));
        int32_t tex = d->texId, layer = d->layer, blend = (int32_t)d->blend;
        int32_t vis = d->visible ? 1 : 0;
        ok = rl_tex_write(f, &tex, 4) && rl_tex_write(f, &d->u, 4)
           && rl_tex_write(f, &d->v, 4) && rl_tex_write(f, &d->w, 4)
           && rl_tex_write(f, &d->h, 4) && rl_tex_write(f, &d->rotDeg, 4)
           && rl_tex_write(f, &layer, 4) && rl_tex_write(f, &blend, 4)
           && rl_tex_write(f, &vis, 4);
    }
    if (ok) {
        /* CRC sobre todo lo escrito: releer es caro; CRC del estado vivo */
        uint32_t crc = rl_tex_crc32((const uint8_t *)g_decals,
                                  sizeof(RL_TEX_Decal) * (size_t)rl_tex_decalCount);
        ok = rl_tex_write(f, &crc, 4);
    }
    fclose(f);
    return ok ? 0 : -1;
}

int RL_TEX_Load(const char *path) {
    if (!path) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    uint32_t magic = 0, ver = 0, nt = 0, nd = 0;
    bool ok = rl_tex_read(f, &magic, 4) && rl_tex_read(f, &ver, 4);
    if (!ok || magic != RL_TEX_MAGIC || ver != RL_TEX_VERSION) { fclose(f); return -2; }
    ok = rl_tex_read(f, &nt, 4);
    if (!ok || nt > RL_TEX_MAX_TEXTURES) { fclose(f); return -2; }
    rl_tex_texCount = 0;
    memset(g_tex, 0, sizeof(g_tex));
    for (uint32_t i = 0; ok && i < nt; i++) {
        uint32_t w = 0, h = 0;
        ok = rl_tex_read(f, &w, 4) && rl_tex_read(f, &h, 4);
        if (ok && (w == 0 || h == 0 || w > RL_TEX_MAX_TEXSIZE || h > RL_TEX_MAX_TEXSIZE)) {
            ok = false;
            break;
        }
        ok = rl_tex_read(f, g_tex[rl_tex_texCount].px, (size_t)w * h * 4);
        if (ok) { g_tex[rl_tex_texCount].w = (int)w; g_tex[rl_tex_texCount].h = (int)h; rl_tex_texCount++; }
    }
    ok = ok && rl_tex_read(f, &nd, 4);
    if (!ok || nd > RL_TEX_MAX_DECALS) { fclose(f); return -2; }
    rl_tex_decalCount = 0;
    memset(g_decals, 0, sizeof(g_decals));
    for (uint32_t i = 0; ok && i < nd; i++) {
        RL_TEX_Decal *d = &g_decals[rl_tex_decalCount];
        int32_t tex, layer, blend, vis;
        ok = rl_tex_read(f, &tex, 4) && rl_tex_read(f, &d->u, 4)
           && rl_tex_read(f, &d->v, 4) && rl_tex_read(f, &d->w, 4)
           && rl_tex_read(f, &d->h, 4) && rl_tex_read(f, &d->rotDeg, 4)
           && rl_tex_read(f, &layer, 4) && rl_tex_read(f, &blend, 4)
           && rl_tex_read(f, &vis, 4);
        if (!ok) break;
        if (tex < -1 || tex >= (int32_t)rl_tex_texCount || blend < 0 || blend > 2) {
            ok = false;
            break;
        }
        d->texId = tex; d->layer = layer; d->blend = (RL_TEX_Blend)blend;
        d->visible = vis != 0;
        rl_tex_decalCount++;
    }
    if (ok) {
        uint32_t crcFile = 0;
        ok = rl_tex_read(f, &crcFile, 4);
        if (ok) {
            uint32_t crc = rl_tex_crc32((const uint8_t *)g_decals,
                                      sizeof(RL_TEX_Decal) * (size_t)rl_tex_decalCount);
            if (crc != crcFile) ok = false;
        }
    }
    fclose(f);
    if (!ok) { rl_tex_decalCount = 0; return -2; }
    return 0;
}

/* ---------------- compositor software (validacion) ------------------ */
void RL_TEX_SetQuality(int q) {
    if (q < 0) q = 0;
    if (q > 3) q = 3;
    rl_tex_quality = q;
}

static inline unsigned rl_tex_clamp255(int v) {
    return (unsigned)(v < 0 ? 0 : (v > 255 ? 255 : v));
}

/* Compositor por scanline afin (la epoca: PSX/N64 mapean textures asi).
 * Cada decal es un quad rotado: por linea de canvas se intersecta el
 * quad (4 aristas), se interpolan las coordenadas de textura de extremo
 * a extremo y se pinta el tramo — sin rechazar muestras. */
void RL_TEX_Compose(uint8_t *canvas, int w, int h) {
    if (!canvas || w <= 0 || h <= 0) return;
    int step = (rl_tex_quality >= 2) ? 1 : (rl_tex_quality == 1 ? 2 : 4);
    for (int i = 0; i < rl_tex_decalCount; i++) {
        const RL_TEX_Decal *d = &g_decals[i];
        if (!d->visible || d->texId < 0 || d->texId >= rl_tex_texCount) continue;
        const RL_TEX_Tex *t = &g_tex[d->texId];

        /* 4 esquinas locales (UV, centro=0) -> canvas (pixeles) */
        float rad = d->rotDeg * (RL_TEX_PI / 180.0f);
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
                if (d->blend == RL_TEX_BLEND_ALPHA) {
                    if (alpha == 255) {
                        dp[0] = sp[0]; dp[1] = sp[1]; dp[2] = sp[2];
                    } else {
                        float a = alpha / 255.0f;
                        dp[0] = (uint8_t)rl_tex_clamp255((int)(sp[0]*a + dp[0]*(1-a)));
                        dp[1] = (uint8_t)rl_tex_clamp255((int)(sp[1]*a + dp[1]*(1-a)));
                        dp[2] = (uint8_t)rl_tex_clamp255((int)(sp[2]*a + dp[2]*(1-a)));
                    }
                } else if (d->blend == RL_TEX_BLEND_ADD) {
                    float a = alpha / 255.0f;
                    dp[0] = (uint8_t)rl_tex_clamp255(dp[0] + (int)(sp[0]*a));
                    dp[1] = (uint8_t)rl_tex_clamp255(dp[1] + (int)(sp[1]*a));
                    dp[2] = (uint8_t)rl_tex_clamp255(dp[2] + (int)(sp[2]*a));
                } else {
                    float a = alpha / 255.0f;
                    dp[0] = (uint8_t)rl_tex_clamp255((int)(dp[0]*(1-a) + dp[0]*(sp[0]/255.0f)*a));
                    dp[1] = (uint8_t)rl_tex_clamp255((int)(dp[1]*(1-a) + dp[1]*(sp[1]/255.0f)*a));
                    dp[2] = (uint8_t)rl_tex_clamp255((int)(dp[2]*(1-a) + dp[2]*(sp[2]/255.0f)*a));
                }
            }
        }
    }
}

/* ---------------- streaming de atlas (R8, v0.9.0) ------------------- */

void RL_TEX_StreamInit(RL_TEX_Stream *s)
{
    if (!s) return;
    memset(s, 0, sizeof *s);
    s->pagePx = RL_TEX_STREAM_PAGE;
    s->grid   = RL_TEX_STREAM_GRID;
    s->maxEvict = 2;
    for (int i = 0; i < RL_TEX_STREAM_PAGES; i++) s->owner[i] = -1;
}

void RL_TEX_StreamBudget(RL_TEX_Stream *s, int maxEvict)
{
    if (!s || maxEvict < 1) return;
    s->maxEvict = maxEvict;
}

static int rl_tex_stream_find_owner(const RL_TEX_Stream *s, int32_t user)
{
    for (int i = 0; i < RL_TEX_STREAM_PAGES; i++)
        if (s->owner[i] == user) return i;
    return -1;
}

static int rl_tex_stream_find_lru(const RL_TEX_Stream *s)
{
    int best = 0;
    for (int i = 1; i < RL_TEX_STREAM_PAGES; i++)
        if (s->lastUse[i] < s->lastUse[best]) best = i;   /* empate: gana el menor */
    return best;
}

int RL_TEX_StreamAcquire(RL_TEX_Stream *s, int32_t user, int *pageOut)
{
    if (!s) return -1;
    /* hit: el dueno ya tiene pagina */
    int p = rl_tex_stream_find_owner(s, user);
    if (p >= 0) {
        s->lastUse[p] = s->frame;
        if (pageOut) *pageOut = p;
        return 0;
    }
    /* libre mas baja (determinista) */
    for (int i = 0; i < RL_TEX_STREAM_PAGES; i++) {
        if (s->owner[i] < 0) {
            s->owner[i] = user;
            s->lastUse[i] = s->frame;
            if (pageOut) *pageOut = i;
            return 0;
        }
    }
    /* eviccion LRU con presupuesto por frame */
    if (s->evictedLast >= s->maxEvict) { s->refusedLast++; return -1; }
    p = rl_tex_stream_find_lru(s);
    s->owner[p] = user;
    s->lastUse[p] = s->frame;
    s->evictions++;
    s->evictedLast++;
    if (pageOut) *pageOut = p;
    return 0;
}

void RL_TEX_StreamTouch(RL_TEX_Stream *s, int page)
{
    if (!s || page < 0 || page >= RL_TEX_STREAM_PAGES) return;
    s->lastUse[page] = s->frame;
}

void RL_TEX_StreamRelease(RL_TEX_Stream *s, int page)
{
    if (!s || page < 0 || page >= RL_TEX_STREAM_PAGES) return;
    s->owner[page] = -1;
}

void RL_TEX_StreamFrame(RL_TEX_Stream *s)
{
    if (!s) return;
    s->frame++;
    s->evictedLast = 0;
    s->refusedLast = 0;
}

int RL_TEX_StreamRegion(const RL_TEX_Stream *s, int page, int *x, int *y)
{
    if (!s || page < 0 || page >= RL_TEX_STREAM_PAGES) return -1;
    if (x) *x = (page % s->grid) * s->pagePx;
    if (y) *y = (page / s->grid) * s->pagePx;
    return 0;
}

int RL_TEX_StreamOwner(const RL_TEX_Stream *s, int page)
{
    if (!s || page < 0 || page >= RL_TEX_STREAM_PAGES) return -1;
    return s->owner[page];
}

int RL_TEX_StreamFree(const RL_TEX_Stream *s)
{
    if (!s) return 0;
    int n = 0;
    for (int i = 0; i < RL_TEX_STREAM_PAGES; i++)
        if (s->owner[i] < 0) n++;
    return n;
}

#else /* RL_TEX_DISABLED: stubs vacios */

int      RL_TEX_Init(uint32_t seed) { (void)seed; return 0; }
void     RL_TEX_Shutdown(void) {}
int      RL_TEX_AddTexture(const uint8_t *rgba, int w, int h) { (void)rgba;(void)w;(void)h; return -1; }
int      RL_TEX_TextureCount(void) { return 0; }
int      RL_TEX_TextureSize(int texId, int *w, int *h) { (void)texId;(void)w;(void)h; return -1; }
const uint8_t *RL_TEX_TexturePixels(int texId) { (void)texId; return 0; }
int      RL_TEX_AddDecal(const RL_TEX_Decal *cfg) { (void)cfg; return -1; }
int      RL_TEX_DecalCount(void) { return 0; }
const RL_TEX_Decal *RL_TEX_GetDecal(int id) { (void)id; return 0; }
void     RL_TEX_SetDecal(int id, const RL_TEX_Decal *cfg) { (void)id;(void)cfg; }
void     RL_TEX_RemoveDecal(int id) { (void)id; }
int      RL_TEX_Pick(float u, float v) { (void)u;(void)v; return -1; }
int      RL_TEX_Save(const char *path) { (void)path; return -1; }
int      RL_TEX_Load(const char *path) { (void)path; return -1; }
void     RL_TEX_Compose(uint8_t *canvas, int w, int h) { (void)canvas;(void)w;(void)h; }
void     RL_TEX_SetQuality(int q) { (void)q; }
int      RL_TEX_AtlasBuild(void) { return -1; }
const uint8_t *RL_TEX_AtlasPixels(void) { return 0; }
int      RL_TEX_AtlasSize(void) { return 0; }
int      RL_TEX_AtlasRegion(int id, float *a, float *b, float *c, float *d) { (void)id;(void)a;(void)b;(void)c;(void)d; return -1; }
int      RL_TEX_AddAnim(const RL_TEX_Anim *c) { (void)c; return -1; }
void     RL_TEX_SetAnim(int id, const RL_TEX_Anim *c) { (void)id;(void)c; }
void     RL_TEX_RemoveAnim(int id) { (void)id; }
int      RL_TEX_AnimCount(void) { return 0; }
void     RL_TEX_AnimTick(float dt) { (void)dt; }

void     RL_TEX_StreamInit(RL_TEX_Stream *s) { (void)s; }
int      RL_TEX_StreamAcquire(RL_TEX_Stream *s, int32_t u, int *p) { (void)s;(void)u;(void)p; return -1; }
void     RL_TEX_StreamTouch(RL_TEX_Stream *s, int p) { (void)s;(void)p; }
void     RL_TEX_StreamRelease(RL_TEX_Stream *s, int p) { (void)s;(void)p; }
void     RL_TEX_StreamFrame(RL_TEX_Stream *s) { (void)s; }
void     RL_TEX_StreamBudget(RL_TEX_Stream *s, int m) { (void)s;(void)m; }
int      RL_TEX_StreamRegion(const RL_TEX_Stream *s, int p, int *x, int *y) { (void)s;(void)p;(void)x;(void)y; return -1; }
int      RL_TEX_StreamOwner(const RL_TEX_Stream *s, int p) { (void)s;(void)p; return -1; }
int      RL_TEX_StreamFree(const RL_TEX_Stream *s) { (void)s; return RL_TEX_STREAM_PAGES; }

#endif /* RL_TEX_DISABLED */
