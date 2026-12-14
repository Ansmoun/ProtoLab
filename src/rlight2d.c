// rlight2d v0.3 — implementacion. Ver rlight2d.h y docs/ANALISIS-RETRO.md.

#include "rlight2d.h"

#include <stdlib.h>
#include <string.h>

static RLGrid grid;
static int screenW, screenH;
static float scale;
static Color ambient;
static int quality;
static unsigned char *rgba;
static Texture2D veil;
static Texture2D grad;
static RLLight lights[RL_MAX_LIGHTS];

void RL2D_Init(int w, int h, float sc, Color amb)
{
    screenW = w;
    screenH = h;
    scale = (sc > 0.0f) ? sc : 0.25f;
    ambient = amb;
    ambient.a = 255;
    quality = 0;

    int mw = (int)(w * scale);
    int mh = (int)(h * scale);
    RLC_InitGrid(&grid, mw, mh);
    rgba = (unsigned char *)malloc(mw * mh * 4);
    memset(rgba, 0, mw * mh * 4);

    Image img = {
        .data = rgba, .width = mw, .height = mh,
        .mipmaps = 1, .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
    };
    veil = LoadTextureFromImage(img);
    SetTextureFilter(veil, TEXTURE_FILTER_POINT); // bloques retro al escalar

    grad = RLC_GenGradient(quality);
    for (int i = 0; i < RL_MAX_LIGHTS; i++) lights[i] = (RLLight){0};
}

void RL2D_Shutdown(void)
{
    UnloadTexture(veil);
    UnloadTexture(grad);
    RLC_FreeGrid(&grid);
    free(rgba);
    rgba = 0;
    veil.id = 0;
    grad.id = 0;
}

void RL2D_SetAmbient(Color c)
{
    ambient = c;
    ambient.a = 255;
}

void RL2D_SetQuality(int levels)
{
    if (levels == quality) return;
    quality = (levels > 0) ? levels : 0;
    UnloadTexture(grad);
    grad = RLC_GenGradient(quality);
}

void RL2D_SetTrail(float persistence)
{
    if (persistence <= 0.0f) grid.decay = 0;
    else {
        grid.decay = (int)(persistence * 256.0f);
        if (grid.decay > 250) grid.decay = 250;
    }
}

static int find_free(void)
{
    for (int i = 0; i < RL_MAX_LIGHTS; i++)
        if (!lights[i].active) return i;
    return -1;
}

int RL2D_AddLight(Vector2 pos, float radius, Color color, float intensity)
{
    return RL2D_AddTorch(pos, radius, color, intensity, 0.0f);
}

int RL2D_AddTorch(Vector2 pos, float radius, Color color, float intensity, float flicker)
{
    int id = find_free();
    if (id < 0) return -1;
    lights[id] = (RLLight){
        .active = true, .x = pos.x, .y = pos.y,
        .radius = radius, .color = color, .intensity = intensity,
        .flicker = flicker, .flickerSpeed = 3.0f, .seed = (float)(id * 17)
    };
    return id;
}

void RL2D_RemoveLight(int id)
{
    if (id >= 0 && id < RL_MAX_LIGHTS) lights[id].active = false;
}

void RL2D_ClearLights(void)
{
    for (int i = 0; i < RL_MAX_LIGHTS; i++) lights[i].active = false;
}

RLLight *RL2D_Get(int id)
{
    if (id < 0 || id >= RL_MAX_LIGHTS) return 0;
    return &lights[id];
}

void RL2D_Composite(void)
{
    RLC_Frame(&grid);

    float t = (float)GetTime();
    for (int i = 0; i < RL_MAX_LIGHTS; i++) {
        RLLight *l = &lights[i];
        if (!l->active) continue;
        float r = l->radius * RLC_Flicker(l, t) * scale;
        RLC_Splat(&grid, l->x * scale, l->y * scale, r, l->color, l->intensity, 0.0f);
    }

    RLC_Quantize(&grid, quality);
    RLC_PackVeil(&grid, ambient, rgba);
    UpdateTexture(veil, rgba);

    // capa 1: velo de oscuridad (blending alpha, universal)
    DrawTexturePro(veil,
                   (Rectangle){ 0, 0, (float)grid.w, (float)grid.h },
                   (Rectangle){ 0, 0, (float)screenW, (float)screenH },
                   (Vector2){ 0, 0 }, 0.0f, WHITE);

    // capa 2: brillo de color por luz (suma aditiva, estilo SNES)
    if (RL2D_GLOW > 0.0f) {
        BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 0; i < RL_MAX_LIGHTS; i++) {
                RLLight *l = &lights[i];
                if (!l->active) continue;
                float r = l->radius * RLC_Flicker(l, t);
                float s = (2.0f * r) / (float)RL_GRAD_SIZE;
                float size = (float)RL_GRAD_SIZE * s;
                Color tint = l->color;
                int a = (int)(l->intensity * RL2D_GLOW * 255.0f);
                tint.a = (unsigned char)((a > 255) ? 255 : a);
                DrawTexturePro(grad,
                               (Rectangle){ 0, 0, (float)RL_GRAD_SIZE, (float)RL_GRAD_SIZE },
                               (Rectangle){ l->x, l->y, size, size },
                               (Vector2){ size / 2, size / 2 }, 0.0f, tint);
            }
        EndBlendMode();
    }
}
