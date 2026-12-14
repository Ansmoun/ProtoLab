// rlight3d v0.4 — implementacion. Ver rlight3d.h y docs/MOTOR.md.

#include "rlight3d.h"

#include <raymath.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

static RLGrid grid;
static float minX, minZ, cellSize;
static int gw, gh;
static Color ambient;
static float darkness;
static int quality;
static unsigned char *rgba;
static Texture2D pool;
static Texture2D grad;
static Mesh plane;
static Material mat;
static int smooth;
static float veilFrac;
static RLLight lights[RL_MAX_LIGHTS];

static float darkness_of(Color c)
{
    int m = c.r;
    if (c.g > m) m = c.g;
    if (c.b > m) m = c.b;
    return 1.0f - (float)m / 255.0f;
}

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
    smooth = 1;
    veilFrac = RL3D_VEIL;
    SetTextureFilter(pool, TEXTURE_FILTER_BILINEAR); // lightmap suave (Diablo)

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

void RL3D_SetVeil(float frac)
{
    veilFrac = frac;
    if (veilFrac < 0.0f) veilFrac = 0.0f;
    if (veilFrac > 1.0f) veilFrac = 1.0f;
}

void RL3D_SetSmooth(bool on)
{
    smooth = on;
    SetTextureFilter(pool, on ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT);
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
        .flicker = flicker, .flickerSpeed = 3.0f, .seed = (float)(id * 17),
        .type = RL_LIGHT_POINT, .blocked = true, .owner = -1,
        .dirx = 1.0f, .diry = 0.0f, .aperture = 0.5f
    };
    return id;
}

void RL3D_RemoveLight(int id)
{
    if (id >= 0 && id < RL_MAX_LIGHTS) lights[id].active = false;
}

void RL3D_ClearLights(void)
{
    for (int i = 0; i < RL_MAX_LIGHTS; i++) lights[i] = (RLLight){0};
}

RLLight *RL3D_Get(int id)
{
    if (id < 0 || id >= RL_MAX_LIGHTS) return 0;
    return &lights[id];
}

void RL3D_Move(int id, Vector3 pos)
{
    RLLight *l = RL3D_Get(id);
    if (l) { l->x = pos.x; l->y = pos.y; l->z = pos.z; }
}

void RL3D_Fade(int id, float target, float dur)
{
    RLLight *l = RL3D_Get(id);
    if (l) RLC_Fade(l, target, dur, (float)GetTime());
}

void RL3D_PlayStyle(int id, const char *style, float fps)
{
    RLLight *l = RL3D_Get(id);
    if (l) { l->style = style; l->styleFps = (fps > 0.0f) ? fps : 10.0f; }
}

void RL3D_SetSpot(int id, Vector3 dir, float apertureRad)
{
    RLLight *l = RL3D_Get(id);
    if (!l) return;
    float len = sqrtf(dir.x*dir.x + dir.z*dir.z);
    if (len < 0.0001f) len = 1.0f;
    l->type = RL_LIGHT_SPOT;
    l->dirx = dir.x / len;
    l->diry = dir.z / len;
    l->aperture = apertureRad;
    l->aperture = apertureRad;
}

void RL3D_SetPoint(int id)
{
    RLLight *l = RL3D_Get(id);
    if (l) l->type = RL_LIGHT_POINT;
}

void RL3D_SetOwner(int id, int owner)
{
    RLLight *l = RL3D_Get(id);
    if (l) l->owner = owner;
}

void RL3D_SetBlocked(int id, bool blocked)
{
    RLLight *l = RL3D_Get(id);
    if (l) l->blocked = blocked;
}

void RL3D_CarveColumn(float x, float z, float w, float d)
{
    int x0 = (int)((x - w/2 - minX) / cellSize); if (x0 < 0) x0 = 0;
    int z0 = (int)((z - d/2 - minZ) / cellSize); if (z0 < 0) z0 = 0;
    int x1 = (int)((x + w/2 - minX) / cellSize) + 1; if (x1 > gw) x1 = gw;
    int z1 = (int)((z + d/2 - minZ) / cellSize) + 1; if (z1 > gh) z1 = gh;
    for (int zz = z0; zz < z1; zz++)
        for (int xx = x0; xx < x1; xx++)
            RLC_SetOcc(&grid, xx, zz, 1);
}

void RL3D_ClearOccluders(void)
{
    RLC_ClearOcc(&grid);
}

void RL3D_ApplyFloor(void)
{
    float t = (float)GetTime();
    float dt = GetFrameTime();

    RLC_Frame(&grid);
    for (int i = 0; i < RL_MAX_LIGHTS; i++) {
        RLLight *l = &lights[i];
        if (!l->active) continue;
        RLC_Tick(l, dt);

        RLC_SplatInfo si = {
            .cx = (l->x - minX) / cellSize - 0.5f,
            .cy = (l->z - minZ) / cellSize - 0.5f,
            .r = l->radius * RLC_Flicker(l, t) / cellSize,
            .dy = l->y / cellSize,
            .type = l->type, .dirx = l->dirx, .diry = l->diry, .cosAp = cosf(l->aperture),
            .color = l->color, .intensity = RLC_Effective(l, t),
            .ignoreOcc = !l->blocked, .selfR = l->selfR / cellSize,
        };
        RLC_Splat(&grid, &si);
    }

    RLC_Quantize(&grid, quality);
    RLC_PackGlow(&grid, rgba, RL3D_POOL_GAIN);
    UpdateTexture(pool, rgba);

    SetMaterialTexture(&mat, MATERIAL_MAP_DIFFUSE, pool);
    BeginBlendMode(BLEND_ADDITIVE);
        DrawMesh(plane, mat, MatrixTranslate(
            minX + (float)gw * cellSize / 2, 0.04f,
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
            float eff = RLC_Effective(l, t);
            if (eff <= 0.01f) continue;
            float r = l->radius * RLC_Flicker(l, t);
            Color tint = l->color;
            int a = (int)(eff * RL3D_GLOW * 255.0f);
            tint.a = (unsigned char)((a > 255) ? 255 : a);
            DrawBillboard(cam, grad,
                          (Vector3){ l->x, l->y, l->z }, 2.0f * r, tint);
        }
    EndBlendMode();
}

void RL3D_ApplyVeil(void)
{
    Color c = ambient;
    c.a = (unsigned char)(darkness * veilFrac * 255.0f);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), c);
}
