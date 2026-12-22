// rlight_core v0.4 — implementacion. Ver rlight_core.h y docs/ENGINE.md.

#include "rlight_core.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979f
#endif

float RLC_Flicker(const RLLight *l, float time)
{
    if (l->flicker <= 0.0f) return 1.0f;
    float t = time * l->flickerSpeed + l->seed;
    return 1.0f + l->flicker * (sinf(t) * 0.6f + sinf(t * 2.7f) * 0.4f);
}

float RLC_StyleLevel(const char *style, float time, float fps)
{
    if (!style || !style[0]) return 1.0f;
    int n = 0;
    while (style[n]) n++;
    int i = (int)(time * fps);
    i = ((i % n) + n) % n;
    int v = style[i] - 'a';
    if (v < 0) v = 0;
    if (v > 25) v = 25;
    return (float)v / 25.0f;
}

float RLC_Effective(const RLLight *l, float time)
{
    float base;
    if (l->fading) {
        float k = (l->fadeDur > 0.0f) ? l->fadeT / l->fadeDur : 1.0f;
        if (k > 1.0f) k = 1.0f;
        base = l->fadeFrom + (l->fadeTo - l->fadeFrom) * k;
    } else {
        base = l->intensity;
    }
    if (l->style && l->style[0]) base *= RLC_StyleLevel(l->style, time, l->styleFps);
    else if (l->flicker > 0.0f) base *= RLC_Flicker(l, time);
    if (base < 0.0f) base = 0.0f;
    if (base > 1.0f) base = 1.0f;
    return base;
}

void RLC_LightTick(RLLight *l, float dt)
{
    if (!l->fading) return;
    l->fadeT += dt;
    if (l->fadeT >= l->fadeDur) {
        l->intensity = l->fadeTo;
        l->fading = false;
    }
}

void RLC_Fade(RLLight *l, float target, float dur, float time)
{
    if (target < 0.0f) target = 0.0f;
    if (target > 1.0f) target = 1.0f;
    l->fadeFrom = RLC_Effective(l, time);
    l->fadeTo = target;
    l->fadeDur = (dur > 0.0f) ? dur : 0.001f;
    l->fadeT = 0.0f;
    l->fading = true;
}

void RLC_InitGrid(RLGrid *g, int w, int h)
{
    g->w = w;
    g->h = h;
    g->level = (unsigned char *)calloc(w * h, 1);
    g->cr = (unsigned char *)calloc(w * h, 1);
    g->cg = (unsigned char *)calloc(w * h, 1);
    g->cb = (unsigned char *)calloc(w * h, 1);
    g->occ = (unsigned char *)calloc(w * h, 1);
    g->vis = (unsigned char *)calloc(w * h, 1);
    g->visB = (unsigned char *)calloc(w * h, 1);
    g->blkW = (w + 15) / 16;
    g->blkH = (h + 15) / 16;
    g->occBlk = (unsigned char *)calloc(g->blkW * g->blkH, 1);
    g->vcache = (RLCVisCache *)calloc(RL_MAX_LIGHTS, sizeof(RLCVisCache));
    g->hasOcc = 0;
    g->occStamp = 0;
    g->decay = 0;
}

void RLC_FreeGrid(RLGrid *g)
{
    free(g->level); free(g->cr); free(g->cg); free(g->cb);
    free(g->occ); free(g->vis); free(g->visB); free(g->occBlk);
    if (g->vcache) {
        for (int i = 0; i < RL_MAX_LIGHTS; i++) free(g->vcache[i].plane);
        free(g->vcache);
    }
    g->level = g->cr = g->cg = g->cb = g->occ = g->vis = g->visB = 0;
    g->occBlk = 0;
    g->vcache = 0;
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

void RLC_SetOcc(RLGrid *g, int cx, int cy, int value)
{
    if (cx < 0 || cy < 0 || cx >= g->w || cy >= g->h) return;
    int i = cy * g->w + cx;
    unsigned char prev = g->occ[i];
    g->occ[i] = (unsigned char)(value ? 255 : 0);
    if (!prev && value) g->hasOcc = 1;
    g->occStamp++;
    for (int k = 0; k < RL_MAX_LIGHTS; k++) g->vcache[k].valid = 0;
    // mapa de bloques 16x16: culling O(1) del LOS (FASE 4)
    int b = (cy / 16) * g->blkW + (cx / 16);
    if (!prev && value) g->occBlk[b]++;
    else if (prev && !value && g->occBlk[b] > 0) g->occBlk[b]--;
}

void RLC_ClearOcc(RLGrid *g)
{
    memset(g->occ, 0, g->w * g->h);
    memset(g->occBlk, 0, g->blkW * g->blkH);
    g->hasOcc = 0;
    g->occStamp++;
    for (int k = 0; k < RL_MAX_LIGHTS; k++) g->vcache[k].valid = 0;
}

// Visibilidad por raycast (LOS). Marca g->vis (binario) en el bbox del disco
// de la luz y g->visB (penumbra 3x3) que usa el splat.
// Densidad de rayos proporcional al radio: separacion <= 2/3 de celda a TODOS
// los radios (rays ~ r) -> cada celda del disco es cruzada por algun rayo, el
// halo cierra completo sin dilatacion. Los rayos mueren al tocar un oclusor
// (que queda iluminado en su cara) y NO se dilata: la sombra es absoluta.
// El borde se suaviza despues con penumbra 3x3, no con filtros.
// FASE 3 (area): los rayos salen de K puntos muestrados a lo largo del
// segmento (K acotado: el coste del LOS no escala con celdas) y la vis es la
// UNION — el oclusor que corta a un tramo del tubo no apaga a los demas.
static void compute_vis(RLGrid *g, const RLC_SplatInfo *si)
{
    // FASE 4 — LOS horneado: luz de origen fijo bajo oclusores fijos tiene
    // visibilidad CONSTANTE (el rayo radial a una celda no depende del largo
    // total, solo del tramo origen->celda): un rc menor que el horneado
    // reusa el plano tal cual. Hit = memcpy del bbox pedido (microsegundos).
    float rb = (si->rBake > si->r) ? si->rBake : si->r;
    RLCVisCache *vc = (si->lid >= 0 && si->lid < RL_MAX_LIGHTS)
                          ? &g->vcache[si->lid] : 0;

    int x0 = (int)(si->cx - si->r); if (x0 < 0) x0 = 0;
    int y0 = (int)(si->cy - si->r); if (y0 < 0) y0 = 0;
    int x1 = (int)(si->cx + si->r) + 2; if (x1 > g->w) x1 = g->w;
    int y1 = (int)(si->cy + si->r) + 2; if (y1 > g->h) y1 = g->h;
    float segx = 0.0f, segy = 0.0f, segLen2 = 0.0f;
    if (si->area) { // bbox que cubre el segmento entero + radio
        segx = si->ex - si->cx;
        segy = si->ey - si->cy;
        segLen2 = segx * segx + segy * segy;
        int ax0 = (int)(si->ex - si->r), ax1 = (int)(si->ex + si->r) + 2;
        int ay0 = (int)(si->ey - si->r), ay1 = (int)(si->ey + si->r) + 2;
        if (ax0 < x0) x0 = ax0;
        if (ay0 < y0) y0 = ay0;
        if (ax1 > x1) x1 = ax1;
        if (ay1 > y1) y1 = ay1;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > g->w) x1 = g->w;
        if (y1 > g->h) y1 = g->h;
    }

    if (vc && vc->valid && vc->plane && vc->stamp == g->occStamp
        && vc->type == (int)si->type && vc->area == si->area
        && vc->cx == si->cx && vc->cy == si->cy
        && vc->dirx == si->dirx && vc->diry == si->diry
        && vc->cosAp == si->cosAp
        && (!si->area || (vc->ex == si->ex && vc->ey == si->ey))
        && si->r <= vc->rmax) {
        for (int y = y0; y < y1; y++)
            memcpy(g->visB + y * g->w + x0, vc->plane + y * g->w + x0,
                   (size_t)(x1 - x0));
        return;
    }

    // bbox de HORNEADO (rb >= r): el cache queda completo para rc futuros
    int wx0 = (int)(si->cx - rb), wy0 = (int)(si->cy - rb);
    int wx1 = (int)(si->cx + rb) + 2, wy1 = (int)(si->cy + rb) + 2;
    if (si->area) {
        int ax0 = (int)(si->ex - rb), ax1 = (int)(si->ex + rb) + 2;
        int ay0 = (int)(si->ey - rb), ay1 = (int)(si->ey + rb) + 2;
        if (ax0 < wx0) wx0 = ax0;
        if (ay0 < wy0) wy0 = ay0;
        if (ax1 > wx1) wx1 = ax1;
        if (ay1 > wy1) wy1 = ay1;
    }
    if (wx0 < 0) wx0 = 0;
    if (wy0 < 0) wy0 = 0;
    if (wx1 > g->w) wx1 = g->w;
    if (wy1 > g->h) wy1 = g->h;

    for (int y = wy0; y < wy1; y++)
        memset(g->vis + y * g->w + wx0, 0, wx1 - wx0);

    float a0 = 0.0f, a1 = 2.0f * (float)M_PI;
    if (si->type == RL_LIGHT_SPOT) {
        float base = atan2f(si->diry, si->dirx);
        float ap = acosf(si->cosAp);
        a0 = base - ap;
        a1 = base + ap;
    }
    float arc = a1 - a0;

    // K muestras a lo largo del segmento (separacion ~ 3/4 de radio): la
    // union de sus rayos cierra el halo del tubo sin abrir el presupuesto.
    int samples = 1;
    if (si->area && segLen2 > 1e-6f) {
        samples = (int)(sqrtf(segLen2) / (rb * 0.75f)) + 1;
        if (samples > 8) samples = 8;
    }
    int rays = (int)(arc * rb * 1.5f);
    if (rays < 12) rays = 12;
    if (rays > 4096) rays = 4096;

    // culling de LOS por bloques 16x16: si el bbox no toca ningun bloque con
    // oclusores, no hay nada que raycastear: vis plena (memset) y fuera.
    int bx0 = wx0 / 16, by0 = wy0 / 16, bx1 = (wx1 - 1) / 16, by1 = (wy1 - 1) / 16;
    int occNear = 0;
    for (int by = by0; by <= by1 && !occNear; by++)
        for (int bx = bx0; bx <= bx1; bx++)
            if (g->occBlk[by * g->blkW + bx]) { occNear = 1; break; }
    if (!occNear) {
        for (int y = wy0; y < wy1; y++) {
            memset(g->vis + y * g->w + wx0, 1, wx1 - wx0);
            memset(g->visB + y * g->w + wx0, 255, wx1 - wx0);
        }
        return; // sin oclusores cerca: nada que hornear (el memset es el cache)
    }

    // DDA (Amanatides-Woo): visita CADA celda que cruza el rayo, una vez
    // (el marchado fijo a 0.4 celdas pagaba 2.5 muestras por celda).
    float selfR2 = si->selfR * si->selfR;
    for (int smp = 0; smp < samples; smp++) {
        float ft = (samples > 1) ? (float)smp / (float)(samples - 1) : 0.0f;
        float ox = si->cx + segx * ft, oy = si->cy + segy * ft;
        for (int ri = 0; ri <= rays; ri++) {
            float ang = a0 + (a1 - a0) * ((rays > 0) ? (float)ri / rays : 0.0f);
            float dx = cosf(ang), ddy = sinf(ang);
            int ix = (int)ox, iy = (int)oy;
            if (ix < 0) ix = 0;
            if (iy < 0) iy = 0;
            float tMaxX = (dx > 0.0f) ? ((float)(ix + 1) - ox) / dx
                        : (dx < 0.0f) ? ((float)ix - ox) / dx : 1e30f;
            float tMaxY = (ddy > 0.0f) ? ((float)(iy + 1) - oy) / ddy
                        : (ddy < 0.0f) ? ((float)iy - oy) / ddy : 1e30f;
            float tDx = (dx != 0.0f) ? fabsf(1.0f / dx) : 1e30f;
            float tDy = (ddy != 0.0f) ? fabsf(1.0f / ddy) : 1e30f;
            float t = 0.0f;
            while (t <= rb) {
                if (tMaxX < tMaxY) { t = tMaxX; tMaxX += tDx; ix += (dx > 0) - (dx < 0); }
                else { t = tMaxY; tMaxY += tDy; iy += (ddy > 0) - (ddy < 0); }
                if (t > rb) break;
                if (ix < wx0 || iy < wy0 || ix >= wx1 || iy >= wy1) break;
                int i = iy * g->w + ix;
                g->vis[i] = 1;
                // el oclusor detiene el rayo, salvo dentro del propio emisor
                float ex = (float)ix + 0.5f - ox, ey = (float)iy + 0.5f - oy;
                if (g->occ[i] && ex * ex + ey * ey > selfR2) break;
            }
        }
    }

    // penumbra 3x3: el borde de la sombra/luz pasa de escalon binario a
    // rampa de 1 celda; el nucleo de la sombra sigue a 0 (absoluta)
    for (int y = wy0; y < wy1; y++) {
        for (int x = wx0; x < wx1; x++) {
            int acc = 0;
            for (int ny = (y > wy0 ? y - 1 : wy0); ny <= (y < wy1 - 1 ? y + 1 : wy1 - 1); ny++)
                for (int nx = (x > wx0 ? x - 1 : wx0); nx <= (x < wx1 - 1 ? x + 1 : wx1 - 1); nx++)
                    acc += g->vis[ny * g->w + nx];
            g->visB[y * g->w + x] = (unsigned char)(acc * 255 / 9);
        }
    }

    if (vc) { // hornear: el plano queda listo para los frames siguientes
        if (!vc->plane) vc->plane = (unsigned char *)malloc((size_t)g->w * g->h);
        if (vc->plane) {
            for (int y = wy0; y < wy1; y++)
                memcpy(vc->plane + y * g->w + wx0, g->visB + y * g->w + wx0,
                       (size_t)(wx1 - wx0));
            vc->valid = 1;
            vc->stamp = g->occStamp;
            vc->cx = si->cx; vc->cy = si->cy;
            vc->ex = si->ex; vc->ey = si->ey;
            vc->rmax = rb;
            vc->type = si->type; vc->area = si->area;
            vc->dirx = si->dirx; vc->diry = si->diry; vc->cosAp = si->cosAp;
        }
    }
}

void RLC_Splat(RLGrid *g, const RLC_SplatInfo *si)
{
    if (si->r <= 0.0f || si->intensity <= 0.0f) return;

    int x0 = (int)(si->cx - si->r); if (x0 < 0) x0 = 0;
    int y0 = (int)(si->cy - si->r); if (y0 < 0) y0 = 0;
    int x1 = (int)(si->cx + si->r) + 1; if (x1 > g->w) x1 = g->w;
    int y1 = (int)(si->cy + si->r) + 1; if (y1 > g->h) y1 = g->h;
    float segx = 0.0f, segy = 0.0f, segLen2 = 0.0f;
    if (si->area) { // el bbox cubre el SEGMENTO +- radio (capsula)
        segx = si->ex - si->cx;
        segy = si->ey - si->cy;
        segLen2 = segx * segx + segy * segy;
        int ax0 = (int)(si->ex - si->r), ax1 = (int)(si->ex + si->r) + 1;
        int ay0 = (int)(si->ey - si->r), ay1 = (int)(si->ey + si->r) + 1;
        if (ax0 < x0) x0 = ax0;
        if (ay0 < y0) y0 = ay0;
        if (ax1 > x1) x1 = ax1;
        if (ay1 > y1) y1 = ay1;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > g->w) x1 = g->w;
        if (y1 > g->h) y1 = g->h;
    }
    if (si->clip) { // FASE 2: la luz muere en el borde de su sala (O(1))
        if (si->rx0 > x0) x0 = si->rx0;
        if (si->ry0 > y0) y0 = si->ry0;
        if (si->rx1 < x1) x1 = si->rx1;
        if (si->ry1 < y1) y1 = si->ry1;
        if (x0 >= x1 || y0 >= y1) return; // bbox entero fuera de la sala
    }
    float rr = si->r * si->r;
    float dh2 = si->dy * si->dy; // altura comun del emisor (area)
    if (si->area && dh2 >= rr) return; // el tubo entero queda fuera de alcance

    int useOcc = g->hasOcc && !si->ignoreOcc;
    if (useOcc) compute_vis(g, si);

    for (int y = y0; y < y1; y++) {
        float dcy = (float)y + 0.5f - si->cy;
        int rowi = y * g->w;
        float dy2 = dcy * dcy + dh2;
        // RETRO (recorte por geometria): si la fila entera cae fuera del
        // disco (dy2 >= rr => d2 = dcx^2 + dy2 >= rr para TODA x), ni un
        // ciclo en ella. Mismas celdas procesadas: salida identica.
        if (!si->area && dy2 >= rr) continue;
        // cuerda del circulo en esta fila (+1 celda de margen: el test d2
        // exacto sigue dentro; el margen solo recorta las esquinas del bbox,
        // que estan siempre fuera del disco)
        float dm = 0.0f;
        int xa = x0, xb = x1;
        if (!si->area) {
            dm = sqrtf(rr - dy2);
            xa = (int)floorf(si->cx - 0.5f - dm) - 1; if (xa < x0) xa = x0;
            xb = (int)floorf(si->cx - 0.5f + dm) + 2; if (xb > x1) xb = x1;
        }
        for (int x = xa; x < xb; x++) {
            int i = rowi + x;
            float visf = 1.0f;
            if (useOcc) {
                int vb = g->visB[i];
                if (vb <= 0) continue;
                if (vb < 255) visf = (float)vb / 255.0f; // 255 -> 1.0f exacto
            }
            if (si->type == RL_LIGHT_SPOT) {
                float dcx = (float)x + 0.5f - si->cx;
                float dcy2 = (float)y + 0.5f - si->cy;
                float len = sqrtf(dcx*dcx + dcy2*dcy2);
                if (len > 0.001f) {
                    if ((dcx * si->dirx + dcy2 * si->diry) / len < si->cosAp)
                        continue;
                }
            }
            float d2;
            if (si->area) { // FASE 3: distancia celda->SEGMENTO en el plano
                float wx = (float)x + 0.5f - si->cx;
                float wy = (float)y + 0.5f - si->cy;
                float tt = 0.0f;
                if (segLen2 > 1e-6f) {
                    tt = (wx * segx + wy * segy) / segLen2;
                    if (tt < 0.0f) tt = 0.0f; else if (tt > 1.0f) tt = 1.0f;
                }
                float px = wx - segx * tt, py = wy - segy * tt;
                d2 = px * px + py * py + dh2;
            } else {
                float dcx = (float)x + 0.5f - si->cx;
                d2 = dcx * dcx + dy2;
            }
            if (d2 >= rr) continue;
            float v = (1.0f - sqrtf(d2) / si->r) * si->intensity * visf;
            if (si->shadowF) {
                unsigned char sf = si->shadowF[i];
                if (sf != 255) { // 255/255 = 1.0f exacto: multiplicar no cambia v
                    if (sf == 0) continue; // v *= 0 -> continue, como antes
                    v *= (float)sf / 255.0f;
                }
            }
            if (v <= 0.0f) continue;
            int vi = (int)(v * 255.0f);
            if (vi > g->level[i]) g->level[i] = (unsigned char)vi;
            int vr = (int)(si->color.r * v);
            if (vr > g->cr[i]) g->cr[i] = (unsigned char)((vr > 255) ? 255 : vr);
            int vg = (int)(si->color.g * v);
            if (vg > g->cg[i]) g->cg[i] = (unsigned char)((vg > 255) ? 255 : vg);
            int vb = (int)(si->color.b * v);
            if (vb > g->cb[i]) g->cb[i] = (unsigned char)((vb > 255) ? 255 : vb);
        }
    }
}

void RLC_Quantize(RLGrid *g, int levels)
{
    if (levels <= 0) return;
    RLC_QuantizeRect(g, levels, 0, 0, g->w - 1, g->h - 1);
}

// variante por rectangulo sucio (inclusivo): idempotente fuera del rectangulo
// (una celda a nivel 0 cuantiza a 0), asi que restringirlo al bbox de lo que
// cambio este frame NO cambia ni un byte del resultado.
void RLC_QuantizeRect(RLGrid *g, int levels, int x0, int y0, int x1, int y1)
{
    if (levels <= 0) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > g->w - 1) x1 = g->w - 1;
    if (y1 > g->h - 1) y1 = g->h - 1;
    if (x0 > x1 || y0 > y1) return;
    for (int y = y0; y <= y1; y++) {
        int row = y * g->w;
        for (int x = x0; x <= x1; x++) {
            int i = row + x;
            float l = (float)g->level[i] / 255.0f;
            l = ceilf(l * (float)levels) / (float)levels;
            if (l > 1.0f) l = 1.0f;
            g->level[i] = (unsigned char)(l * 255.0f);
        }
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
    RLC_PackGlowRect(g, rgba, gain, 0, 0, g->w - 1, g->h - 1);
}

// variante por rectangulo sucio: empaqueta SOLO el rectangulo pedido. Las
// celdas fuera conservan lo que ya tenian (invariante: la rejilla solo cambia
// dentro del rectangulo sucio del frame, asi que su rgba sigue valido).
void RLC_PackGlowRect(RLGrid *g, unsigned char *rgba, float gain,
                      int x0, int y0, int x1, int y1)
{
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > g->w - 1) x1 = g->w - 1;
    if (y1 > g->h - 1) y1 = g->h - 1;
    if (x0 > x1 || y0 > y1) return;
    int w = g->w;
    for (int y = y0; y <= y1; y++) {
        int row = y * w;
        for (int x = x0; x <= x1; x++) {
            int i = row + x;
            unsigned char ch[3] = { g->cr[i], g->cg[i], g->cb[i] };
            for (int k = 0; k < 3; k++) {
                int v = (int)(ch[k] * gain);
                rgba[i*4 + k] = (unsigned char)((v > 255) ? 255 : v);
            }
            rgba[i*4 + 3] = g->level[i];
        }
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
