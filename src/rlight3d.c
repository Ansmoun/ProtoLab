// rlight3d v0.4 — implementacion. Ver rlight3d.h y docs/MOTOR.md.

#include "rlight3d.h"

#include <raymath.h>
#include <rlgl.h>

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
static unsigned char *bloomA, *bloomB; // planos RGB del bloom (blur separable)
static unsigned char *shadowF; // factor de sombra por celda (255 = sin sombra)
static float *covRow;          // acumulador de cobertura por celda (scanline)
static int lightsTicked;       // 1 si ApplyShadows ya avanzo los relojes
static int smooth;
static float veilFrac;
static RLLight lights[RL_MAX_LIGHTS];

// formas que proyectan sombra (Blinn): se re-proyectan por luz cada frame
typedef struct {
    int type; // 0 = caja (AABB), 1 = esfera
    Vector3 c;
    Vector3 half;
    float r;
} RLShadow;
static RLShadow shadows[RL3D_MAX_SHADOWS];
static int nShadows;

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

    bloomA = (unsigned char *)calloc(gw * gh, 3);
    bloomB = (unsigned char *)calloc(gw * gh, 3);
    shadowF = (unsigned char *)malloc(gw * gh);
    memset(shadowF, 255, gw * gh);
    covRow = (float *)calloc(gw, sizeof(float));
    lightsTicked = 0;
    nShadows = 0;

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
    free(bloomA);
    free(bloomB);
    free(shadowF);
    free(covRow);
    rgba = 0;
    covRow = 0;
    bloomA = bloomB = 0;
    shadowF = 0;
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

static void apply_bloom(void);

void RL3D_ApplyFloor(void)
{
    float t = (float)GetTime();
    float dt = GetFrameTime();

    RLC_Frame(&grid);
    for (int i = 0; i < RL_MAX_LIGHTS; i++) {
        RLLight *l = &lights[i];
        if (!l->active) continue;
        if (!lightsTicked) RLC_Tick(l, dt); // ya tickeadas por ApplyShadows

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

    for (int i = 0; i < gw * gh; i++) { // sombras horneadas en el lightmap (CPU)
        unsigned char f = shadowF[i];
        if (f < 255) {
            grid.cr[i] = (unsigned char)((grid.cr[i] * f) / 255);
            grid.cg[i] = (unsigned char)((grid.cg[i] * f) / 255);
            grid.cb[i] = (unsigned char)((grid.cb[i] * f) / 255);
        }
    }
    lightsTicked = 0;

    RLC_Quantize(&grid, quality);
    RLC_PackGlow(&grid, rgba, RL3D_POOL_GAIN);
    apply_bloom(); // el bloom se SUMA dentro del rgba del pool (1 textura, 1 upload)
    UpdateTexture(pool, rgba);

    SetMaterialTexture(&mat, MATERIAL_MAP_DIFFUSE, pool);
    BeginBlendMode(BLEND_ADDITIVE);
        rlDisableDepthMask(); // quad transparente: no deja profundidad
        DrawMesh(plane, mat, MatrixTranslate(
            minX + (float)gw * cellSize / 2, 0.04f,
            minZ + (float)gh * cellSize / 2));
        rlEnableDepthMask();
    EndBlendMode();
    rlSetTexture(rlGetTextureIdDefault()); // primitivos crudos no hereden el lightmap
}

// ---- sombras proyectadas planares (Blinn 1988) -----------------------------

void RL3D_ClearShadows(void) { nShadows = 0; }

void RL3D_AddShadowBox(Vector3 center, Vector3 half)
{
    if (nShadows >= RL3D_MAX_SHADOWS) return;
    shadows[nShadows++] = (RLShadow){ .type = 0, .c = center, .half = half };
}

void RL3D_AddShadowSphere(Vector3 center, float radius)
{
    if (nShadows >= RL3D_MAX_SHADOWS) return;
    shadows[nShadows++] = (RLShadow){ .type = 1, .c = center, .r = radius };
}

// proyecta un punto del mundo al plano y=0 desde la luz (l arriba del punto)
static int project_ground(Vector3 p, Vector3 l, Vector2 *out)
{
    if (p.y >= l.y - 0.05f) return 0; // encima de la luz: no proyecta
    float k = l.y / (l.y - p.y);
    out->x = l.x + (p.x - l.x) * k;
    out->y = l.z + (p.z - l.z) * k;
    return 1;
}

// hull convexo 2D (monotone chain); devuelve el numero de puntos del hull
static int hull2d(Vector2 *pts, int n, Vector2 *out)
{
    if (n < 3) return 0;
    for (int i = 1; i < n; i++)
        if (pts[i].x < pts[0].x || (pts[i].x == pts[0].x && pts[i].y < pts[0].y)) {
            Vector2 t = pts[0]; pts[0] = pts[i]; pts[i] = t;
        }
    // orden por angulo respecto a pts[0]
    for (int i = 1; i < n; i++)
        for (int j = i + 1; j < n; j++) {
            float ay = pts[i].y - pts[0].y, ax = pts[i].x - pts[0].x;
            float by = pts[j].y - pts[0].y, bx = pts[j].x - pts[0].x;
            float cross = ax * by - ay * bx;
            if (cross < 0 || (cross == 0 && ax * ax + ay * ay > bx * bx + by * by)) {
                Vector2 t = pts[i]; pts[i] = pts[j]; pts[j] = t;
            }
        }
    int m = 0;
    for (int i = 0; i < n; i++) {
        while (m >= 2) {
            Vector2 a = out[m - 2], b = out[m - 1];
            if ((b.x - a.x) * (pts[i].y - a.y) - (b.y - a.y) * (pts[i].x - a.x) <= 0) m--;
            else break;
        }
        out[m++] = pts[i];
    }
    return m;
}

// relleno por SCANLINE (retro: Doom/BSP ya lo hacian asi). Hull convexo ->
// una sola interseccion por linea de muestreo; 2 lineas por celda dan
// cobertura continua (borde con rampa) a coste O(filas x aristas + celdas).
static void fill_hull_factor(Vector2 *h, int n, unsigned char f)
{
    float hx0 = h[0].x, hx1 = h[0].x, hz0 = h[0].y, hz1 = h[0].y;
    for (int i = 1; i < n; i++) {
        if (h[i].x < hx0) hx0 = h[i].x;
        if (h[i].x > hx1) hx1 = h[i].x;
        if (h[i].y < hz0) hz0 = h[i].y;
        if (h[i].y > hz1) hz1 = h[i].y;
    }
    int j0 = (int)((hz0 - minZ) / cellSize) - 1;
    int j1 = (int)((hz1 - minZ) / cellSize) + 1;
    if (j0 < 0) j0 = 0;
    if (j1 > gh - 1) j1 = gh - 1;

    for (int j = j0; j <= j1; j++) {
        float zc = minZ + (j + 0.5f) * cellSize;
        int spanI0 = gw, spanI1 = -1;

        for (int line = 0; line < 2; line++) {
            float z = zc + (line ? 0.25f : -0.25f) * cellSize;
            float cx0 = 0, cx1 = 0;
            int hits = 0;
            for (int e = 0; e < n; e++) {
                Vector2 a = h[e], b = h[(e + 1) % n];
                float da = a.y - z, db = b.y - z;
                if ((da > 0) == (db > 0)) continue;
                float t = da / (da - db);
                float x = a.x + t * (b.x - a.x);
                if (hits == 0) { cx0 = cx1 = x; }
                else { if (x < cx0) cx0 = x; if (x > cx1) cx1 = x; }
                hits++;
            }
            if (hits < 2) continue;

            int ia = (int)((cx0 - minX) / cellSize);
            int ib = (int)((cx1 - minX) / cellSize);
            if (ia < 0) ia = 0;
            if (ib > gw - 1) ib = gw - 1;
            for (int i = ia; i <= ib; i++) {
                // solape real del intervalo [cx0,cx1] con la celda [xa,xa+cs]
                float xa = minX + i * cellSize;
                float lo = (cx0 > xa) ? cx0 : xa;
                float hi = (cx1 < xa + cellSize) ? cx1 : (xa + cellSize);
                float ovl = hi - lo;
                if (ovl < 0) ovl = 0;
                if (ovl > cellSize) ovl = cellSize;
                covRow[i] += (ovl / cellSize) * 0.5f;
                if (i < spanI0) spanI0 = i;
                if (i > spanI1) spanI1 = i;
            }
        }
        if (spanI1 < 0) continue;
        for (int i = spanI0; i <= spanI1; i++) {
            if (covRow[i] > 0) {
                int idx = j * gw + i;
                unsigned char fc =
                    (unsigned char)(255 - covRow[i] * (255 - f));
                if (shadowF[idx] > fc) shadowF[idx] = fc;
                covRow[i] = 0;
            }
        }
    }
}

// sombras proyectadas planares (Blinn 1988) HORNEADAS en el lightmap: la
// silueta del oclusor se proyecta desde la luz al suelo y se rasteriza en la
// rejilla por CPU (como los decals horneados de PS2). Viaja DENTRO de la
// textura del charco: cero rutas nuevas de GPU, identico en todo driver.
void RL3D_ApplyShadows(Camera cam)
{
    (void)cam;
    memset(shadowF, 255, gw * gh);
    float t = (float)GetTime();
    float dt = GetFrameTime();
    lightsTicked = 1; // ApplyFloor no vuelve a tick: sombra y luz del MISMO frame

    for (int li = 0; li < RL_MAX_LIGHTS; li++) {
        RLLight *l = &lights[li];
        if (!l->active) continue;
        RLC_Tick(l, dt);
        float eff = RLC_Effective(l, t);
        if (eff <= 0.02f) continue;
        Vector3 lp = { l->x, l->y, l->z };
        unsigned char coreF = (unsigned char)((1.0f - 0.88f * eff) * 255.0f);
        unsigned char penF = (unsigned char)((1.0f - 0.47f * eff) * 255.0f);

        for (int si = 0; si < nShadows; si++) {
            RLShadow *s = &shadows[si];
            Vector2 raw[40], hull[40];
            int n = 0;
            if (s->type == 0) {
                for (int cx = -1; cx <= 1; cx += 2)
                    for (int cy = 0; cy <= 1; cy++)
                        for (int cz = -1; cz <= 1; cz += 2) {
                            Vector3 p = { s->c.x + cx * s->half.x,
                                          s->c.y + (cy ? s->half.y : -s->half.y),
                                          s->c.z + cz * s->half.z };
                            Vector2 q;
                            if (project_ground(p, lp, &q) && n < 40) raw[n++] = q;
                        }
            } else {
                // silueta de la esfera vista desde la luz -> cono -> elipse
                Vector3 v = { s->c.x - lp.x, s->c.y - lp.y, s->c.z - lp.z };
                float d = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
                if (d <= s->r + 0.05f) continue; // luz dentro de la esfera
                Vector3 vh = { v.x / d, v.y / d, v.z / d };
                Vector3 a = (fabsf(vh.y) < 0.9f)
                                ? (Vector3){ vh.z, 0, -vh.x }
                                : (Vector3){ 1, 0, 0 };
                {
                    float al = sqrtf(a.x * a.x + a.z * a.z);
                    a.x /= al; a.z /= al;
                }
                Vector3 b = { vh.y * a.z - vh.z * a.y,
                              vh.z * a.x - vh.x * a.z,
                              vh.x * a.y - vh.y * a.x };
                float k = -s->r / d;
                float w = s->r * sqrtf(1.0f - (s->r / d) * (s->r / d));
                for (int i = 0; i < 24; i++) {
                    float th = 6.2831f * (float)i / 24.0f;
                    Vector3 u = { k * vh.x + w * (cosf(th) * a.x + sinf(th) * b.x),
                                  k * vh.y + w * (cosf(th) * a.y + sinf(th) * b.y),
                                  k * vh.z + w * (cosf(th) * a.z + sinf(th) * b.z) };
                    Vector3 p = { s->c.x + s->r * u.x, s->c.y + s->r * u.y,
                                  s->c.z + s->r * u.z };
                    Vector2 q;
                    if (project_ground(p, lp, &q) && n < 40) raw[n++] = q;
                }
            }
            int m = hull2d(raw, n, hull);
            if (m < 3) continue;

            // penumbra: hull expandido >= 1.5 celdas desde el centroide
            Vector2 wide[40];
            float cx = 0, cz = 0;
            for (int i = 0; i < m; i++) { cx += hull[i].x; cz += hull[i].y; }
            cx /= m; cz /= m;
            for (int i = 0; i < m; i++) {
                float dx = hull[i].x - cx, dz = hull[i].y - cz;
                float dist = sqrtf(dx * dx + dz * dz);
                if (dist < 1e-4f) { wide[i] = hull[i]; continue; }
                // penumbra: 6% del radio del hull, minimo 1.5 celdas
                float e = 1.0f + ((0.06f * dist > 1.5f * cellSize)
                                      ? 0.06f
                                      : 1.5f * cellSize / dist);
                wide[i].x = cx + dx * e;
                wide[i].y = cz + dz * e;
            }
            fill_hull_factor(wide, m, penF);
            fill_hull_factor(hull, m, coreF);
        }
    }
}

// ---- bloom: umbral + box blur separable en la rejilla ----------------------

static void apply_bloom(void)
{
    int n = gw * gh;
    int thr = RL3D_BLOOM_THRESHOLD;

    for (int i = 0; i < n; i++) {
        float k = (grid.level[i] > thr)
                      ? (float)(grid.level[i] - thr) / (255.0f - thr)
                      : 0.0f;
        bloomA[i * 3 + 0] = (unsigned char)(grid.cr[i] * k);
        bloomA[i * 3 + 1] = (unsigned char)(grid.cg[i] * k);
        bloomA[i * 3 + 2] = (unsigned char)(grid.cb[i] * k);
    }

    // blur separable SOLO en el bounding box del halo (el bloom vive junto a
    // la luz; borrar 70k celdas por frame mataba al Celeron)
    int R = RL3D_BLOOM_RADIUS;
    int bx0 = gw, bx1 = -1, by0 = gh, by1 = -1;
    for (int y = 0; y < gh; y++)
        for (int x = 0; x < gw; x++)
            if (bloomA[(y * gw + x) * 3] | bloomA[(y * gw + x) * 3 + 1] |
                bloomA[(y * gw + x) * 3 + 2]) {
                if (x < bx0) bx0 = x;
                if (x > bx1) bx1 = x;
                if (y < by0) by0 = y;
                if (y > by1) by1 = y;
            }
    if (bx1 < 0) return;
    bx0 -= R; bx1 += R; by0 -= R; by1 += R;
    if (bx0 < 0) bx0 = 0;
    if (by0 < 0) by0 = 0;
    if (bx1 > gw - 1) bx1 = gw - 1;
    if (by1 > gh - 1) by1 = gh - 1;

    for (int y = by0; y <= by1; y++) {
        int row = y * gw;
        int sum[3] = { 0, 0, 0 };
        for (int dx = bx0 - R; dx <= bx0 + R; dx++) {
            int xx = dx < 0 ? 0 : (dx >= gw ? gw - 1 : dx);
            for (int c = 0; c < 3; c++) sum[c] += bloomA[(row + xx) * 3 + c];
        }
        for (int x = bx0; x <= bx1; x++) {
            int div = 2 * R + 1;
            for (int c = 0; c < 3; c++) bloomB[(row + x) * 3 + c] = (unsigned char)(sum[c] / div);
            int xi = x - R < 0 ? 0 : x - R;
            int xo = x + R >= gw ? gw - 1 : x + R;
            for (int c = 0; c < 3; c++) sum[c] += bloomA[(row + xo) * 3 + c] - bloomA[(row + xi) * 3 + c];
        }
    }
    // el pase vertical leera filas fuera de [by0,by1]: limpiar el margen
    // (bloomB es estatico y ahi quedan restos de frames anteriores -> franjas)
    for (int y = by0 - R; y <= by1 + R; y++) {
        if (y < 0 || y >= gh || (y >= by0 && y <= by1)) continue;
        for (int x = bx0; x <= bx1; x++)
            for (int c = 0; c < 3; c++) bloomB[(y * gw + x) * 3 + c] = 0;
    }

    for (int x = bx0; x <= bx1; x++) {
        int sum[3] = { 0, 0, 0 };
        for (int dy = by0 - R; dy <= by0 + R; dy++) {
            int yy = dy < 0 ? 0 : (dy >= gh ? gh - 1 : dy);
            for (int c = 0; c < 3; c++) sum[c] += bloomB[(yy * gw + x) * 3 + c];
        }
        for (int y = by0; y <= by1; y++) {
            int div = 2 * R + 1;
            for (int c = 0; c < 3; c++) bloomA[(y * gw + x) * 3 + c] = (unsigned char)(sum[c] / div);
            int yi = y - R < 0 ? 0 : y - R;
            int yo = y + R >= gh ? gh - 1 : y + R;
            for (int c = 0; c < 3; c++) sum[c] += bloomB[(yo * gw + x) * 3 + c] - bloomB[(yi * gw + x) * 3 + c];
        }
    }

    // merge aditivo dentro del rgba del pool (BLEND_ADDITIVE pondera con
    // alpha=level, y el bloom vive donde level es alto: sale con ese peso)
    for (int i = 0; i < n; i++)
        for (int c = 0; c < 3; c++) {
            int v = rgba[i * 4 + c] + bloomA[i * 3 + c];
            rgba[i * 4 + c] = (unsigned char)((v > 255) ? 255 : v);
        }
}

void RL3D_ApplyGlows(Camera cam)
{
    if (RL3D_GLOW <= 0.0f) return;
    float t = (float)GetTime();
    BeginBlendMode(BLEND_ADDITIVE);
        rlDisableDepthMask(); // billboards aditivos: sin depth write
        for (int i = 0; i < RL_MAX_LIGHTS; i++) {
            RLLight *l = &lights[i];
            if (!l->active) continue;
            float eff = RLC_Effective(l, t);
            if (eff <= 0.01f) continue;
            Color tint = l->color;
            // neon por capas aditivas concentricas (bloom retro sin post-proceso)
            const float capa[3] = { 1.0f, 2.4f, 4.6f };
            const float alfa[3] = { 1.0f, 0.30f, 0.12f };
            for (int k = 0; k < 3; k++) {
                int a = (int)(eff * RL3D_GLOW * alfa[k] * 255.0f);
                if (a <= 0) continue;
                tint = l->color;
                tint.a = (unsigned char)((a > 255) ? 255 : a);
                DrawBillboard(cam, grad, (Vector3){ l->x, l->y, l->z },
                              2.0f * RL3D_GLOW_RADIUS * capa[k], tint);
            }
        }
    EndBlendMode();
    rlEnableDepthMask();
    rlSetTexture(rlGetTextureIdDefault()); // el cubo emisor no herede el gradiente
}

void RL3D_ApplyVeil(void)
{
    Color c = ambient;
    c.a = (unsigned char)(darkness * veilFrac * 255.0f);
    rlDisableDepthMask(); // un quad 2D no deja profundidad: en GPU real
                          // envenena la pasada 3D que viene despues
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), c);
    rlEnableDepthMask();
}
