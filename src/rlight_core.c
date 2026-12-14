// rlight_core v0.3 — implementacion. Ver rlight_core.h y docs/ANALISIS-RETRO.md.

#include "rlight_core.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

float RLC_Flicker(const RLLight *l, float time)
{
    if (l->flicker <= 0.0f) return 1.0f;
    float t = time * l->flickerSpeed + l->seed;
    return 1.0f + l->flicker * (sinf(t) * 0.6f + sinf(t * 2.7f) * 0.4f);
}

void RLC_InitGrid(RLGrid *g, int w, int h)
{
    g->w = w;
    g->h = h;
    g->level = (unsigned char *)calloc(w * h, 1);
    g->cr = (unsigned char *)calloc(w * h, 1);
    g->cg = (unsigned char *)calloc(w * h, 1);
    g->cb = (unsigned char *)calloc(w * h, 1);
    g->decay = 0;
}

void RLC_FreeGrid(RLGrid *g)
{
    free(g->level); free(g->cr); free(g->cg); free(g->cb);
    g->level = g->cr = g->cg = g->cb = 0;
}

static void decay_plane(unsigned char *p, int n, int decay)
{
    if (decay <= 0) {
        memset(p, 0, n);
        return;
    }
    for (int i = 0; i < n; i++)
        p[i] = (unsigned char)((p[i] * decay + 128) >> 8);
}

void RLC_Frame(RLGrid *g)
{
    int n = g->w * g->h;
    decay_plane(g->level, n, g->decay);
    decay_plane(g->cr, n, g->decay);
    decay_plane(g->cg, n, g->decay);
    decay_plane(g->cb, n, g->decay);
}

void RLC_Splat(RLGrid *g, float cx, float cy, float r, Color c,
               float intensity, float dy)
{
    if (r <= 0.0f || intensity <= 0.0f) return;
    int x0 = (int)(cx - r); if (x0 < 0) x0 = 0;
    int y0 = (int)(cy - r); if (y0 < 0) y0 = 0;
    int x1 = (int)(cx + r) + 1; if (x1 > g->w) x1 = g->w;
    int y1 = (int)(cy + r) + 1; if (y1 > g->h) y1 = g->h;
    float rr = r * r;

    for (int y = y0; y < y1; y++) {
        float dcy = (float)y + 0.5f - cy;
        int rowi = y * g->w;
        float dy2 = (dcy*dcy + dy*dy);
        for (int x = x0; x < x1; x++) {
            float dcx = (float)x + 0.5f - cx;
            float d2 = dcx*dcx + dy2;
            if (d2 >= rr) continue;
            float v = (1.0f - sqrtf(d2) / r) * intensity; // caida lineal
            if (v <= 0.0f) continue;
            int vi = (int)(v * 255.0f);
            int i = rowi + x;
            if (vi > g->level[i]) g->level[i] = (unsigned char)vi;
            int vr = (int)(c.r * v);
            if (vr > g->cr[i]) g->cr[i] = (unsigned char)((vr > 255) ? 255 : vr);
            int vg = (int)(c.g * v);
            if (vg > g->cg[i]) g->cg[i] = (unsigned char)((vg > 255) ? 255 : vg);
            int vb = (int)(c.b * v);
            if (vb > g->cb[i]) g->cb[i] = (unsigned char)((vb > 255) ? 255 : vb);
        }
    }
}

void RLC_Quantize(RLGrid *g, int levels)
{
    if (levels <= 0) return;
    int n = g->w * g->h;
    for (int i = 0; i < n; i++) {
        float l = (float)g->level[i] / 255.0f;
        l = ceilf(l * (float)levels) / (float)levels;
        if (l > 1.0f) l = 1.0f;
        g->level[i] = (unsigned char)(l * 255.0f);
    }
}

void RLC_PackVeil(RLGrid *g, Color ambient, unsigned char *rgba)
{
    int m = ambient.r;
    if (ambient.g > m) m = ambient.g;
    if (ambient.b > m) m = ambient.b;
    float dark = 1.0f - (float)m / 255.0f;

    int n = g->w * g->h;
    for (int i = 0; i < n; i++) {
        rgba[i*4 + 0] = ambient.r;
        rgba[i*4 + 1] = ambient.g;
        rgba[i*4 + 2] = ambient.b;
        rgba[i*4 + 3] = (unsigned char)(dark * (1.0f - (float)g->level[i] / 255.0f) * 255.0f);
    }
}

void RLC_PackGlow(RLGrid *g, unsigned char *rgba, float gain)
{
    int n = g->w * g->h;
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < 3; k++) {
            unsigned char src = (&g->cr[i])[k];
            int v = (int)(src * gain);
            rgba[i*4 + k] = (unsigned char)((v > 255) ? 255 : v);
        }
        rgba[i*4 + 3] = g->level[i];
    }
}

Texture2D RLC_GenGradient(int quality)
{
    Image img = GenImageColor(RL_GRAD_SIZE, RL_GRAD_SIZE, BLANK);
    Color *px = (Color *)img.data;
    float half = (float)RL_GRAD_SIZE / 2.0f;

    for (int y = 0; y < RL_GRAD_SIZE; y++) {
        for (int x = 0; x < RL_GRAD_SIZE; x++) {
            float dx = ((float)x + 0.5f) - half;
            float dy = ((float)y + 0.5f) - half;
            float d = sqrtf(dx*dx + dy*dy) / half;
            float v = 1.0f - d;
            if (v < 0.0f) v = 0.0f;
            v = v * v; // caida cuadratica: nucleo concentrado
            if (quality > 0) {
                v = ceilf(v * (float)quality) / (float)quality;
                if (v > 1.0f) v = 1.0f;
            }
            px[y*RL_GRAD_SIZE + x] = (Color){ 255, 255, 255, (unsigned char)(v * 255.0f) };
        }
    }

    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}
