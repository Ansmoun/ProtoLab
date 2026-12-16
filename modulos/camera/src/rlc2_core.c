/* rlc2_core — núcleo C99 de la capa 2D de camera. Ver rlc2.h y docs/CAM2D.md. */
#include "rlc2.h"

#include <math.h>
#include <stdbool.h>

#ifndef RLC2_DISABLED

#define RLC2_DEFAULT_VIEW_W 640.0f
#define RLC2_DEFAULT_VIEW_H 360.0f

typedef struct {
    RLC2_Cfg c;
    float px, py; /* punto ancla suavizado: centro (drag) u origen (fixed) */
} RLC2_State;

static RLC2_State S;

static float defaultf(float v, float def) { return v > 0.0f ? v : def; }

static bool limits_ok(void)
{
    return S.c.limits.right > S.c.limits.left && S.c.limits.bottom > S.c.limits.top;
}

static void view_eff(float* vw, float* vh)
{
    *vw = S.c.view_w / S.c.zoom_x;
    *vh = S.c.view_h / S.c.zoom_y;
}

/* clampa el rect visible dentro de los límites; sin límites, no-op.
 * p es ORIGEN en fixed-top-left y CENTRO en drag-center. */
static void clamp_anchor(float vw, float vh)
{
    if (!limits_ok()) return;
    bool center = (S.c.anchor == RLC2_ANCHOR_DRAG_CENTER);
    float lo, hi;

    lo = S.c.limits.left + (center ? vw * 0.5f : 0.0f);
    hi = S.c.limits.right - (center ? vw * 0.5f : vw);
    if (hi < lo) S.px = (S.c.limits.left + S.c.limits.right) * 0.5f;
    else if (S.px < lo) S.px = lo;
    else if (S.px > hi) S.px = hi;

    lo = S.c.limits.top + (center ? vh * 0.5f : 0.0f);
    hi = S.c.limits.bottom - (center ? vh * 0.5f : vh);
    if (hi < lo) S.py = (S.c.limits.top + S.c.limits.bottom) * 0.5f;
    else if (S.py < lo) S.py = lo;
    else if (S.py > hi) S.py = hi;
}

void RLC2_Init(const RLC2_Cfg* cfg)
{
    RLC2_Cfg d;
    d.anchor = RLC2_ANCHOR_DRAG_CENTER;
    d.limits.left = 0; d.limits.top = 0; d.limits.right = 0; d.limits.bottom = 0;
    d.margins.left = 0; d.margins.top = 0; d.margins.right = 0; d.margins.bottom = 0;
    d.smooth_k = 0.0f;
    d.view_w = RLC2_DEFAULT_VIEW_W; d.view_h = RLC2_DEFAULT_VIEW_H;
    d.zoom_x = 1.0f; d.zoom_y = 1.0f;
    if (cfg) {
        d = *cfg;
        if (d.anchor != RLC2_ANCHOR_FIXED_TOPLEFT) d.anchor = RLC2_ANCHOR_DRAG_CENTER;
        if (d.margins.left < 0) d.margins.left = 0;
        if (d.margins.top < 0) d.margins.top = 0;
        if (d.margins.right < 0) d.margins.right = 0;
        if (d.margins.bottom < 0) d.margins.bottom = 0;
        if (d.zoom_x <= 0.0f) d.zoom_x = 1.0f;
        if (d.zoom_y <= 0.0f) d.zoom_y = 1.0f;
        d.view_w = defaultf(d.view_w, RLC2_DEFAULT_VIEW_W);
        d.view_h = defaultf(d.view_h, RLC2_DEFAULT_VIEW_H);
    }
    S.c = d;
    RLC2_Teleport(0.0f, 0.0f);
}

void RLC2_SetZoom(float zx, float zy)
{
    if (zx > 0.0f) S.c.zoom_x = zx;
    if (zy > 0.0f) S.c.zoom_y = zy;
}

void RLC2_Teleport(float x, float y)
{
    float vw, vh;
    view_eff(&vw, &vh);
    S.px = x;
    S.py = y;
    clamp_anchor(vw, vh);
}

void RLC2_Update(float dt, float target_x, float target_y)
{
    if (dt <= 0.0f) return;
    float vw, vh;
    view_eff(&vw, &vh);

    float desired_x = target_x, desired_y = target_y;
    if (S.c.anchor == RLC2_ANCHOR_DRAG_CENTER) {
        /* drag margins: el objetivo dentro del margen no arrastra la vista;
           solo el EXCESO desplaza el deseo (offset acumulado por frame) */
        float rel_x = target_x - S.px, rel_y = target_y - S.py;
        float cx = rel_x, cy = rel_y;
        if (cx > S.c.margins.right) cx = S.c.margins.right;
        if (cx < -S.c.margins.left) cx = -S.c.margins.left;
        if (cy > S.c.margins.bottom) cy = S.c.margins.bottom;
        if (cy < -S.c.margins.top) cy = -S.c.margins.top;
        desired_x = S.px + (rel_x - cx);
        desired_y = S.py + (rel_y - cy);
    }

    /* suavizado por VELOCIDAD exponencial: p += (d-p) * (1 - e^(-k*dt));
       exacto para dt variable (independiente del framerate), k<=0 = seco */
    float f = 1.0f;
    if (S.c.smooth_k > 0.0f) f = 1.0f - expf(-S.c.smooth_k * dt);
    S.px += (desired_x - S.px) * f;
    S.py += (desired_y - S.py) * f;

    clamp_anchor(vw, vh);
}

void RLC2_GetCenter(float* cx, float* cy)
{
    float vw, vh;
    view_eff(&vw, &vh);
    if (cx) *cx = (S.c.anchor == RLC2_ANCHOR_DRAG_CENTER) ? S.px : S.px + vw * 0.5f;
    if (cy) *cy = (S.c.anchor == RLC2_ANCHOR_DRAG_CENTER) ? S.py : S.py + vh * 0.5f;
}

void RLC2_GetOrigin(float* ox, float* oy)
{
    float vw, vh;
    view_eff(&vw, &vh);
    if (ox) *ox = (S.c.anchor == RLC2_ANCHOR_DRAG_CENTER) ? S.px - vw * 0.5f : S.px;
    if (oy) *oy = (S.c.anchor == RLC2_ANCHOR_DRAG_CENTER) ? S.py - vh * 0.5f : S.py;
}

void RLC2_GetView(float* w, float* h)
{
    float vw, vh;
    view_eff(&vw, &vh);
    if (w) *w = vw;
    if (h) *h = vh;
}

#endif /* RLC2_DISABLED */
