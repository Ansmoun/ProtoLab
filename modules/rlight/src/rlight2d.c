// rlight2d v0.4 — implementacion. Ver rlight2d.h y docs/ENGINE.md.

#include "rlight2d.h"

#include <math.h>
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
static int smooth;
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
    smooth = 1;
    SetTextureFilter(veil, TEXTURE_FILTER_BILINEAR); // lightmap suave (Diablo)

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

void RL2D_SetSmooth(bool on)
{
    smooth = on;
    SetTextureFilter(veil, on ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT);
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
        .flicker = flicker, .flickerSpeed = 3.0f, .seed = (float)(id * 17),
        .type = RL_LIGHT_POINT, .blocked = true, .owner = -1,
        .dirx = 1.0f, .diry = 0.0f, .aperture = 0.5f
    };
    return id;
}

void RL2D_RemoveLight(int id)
{
    if (id >= 0 && id < RL_MAX_LIGHTS) lights[id].active = false;
}

void RL2D_ClearLights(void)
{
    for (int i = 0; i < RL_MAX_LIGHTS; i++) lights[i] = (RLLight){0};
}

RLLight *RL2D_Get(int id)
{
    if (id < 0 || id >= RL_MAX_LIGHTS) return 0;
    return &lights[id];
}

void RL2D_Move(int id, Vector2 pos)
{
    RLLight *l = RL2D_Get(id);
    if (l) { l->x = pos.x; l->y = pos.y; }
}

void RL2D_Fade(int id, float target, float dur)
{
    RLLight *l = RL2D_Get(id);
    if (l) RLC_Fade(l, target, dur, (float)GetTime());
}

void RL2D_PlayStyle(int id, const char *style, float fps)
{
    RLLight *l = RL2D_Get(id);
    if (l) { l->style = style; l->styleFps = (fps > 0.0f) ? fps : 10.0f; }
}

void RL2D_SetSpot(int id, Vector2 dir, float apertureRad)
{
    RLLight *l = RL2D_Get(id);
    if (!l) return;
    float len = sqrtf(dir.x*dir.x + dir.y*dir.y);
    if (len < 0.0001f) len = 1.0f;
    l->type = RL_LIGHT_SPOT;
    l->dirx = dir.x / len;
    l->diry = dir.y / len;
    l->aperture = apertureRad;
}

void RL2D_SetPoint(int id)
{
    RLLight *l = RL2D_Get(id);
    if (l) l->type = RL_LIGHT_POINT;
}

void RL2D_SetOwner(int id, int owner)
{
    RLLight *l = RL2D_Get(id);
    if (l) l->owner = owner;
}

void RL2D_SetBlocked(int id, bool blocked)
{
    RLLight *l = RL2D_Get(id);
    if (l) l->blocked = blocked;
}

void RL2D_CarveOccluder(Rectangle r)
{
    int x0 = (int)(r.x * scale); if (x0 < 0) x0 = 0;
    int y0 = (int)(r.y * scale); if (y0 < 0) y0 = 0;
    int x1 = (int)((r.x + r.width) * scale) + 1; if (x1 > grid.w) x1 = grid.w;
    int y1 = (int)((r.y + r.height) * scale) + 1; if (y1 > grid.h) y1 = grid.h;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
            RLC_SetOcc(&grid, x, y, 1);
}

void RL2D_ClearOccluders(void)
{
    RLC_ClearOcc(&grid);
}

void RL2D_ApplyDarkness(void)
{
    float t = (float)GetTime();
    float dt = GetFrameTime();

    RLC_Frame(&grid);
    for (int i = 0; i < RL_MAX_LIGHTS; i++) {
        RLLight *l = &lights[i];
        if (!l->active) continue;
        RLC_LightTick(l, dt);

        float r = l->radius * RLC_Flicker(l, t) * scale;
        RLC_SplatInfo si = {
            .cx = l->x * scale, .cy = l->y * scale, .r = r, .dy = 0.0f,
            .type = l->type, .dirx = l->dirx, .diry = l->diry, .cosAp = cosf(l->aperture),
            .color = l->color, .intensity = RLC_Effective(l, t),
            .ignoreOcc = !l->blocked, .selfR = l->selfR * scale,
        };
        RLC_Splat(&grid, &si);
    }

    RLC_Quantize(&grid, quality);
    RLC_PackVeil(&grid, ambient, rgba);
    UpdateTexture(veil, rgba);

    DrawTexturePro(veil,
                   (Rectangle){ 0, 0, (float)grid.w, (float)grid.h },
                   (Rectangle){ 0, 0, (float)screenW, (float)screenH },
                   (Vector2){ 0, 0 }, 0.0f, WHITE);
}

void RL2D_ApplyGlows(void)
{
    if (RL2D_GLOW <= 0.0f) return;
    float t = (float)GetTime();
    BeginBlendMode(BLEND_ADDITIVE);
        for (int i = 0; i < RL_MAX_LIGHTS; i++) {
            RLLight *l = &lights[i];
            if (!l->active) continue;
            float eff = RLC_Effective(l, t);
            if (eff <= 0.01f) continue;
            float r = l->radius * RLC_Flicker(l, t);
            float s = (2.0f * r) / (float)RL_GRAD_SIZE;
            float size = (float)RL_GRAD_SIZE * s;
            Color tint = l->color;
            int a = (int)(eff * RL2D_GLOW * 255.0f);
            tint.a = (unsigned char)((a > 255) ? 255 : a);
            DrawTexturePro(grad,
                           (Rectangle){ 0, 0, (float)RL_GRAD_SIZE, (float)RL_GRAD_SIZE },
                           (Rectangle){ l->x, l->y, size, size },
                           (Vector2){ size / 2, size / 2 }, 0.0f, tint);
        }
    EndBlendMode();
}

void RL2D_Composite(void)
{
    RL2D_ApplyDarkness();
    RL2D_ApplyGlows();
}
