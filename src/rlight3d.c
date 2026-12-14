// rlight3d v0.3 — implementacion. Ver rlight3d.h y docs/ANALISIS-RETRO.md.

#include "rlight3d.h"

#include <raymath.h>

#include <stdlib.h>
#include <string.h>

static RLGrid grid;
static float minX, minZ, cellSize;
static int gw, gh;
static Color ambient;
static int quality;
static unsigned char *rgba;
static Texture2D pool;
static Texture2D grad;
static Mesh plane;
static Material mat;
static RLLight lights[RL_MAX_LIGHTS];

static float darkness_of(Color c)
{
    int m = c.r;
    if (c.g > m) m = c.g;
    if (c.b > m) m = c.b;
    return 1.0f - (float)m / 255.0f;
}

static float darkness;

void RL3D_Init(float ax, float az, float bx, float bz, int cells, Color amb)
{
    minX = ax;
    minZ = az;
    ambient = amb;
    ambient.a = 255;
    darkness = darkness_of(ambient);
    quality = 0;

    cellSize = (bx - ax) / (float)cells;
    gw = cells;
    gh = (int)((bz - az) / cellSize);
    RLC_InitGrid(&grid, gw, gh);
    rgba = (unsigned char *)malloc(gw * gh * 4);
    memset(rgba, 0, gw * gh * 4);

    Image img = {
        .data = rgba, .width = gw, .height = gh,
        .mipmaps = 1, .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
    };
    pool = LoadTextureFromImage(img);
    SetTextureFilter(pool, TEXTURE_FILTER_POINT);

    plane = GenMeshPlane(bx - ax, bz - az, 1, 1);
    mat = LoadMaterialDefault();
    SetMaterialTexture(&mat, MATERIAL_MAP_DIFFUSE, pool);

    grad = RLC_GenGradient(quality);
    for (int i = 0; i < RL_MAX_LIGHTS; i++) lights[i] = (RLLight){0};
}

void RL3D_Shutdown(void)
{
    UnloadMaterial(mat);
    UnloadMesh(plane);
    UnloadTexture(pool);
    UnloadTexture(grad);
    RLC_FreeGrid(&grid);
    free(rgba);
    rgba = 0;
    pool.id = 0;
    grad.id = 0;
}

void RL3D_SetAmbient(Color c)
{
    ambient = c;
    ambient.a = 255;
    darkness = darkness_of(ambient);
}

void RL3D_SetQuality(int levels)
{
    if (levels == quality) return;
    quality = (levels > 0) ? levels : 0;
    UnloadTexture(grad);
    grad = RLC_GenGradient(quality);
}

void RL3D_SetTrail(float persistence)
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

int RL3D_AddLight(Vector3 pos, float radius, Color color, float intensity)
{
    return RL3D_AddTorch(pos, radius, color, intensity, 0.0f);
}

int RL3D_AddTorch(Vector3 pos, float radius, Color color, float intensity, float flicker)
{
    int id = find_free();
    if (id < 0) return -1;
    lights[id] = (RLLight){
        .active = true, .x = pos.x, .y = pos.y, .z = pos.z,
        .radius = radius, .color = color, .intensity = intensity,
        .flicker = flicker, .flickerSpeed = 3.0f, .seed = (float)(id * 17)
    };
    return id;
}

void RL3D_RemoveLight(int id)
{
    if (id >= 0 && id < RL_MAX_LIGHTS) lights[id].active = false;
}

void RL3D_ClearLights(void)
{
    for (int i = 0; i < RL_MAX_LIGHTS; i++) lights[i].active = false;
}

RLLight *RL3D_Get(int id)
{
    if (id < 0 || id >= RL_MAX_LIGHTS) return 0;
    return &lights[id];
}

void RL3D_ApplyFloor(void)
{
    RLC_Frame(&grid);

    float t = (float)GetTime();
    for (int i = 0; i < RL_MAX_LIGHTS; i++) {
        RLLight *l = &lights[i];
        if (!l->active) continue;
        float r = l->radius * RLC_Flicker(l, t) / cellSize;
        float cx = (l->x - minX) / cellSize - 0.5f;
        float cz = (l->z - minZ) / cellSize - 0.5f;
        float dy = l->y / cellSize; // altura sobre el plano, en celdas
        RLC_Splat(&grid, cx, cz, r, l->color, l->intensity, dy);
    }

    RLC_Quantize(&grid, quality);
    RLC_PackGlow(&grid, rgba, RL3D_POOL_GAIN);
    UpdateTexture(pool, rgba);

    SetMaterialTexture(&mat, MATERIAL_MAP_DIFFUSE, pool);
    BeginBlendMode(BLEND_ADDITIVE);
        DrawMesh(plane, mat, MatrixTranslate(
            minX + (float)gw * cellSize / 2, 0.01f,
            minZ + (float)gh * cellSize / 2));
    EndBlendMode();
}

void RL3D_ApplyGlows(Camera cam)
{
    if (RL3D_GLOW <= 0.0f) return;
    float t = (float)GetTime();
    BeginBlendMode(BLEND_ADDITIVE);
        for (int i = 0; i < RL_MAX_LIGHTS; i++) {
            RLLight *l = &lights[i];
            if (!l->active) continue;
            float r = l->radius * RLC_Flicker(l, t);
            Color tint = l->color;
            int a = (int)(l->intensity * RL3D_GLOW * 255.0f);
            tint.a = (unsigned char)((a > 255) ? 255 : a);
            DrawBillboard(cam, grad,
                          (Vector3){ l->x, l->y, l->z }, 2.0f * r, tint);
        }
    EndBlendMode();
}

void RL3D_ApplyVeil(void)
{
    Color c = ambient;
    c.a = (unsigned char)(darkness * RL3D_VEIL * 255.0f);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), c);
}
