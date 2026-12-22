/* rl_tex_raylib.h — capa fina de DIBUJO de Texturas (5).
 * El nucleo (rl_tex_core.c) compone el lienzo; esto lo SUBE a una textura
 * de GPU y dibuja el marco del decal agarrado.
 */
#ifndef RL_TEX_RAYLIB_H
#define RL_TEX_RAYLIB_H

#include "rl_tex.h"
#include "raylib.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

/* Lienzo de composicion + textura de GPU asociada. */
typedef struct RL_TEX_Canvas {
    uint8_t *px;      /* w*h*4 RGBA  */
    int      w, h;
    Texture2D tex;
} RL_TEX_Canvas;

static inline bool RL_TEX_CanvasInit(RL_TEX_Canvas *c, int w, int h) {
    c->w = w; c->h = h;
    c->px = (uint8_t *)malloc((size_t)w * h * 4);
    if (!c->px) return false;
    for (int i = 0; i < w * h; i++) {
        c->px[i*4+0] = 24; c->px[i*4+1] = 24; c->px[i*4+2] = 28;
        c->px[i*4+3] = 255;
    }
    Image img = {
        .data = c->px, .width = w, .height = h,
        .mipmaps = 1, .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
    };
    c->tex = LoadTextureFromImage(img);
    return true;
}

/* Sube el lienzo compuesto (llamar DESPUES de RL_TEX_Compose). */
static inline void RL_TEX_CanvasUpload(RL_TEX_Canvas *c) {
    UpdateTexture(c->tex, c->px);
}

static inline void RL_TEX_CanvasDraw(const RL_TEX_Canvas *c, Rectangle dst) {
    DrawTexturePro(c->tex,
        (Rectangle){ 0, 0, (float)c->w, (float)c->h }, dst,
        (Vector2){ 0, 0 }, 0.0f, WHITE);
}

static inline void RL_TEX_CanvasShutdown(RL_TEX_Canvas *c) {
    UnloadTexture(c->tex);
    free(c->px);
    c->px = 0;
}

/* Marco del decal indicado (feedback de seleccion/drag). */
static inline void RL_TEX_DrawDecalFrame(int id, Rectangle dst, Color col) {
    const RL_TEX_Decal *d = RL_TEX_GetDecal(id);
    if (!d) return;
    float rad = d->rotDeg * DEG2RAD;
    float cR = cosf(rad), sR = sinf(rad);
    Vector2 ctr = { dst.x + d->u * dst.width, dst.y + d->v * dst.height };
    float hw = d->w * dst.width * 0.5f, hh = d->h * dst.height * 0.5f;
    Vector2 p[4] = {
        { -hw, -hh }, { hw, -hh }, { hw, hh }, { -hw, hh }
    };
    for (int k = 0; k < 4; k++) {
        Vector2 a = { ctr.x + p[k].x * cR - p[k].y * sR,
                      ctr.y + p[k].x * sR + p[k].y * cR };
        Vector2 b = { ctr.x + p[(k+1)&3].x * cR - p[(k+1)&3].y * sR,
                      ctr.y + p[(k+1)&3].x * sR + p[(k+1)&3].y * cR };
        DrawLineV(a, b, col);
    }
}

#endif /* RL_TEX_RAYLIB_H */
