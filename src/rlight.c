// rlight v0.2 — implementacion. Ver rlight.h y docs/ANALISIS-RETRO.md.
//
// Pila retro en dos capas (LttP + SNES):
//   1. Velo de oscuridad: lightmap de baja resolucion calculado en CPU
//      (rejilla de niveles), dibujado con blending alpha normal. Oscuridad
//      global = color ambiente; cada luz recorta la oscuridad radialmente.
//   2. Brillo de color: sprite de degradado radial precalculado por luz,
//      dibujado con BLEND_ADDITIVE (el modo de suma de SNES).
//
// Sin FBO, sin shaders, un solo buffer CPU de mapW*mapH bytes reutilizado.
// Por que no multiply: el renderer GL por software (rlsw) no aplica
// BLEND_MULTIPLIED ni factores personalizados; el velo alpha es la tecnica
// retro autentica y corre igual en cualquier renderer.

#include "rlight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef RL_GLOW
#define RL_GLOW 0.4f // fuerza del brillo aditivo de color (0 = sin brillo)
#endif

#define RL_GRAD_SIZE 256

static RLLightEngine eng;

static float darkness_of(Color c)
{
    int m = c.r;
    if (c.g > m) m = c.g;
    if (c.b > m) m = c.b;
    return 1.0f - (float)m / 255.0f;
}

static void rebuild_gradient(void)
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
            v = v * v; // caida cuadratica: brillo concentrado en el nucleo
            if (eng.quality > 0) {
                v = ceilf(v * (float)eng.quality) / (float)eng.quality;
                if (v > 1.0f) v = 1.0f;
            }
            px[y*RL_GRAD_SIZE + x] = (Color){ 255, 255, 255, (unsigned char)(v * 255.0f) };
        }
    }

    if (eng.grad.id != 0) UnloadTexture(eng.grad);
    eng.grad = LoadTextureFromImage(img);
    UnloadImage(img);
}

void RL_Init(int screenW, int screenH, float scale, Color ambient)
{
    eng.screenW = screenW;
    eng.screenH = screenH;
    eng.scale = (scale > 0.0f) ? scale : 0.25f;
    eng.mapW = (int)(screenW * eng.scale);
    eng.mapH = (int)(screenH * eng.scale);
    eng.ambient = ambient;
    eng.ambient.a = 255;
    eng.quality = 0;
    eng.darkness = darkness_of(ambient);
    eng.levels = (unsigned char *)malloc(eng.mapW * eng.mapH);
    memset(eng.levels, 0, eng.mapW * eng.mapH);
    eng.img.data = 0;
    eng.grad.id = 0;
    for (int i = 0; i < RL_MAX_LIGHTS; i++) eng.lights[i] = (RLLight){0};

    eng.img.width = eng.mapW;
    eng.img.height = eng.mapH;
    eng.img.mipmaps = 1;
    eng.img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    eng.img.data = malloc(eng.mapW * eng.mapH * 4);
    eng.map = LoadTextureFromImage(eng.img);
    SetTextureFilter(eng.map, TEXTURE_FILTER_POINT); // bloques retro al escalar

    rebuild_gradient();
}

void RL_Shutdown(void)
{
    if (eng.map.id != 0) UnloadTexture(eng.map);
    if (eng.grad.id != 0) UnloadTexture(eng.grad);
    free(eng.levels);
    free(eng.img.data);
    eng.map.id = 0;
    eng.grad.id = 0;
    eng.levels = 0;
    eng.img.data = 0;
}

void RL_SetAmbient(Color c)
{
    eng.ambient = c;
    eng.ambient.a = 255;
    eng.darkness = darkness_of(c);
}

void RL_SetQuality(int levels)
{
    levels = (levels > 0) ? levels : 0;
    if (levels == eng.quality) return;
    eng.quality = levels;
    rebuild_gradient();
}

static int find_free_slot(void)
{
    for (int i = 0; i < RL_MAX_LIGHTS; i++)
        if (!eng.lights[i].active) return i;
    return -1;
}

int RL_AddLight(Vector2 pos, float radius, Color color, float intensity)
{
    return RL_AddTorch(pos, radius, color, intensity, 0.0f);
}

int RL_AddTorch(Vector2 pos, float radius, Color color, float intensity, float flicker)
{
    int id = find_free_slot();
    if (id < 0) return -1;
    eng.lights[id] = (RLLight){
        .active = true,
        .pos = pos,
        .radius = radius,
        .color = color,
        .intensity = intensity,
        .flicker = flicker,
        .flickerSpeed = 3.0f,
        .seed = (float)(id * 17),
    };
    return id;
}

void RL_RemoveLight(int id)
{
    if (id >= 0 && id < RL_MAX_LIGHTS) eng.lights[id].active = false;
}

void RL_ClearLights(void)
{
    for (int i = 0; i < RL_MAX_LIGHTS; i++) eng.lights[i].active = false;
}

RLLight *RL_Get(int id)
{
    if (id < 0 || id >= RL_MAX_LIGHTS) return 0;
    return &eng.lights[id];
}

Texture2D RL_GetMapTexture(void)
{
    return eng.map;
}

void RL_Composite(void)
{
    const int mw = eng.mapW, mh = eng.mapH;
    unsigned char *levels = eng.levels;
    memset(levels, 0, mw * mh);

    // 1. niveles de luz acumulados en la rejilla (CPU, low-res)
    for (int li = 0; li < RL_MAX_LIGHTS; li++) {
        RLLight *l = &eng.lights[li];
        if (!l->active) continue;

        float flick = 1.0f;
        if (l->flicker > 0.0f) {
            float t = (float)GetTime() * l->flickerSpeed + l->seed;
            flick = 1.0f + l->flicker * (sinf(t) * 0.6f + sinf(t * 2.7f) * 0.4f);
        }
        float r = l->radius * flick * eng.scale;
        float cx = l->pos.x * eng.scale;
        float cy = l->pos.y * eng.scale;
        float inten = l->intensity;

        int x0 = (int)(cx - r); if (x0 < 0) x0 = 0;
        int y0 = (int)(cy - r); if (y0 < 0) y0 = 0;
        int x1 = (int)(cx + r) + 1; if (x1 > mw) x1 = mw;
        int y1 = (int)(cy + r) + 1; if (y1 > mh) y1 = mh;
        float rr = r * r;

        for (int y = y0; y < y1; y++) {
            float dy = (float)y + 0.5f - cy;
            unsigned char *row = levels + y * mw;
            for (int x = x0; x < x1; x++) {
                float dx = (float)x + 0.5f - cx;
                float d2 = dx*dx + dy*dy;
                if (d2 >= rr) continue;
                float v = (1.0f - sqrtf(d2) / r) * inten; // caida lineal
                int nv = row[x] + (int)(v * 255.0f);
                row[x] = (unsigned char)((nv > 255) ? 255 : nv);
            }
        }
    }

    // 2. empaqueta el velo: rgb = ambiente, a = oscuridad restante
    unsigned char *px = (unsigned char *)eng.img.data;
    float dark = eng.darkness * 255.0f;
    for (int i = 0; i < mw * mh; i++) {
        float level = (float)levels[i] / 255.0f;
        if (eng.quality > 0) {
            level = ceilf(level * (float)eng.quality) / (float)eng.quality;
            if (level > 1.0f) level = 1.0f;
        }
        px[i*4 + 0] = eng.ambient.r;
        px[i*4 + 1] = eng.ambient.g;
        px[i*4 + 2] = eng.ambient.b;
        px[i*4 + 3] = (unsigned char)(dark * (1.0f - level));
    }
    UpdateTexture(eng.map, eng.img.data);

    // 3. velo de oscuridad sobre la escena (blending alpha, universal)
    DrawTexturePro(eng.map,
                   (Rectangle){ 0, 0, (float)mw, (float)mh },
                   (Rectangle){ 0, 0, (float)eng.screenW, (float)eng.screenH },
                   (Vector2){ 0, 0 }, 0.0f, WHITE);

    // 4. brillo de color por luz (suma aditiva, estilo SNES)
    if (RL_GLOW > 0.0f) {
        BeginBlendMode(BLEND_ADDITIVE);
            for (int li = 0; li < RL_MAX_LIGHTS; li++) {
                RLLight *l = &eng.lights[li];
                if (!l->active) continue;

                float flick = 1.0f;
                if (l->flicker > 0.0f) {
                    float t = (float)GetTime() * l->flickerSpeed + l->seed;
                    flick = 1.0f + l->flicker * (sinf(t) * 0.6f + sinf(t * 2.7f) * 0.4f);
                }
                float r = l->radius * flick;
                float s = (2.0f * r) / (float)RL_GRAD_SIZE;
                Color tint = l->color;
                int a = (int)(l->intensity * RL_GLOW * 255.0f);
                tint.a = (unsigned char)((a > 255) ? 255 : a);
                DrawTexturePro(eng.grad,
                               (Rectangle){ 0, 0, (float)RL_GRAD_SIZE, (float)RL_GRAD_SIZE },
                               (Rectangle){ l->pos.x, l->pos.y, (float)RL_GRAD_SIZE * s, (float)RL_GRAD_SIZE * s },
                               (Vector2){ (float)RL_GRAD_SIZE * s / 2, (float)RL_GRAD_SIZE * s / 2 },
                               0.0f, tint);
            }
        EndBlendMode();
    }
}
