// rlight3d v0.4 — implementacion. Ver rlight3d.h y docs/ENGINE.md.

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

// ---- FASE 2: presupuesto de luces, culling por sala, telemetria ------------
// TODO en arreglos fijos (sin malloc por frame). El LOD se recalcula UNA vez
// por frame (la marca la pone ApplyShadows, la 1a llamada del frame) con un
// insertion sort de <=RL_MAX_LIGHTS elementos: nanosegundos.

#define RL_LOD_FULL 0 // se propaga completa
#define RL_LOD_MID  1 // radio recortado a potencia de 2 (splat barato)
#define RL_LOD_GLOW 2 // NO propaga: solo su glow de presencia (ApplyGlows)

static int budgetFull = RL_MAX_LIGHTS; // defecto v0.7: todo completo
static int budgetMid = 0;
static int lodStamp = 0;      // se incrementa en ApplyShadows (frame nuevo)
static int lodStampUsed = -1; // frame del ultimo computo de la tabla
static int lightsDirty = 0;   // se incrementa al cambiar la lista/budget
static int dirtySeen = -1;    // valor de lightsDirty en el ultimo computo
static unsigned char lodMode[RL_MAX_LIGHTS];
static float lodRadius[RL_MAX_LIGHTS]; // radio efectivo en unidades de mundo

static Vector3 receiverPos;   // RL3D_SetReceiver (prioridad sobre la camara)
static int receiverSet = 0;
static Camera receiverCam;    // ultima camara vista por ApplyShadows
static int receiverCamSet = 0;

static int roomClip = 0;      // sala activa (recorte O(1) por luz)
static float roomX0, roomZ0, roomX1, roomZ1;

static RL3DFrameStats frameStats;
static float fixedTime = -1.0f; // hook de verificacion: t < 0 = reloj real

// subida condicional: no re-subir a GPU si el RGBA empaquetado no cambio
// (apagon con luz horneada estable: la subida de 280 KB/frame sale del frame)
static unsigned char *rgbaPrev;
static bool poolUploaded;

// reloj del motor: real, o el fijado por RL3D_SetFixedTime (solo capturas)
static float rl_now(void)
{
    return (fixedTime >= 0.0f) ? fixedTime : (float)GetTime();
}

// posicion EFECTIVA de la luz (el anclaje se aplica aparte; aqui sin mutar)
static Vector3 light_pos(const RLLight *l)
{
    if (l->anchor)
        return (Vector3){ l->anchor->x + l->anchorOfs.x,
                          l->anchor->y + l->anchorOfs.y,
                          l->anchor->z + l->anchorOfs.z };
    return (Vector3){ l->x, l->y, l->z };
}

void RL3D_SetLightBudget(int nFull, int nMid)
{
    if (nFull < 0) nFull = 0;
    if (nFull > RL_MAX_LIGHTS) nFull = RL_MAX_LIGHTS;
    if (nMid < 0) nMid = 0;
    if (nFull + nMid > RL_MAX_LIGHTS) nMid = RL_MAX_LIGHTS - nFull;
    budgetFull = nFull;
    budgetMid = nMid;
    lightsDirty++;
}

void RL3D_SetReceiver(Vector3 pos)
{
    receiverPos = pos;
    receiverSet = 1;
    lightsDirty++;
}

void RL3D_Room(float ax, float az, float bx, float bz)
{
    roomX0 = ax; roomZ0 = az; roomX1 = bx; roomZ1 = bz;
    if (roomX1 < roomX0) { float t = roomX0; roomX0 = roomX1; roomX1 = t; }
    if (roomZ1 < roomZ0) { float t = roomZ0; roomZ0 = roomZ1; roomZ1 = t; }
    roomClip = 1;
}

void RL3D_ClearRoom(void) { roomClip = 0; }

void RL3D_GetFrameStats(RL3DFrameStats *out) { if (out) *out = frameStats; }

unsigned char RL3D_DebugShadowCell(int gx, int gz)
{
    if (gx < 0 || gz < 0 || gx >= gw || gz >= gh) return 255;
    return shadowF[gz * gw + gx];
}

void RL3D_SetFixedTime(float t) { fixedTime = t; }

// receptor del LOD: SetReceiver > ultima camara > centro de la rejilla
static Vector3 lod_receiver(void)
{
    if (receiverSet) return receiverPos;
    if (receiverCamSet) return receiverCam.position;
    return (Vector3){ minX + (float)gw * cellSize * 0.5f, 0,
                      minZ + (float)gh * cellSize * 0.5f };
}

// radio de nivel MID recortado a potencia de 2 (en celdas de rejilla: el
// bbox del splat y el numero de rayos LOS escalan con el radio -> el recorte
// es el que abarata el splat). Sin rejilla (pruebas sin ventana): unidades.
static float lod_mid_radius(float r)
{
    float q = (cellSize > 0.0f) ? r / cellSize : r;
    float p = 1.0f;
    while (p * 2.0f <= q) p *= 2.0f;
    if (p < 2.0f) p = 2.0f;
    return (cellSize > 0.0f) ? p * cellSize : p;
}

// tabla de LOD del frame: insertion sort por distancia al receptor y
// asignacion full/mid/glow. O(RL_MAX_LIGHTS) una vez por frame.
static void budget_frame(void)
{
    if (lodStampUsed == lodStamp && dirtySeen == lightsDirty) return;
    lodStampUsed = lodStamp;
    dirtySeen = lightsDirty;

    int idx[RL_MAX_LIGHTS];
    float dist[RL_MAX_LIGHTS];
    int n = 0;
    Vector3 rcv = lod_receiver();

    frameStats.full = frameStats.mid = frameStats.glow = 0;
    for (int i = 0; i < RL_MAX_LIGHTS; i++) {
        RLLight *l = &lights[i];
        if (!l->active || l->isStatic) { lodMode[i] = RL_LOD_FULL; continue; }
        Vector3 p = light_pos(l);
        if (l->type == RL_LIGHT_AREA) // FASE 3: 1 luz en el budget (centro del segmento)
            p = (Vector3){ (p.x + l->ex) * 0.5f, (p.y + l->ey) * 0.5f,
                           (p.z + l->ez) * 0.5f };
        float dx = p.x - rcv.x, dy = p.y - rcv.y, dz = p.z - rcv.z;
        float d = dx * dx + dy * dy + dz * dz;
        // insertion sort en arreglo fijo (las luces vivas quedan ordenadas)
        int j = n++;
        while (j > 0 && dist[j - 1] > d) {
            idx[j] = idx[j - 1];
            dist[j] = dist[j - 1];
            j--;
        }
        idx[j] = i;
        dist[j] = d;
    }
    for (int k = 0; k < n; k++) {
        if (k < budgetFull) lodMode[idx[k]] = RL_LOD_FULL;
        else if (k < budgetFull + budgetMid) lodMode[idx[k]] = RL_LOD_MID;
        else lodMode[idx[k]] = RL_LOD_GLOW;
    }
    for (int i = 0; i < RL_MAX_LIGHTS; i++) {
        RLLight *l = &lights[i];
        if (!l->active || l->isStatic) continue;
        switch (lodMode[i]) {
        case RL_LOD_FULL: frameStats.full++; lodRadius[i] = l->radius; break;
        case RL_LOD_MID: frameStats.mid++; lodRadius[i] = lod_mid_radius(l->radius); break;
        default: frameStats.glow++; lodRadius[i] = 0.0f; break;
        }
    }
}

// formas que proyectan sombra (Blinn): se re-proyectan por luz cada frame
typedef struct {
    int type; // 0 = caja (AABB), 1 = esfera, 2 = puntos del cuerpo
    Vector3 c;
    Vector3 half;
    float r;
    float bound; // radio que la contiene (rechazo rapido luz-shape)
    Vector3 pts[RL3D_MAX_SHADOW_PTS];
    int nPts;
} RLShadow;
static RLShadow shadows[RL3D_MAX_SHADOWS];
static int nShadows;

void RL3D_AddShadowPoints(const Vector3 *pts, int n)
{
    if (n <= 0 || n > RL3D_MAX_SHADOW_PTS) return;
    if (nShadows >= RL3D_MAX_SHADOWS) return;
    RLShadow *s = &shadows[nShadows++];
    *s = (RLShadow){ .type = 2, .nPts = n };
    float cx = 0, cy = 0, cz = 0;
    for (int i = 0; i < n; i++) {
        s->pts[i] = pts[i];
        cx += pts[i].x; cy += pts[i].y; cz += pts[i].z;
    }
    s->c = (Vector3){ cx / n, cy / n, cz / n };
    s->bound = 0;
    for (int i = 0; i < n; i++) {
        float dx = pts[i].x - s->c.x, dy = pts[i].y - s->c.y, dz = pts[i].z - s->c.z;
        float d = sqrtf(dx * dx + dy * dy + dz * dz);
        if (d > s->bound) s->bound = d;
    }
}

void RL3D_AddShadowModel(Model model, Vector3 pos)
{
    Mesh *m = &model.meshes[0];
    if (!m->vertices || m->vertexCount < 3) return;
    // AABB local del mesh -> esquinas -> transform -> caja proyectora
    float x0 = m->vertices[0], y0 = m->vertices[1], z0 = m->vertices[2];
    float x1 = x0, y1 = y0, z1 = z0;
    for (int i = 1; i < m->vertexCount; i++) {
        float x = m->vertices[i * 3 + 0], y = m->vertices[i * 3 + 1], z = m->vertices[i * 3 + 2];
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
        if (z < z0) z0 = z;
        if (z > z1) z1 = z;
    }
    Vector3 wmin = { 1e9f, 1e9f, 1e9f }, wmax = { -1e9f, -1e9f, -1e9f };
    for (int cx = -1; cx <= 1; cx += 2)
        for (int cy = -1; cy <= 1; cy += 2)
            for (int cz = -1; cz <= 1; cz += 2) {
                Vector3 p = { cx ? x1 : x0, cy ? y1 : y0, cz ? z1 : z0 };
                p = Vector3Add(Vector3Transform(p, model.transform), pos);
                if (p.x < wmin.x) wmin.x = p.x;
                if (p.x > wmax.x) wmax.x = p.x;
                if (p.y < wmin.y) wmin.y = p.y;
                if (p.y > wmax.y) wmax.y = p.y;
                if (p.z < wmin.z) wmin.z = p.z;
                if (p.z > wmax.z) wmax.z = p.z;
            }
    RL3D_AddShadowBox(
        (Vector3){ (wmin.x + wmax.x) / 2, (wmin.y + wmax.y) / 2, (wmin.z + wmax.z) / 2 },
        (Vector3){ (wmax.x - wmin.x) / 2, (wmax.y - wmin.y) / 2, (wmax.z - wmin.z) / 2 });
}

// base horneada de luces estaticas (suelo): aplicada por frame con max()
static unsigned char *stLevel, *stR, *stG, *stB;
static int staticsBaked;

// FASE 5.3: horneado por luz — plano L/R/G/B de CADA estatica, para re-bake
// incremental: mover una luz no re-hornea las demas (O(1) luces tocadas).
static unsigned char *stOne[RL_MAX_LIGHTS][4];
static int giBaked, aoBaked; // capas extra ya aplicadas sobre la horneada
static float giStrength, aoStrength;
static int layerLastGi;      // ultima capa horneada (el orden cambia el pixel)
static int stBx0, stBy0, stBx1, stBy1; // bbox de celdas horneadas con luz
static int packAll = 1;      // FASE 6.5: fuerza 1 frame de pack completo

// paredes que reciben luz: mismo charco que el suelo, en el plano del muro
typedef struct {
    Vector3 a, b, dir, n; // base, direccion unitaria y normal (lado iluminado)
    float len, h, cs;     // cs = celda de la pared (2x la del suelo: coste/4)
    int cu, cv;           // dimension de la rejilla en celdas (u = largo, v = alto)
    RLGrid grid;
    unsigned char *rgba, *rgbaPrev, *shadowF, *stL, *stR, *stG, *stB;
    bool texUploaded;
    float *cov;
    Texture2D tex;
    Mesh quad;
    Material mat;
    Matrix xform;
    bool baked;
} RLWall;
static RLWall walls[RL3D_MAX_WALLS];
static int nWalls;

static void wall_free(RLWall *w);
static void wall_bake_statics(RLWall *w);
static void raster_floor_shadows(RLLight *l, float eff, float radius);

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

    // headless-safe (tests sin ventana): la GPU se toca solo si hay ventana
    bool gpu = IsWindowReady();
    pool.id = 0;
    plane = (Mesh){ 0 };
    memset(&mat, 0, sizeof(mat));
    if (gpu) {
        Image img = {
            .data = rgba, .width = gw, .height = gh,
            .mipmaps = 1, .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
        };
        pool = LoadTextureFromImage(img);
        SetTextureFilter(pool, TEXTURE_FILTER_BILINEAR); // lightmap suave (Diablo)
        plane = GenMeshPlane(bx - ax, bz - az, 1, 1);
        mat = LoadMaterialDefault();
        SetMaterialTexture(&mat, MATERIAL_MAP_DIFFUSE, pool);
    }
    smooth = 1;
    veilFrac = RL3D_VEIL;

    bloomA = (unsigned char *)calloc(gw * gh, 3);
    bloomB = (unsigned char *)calloc(gw * gh, 3);
    shadowF = (unsigned char *)malloc(gw * gh);
    memset(shadowF, 255, gw * gh);
    covRow = (float *)calloc(gw, sizeof(float));
    rgbaPrev = (unsigned char *)malloc(gw * gh * 4);
    memset(rgbaPrev, 0, gw * gh * 4);
    poolUploaded = false;
    stLevel = (unsigned char *)calloc(gw * gh, 1);
    stR = (unsigned char *)calloc(gw * gh, 1);
    stG = (unsigned char *)calloc(gw * gh, 1);
    stB = (unsigned char *)calloc(gw * gh, 1);
    for (int i = 0; i < RL_MAX_LIGHTS; i++) { // planes por luz ya no valen
        for (int k = 0; k < 4; k++) { free(stOne[i][k]); stOne[i][k] = 0; }
    }
    staticsBaked = 0;
    giBaked = 0;
    aoBaked = 0;
    giStrength = 0.0f;
    aoStrength = 0.0f;
    layerLastGi = 0;
    packAll = 1;
    stBx0 = stBy0 = stBx1 = stBy1 = -1;
    lightsTicked = 0;
    nShadows = 0;
    nWalls = 0;

    grad.id = 0;
    if (gpu) grad = RLC_GenGradient(quality);
    for (int i = 0; i < RL_MAX_LIGHTS; i++) lights[i] = (RLLight){0};
}

void RL3D_Shutdown(void)
{
    UnloadMaterial(mat);
    UnloadMesh(plane);
    UnloadTexture(pool);
    UnloadTexture(grad);
    for (int i = 0; i < nWalls; i++) wall_free(&walls[i]);
    nWalls = 0;
    RLC_FreeGrid(&grid);
    free(rgba);
    free(rgbaPrev);
    rgbaPrev = 0;
    free(bloomA);
    free(bloomB);
    free(shadowF);
    free(covRow);
    free(stLevel);
    free(stR);
    free(stG);
    free(stB);
    rgba = 0;
    covRow = 0;
    bloomA = bloomB = 0;
    shadowF = 0;
    stLevel = stR = stG = stB = 0;
    for (int i = 0; i < RL_MAX_LIGHTS; i++) { // FASE 5.3: planes por luz
        for (int k = 0; k < 4; k++) { free(stOne[i][k]); stOne[i][k] = 0; }
    }
    staticsBaked = 0;
    giBaked = 0;
    aoBaked = 0;
    layerLastGi = 0;
    packAll = 1;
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
    packAll = 1; // la cuantizacion cambio: 1 frame de pack completo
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
    for (int i = 0; i < nWalls; i++) walls[i].grid.decay = grid.decay;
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

// FASE 3 — luz de AREA: el segmento A-B EMITE luz (neon de techo, tira LED,
// lava). Propaga como UN solo splat con origen extendido (distancia
// celda->segmento: la forma emerge, banda y no circulo) y cuenta como UNA
// luz en el budget. Sin sombras de suelo por ahora (fase 4).
int RL3D_AddAreaLight(Vector3 a, Vector3 b, float radius, Color color,
                      float intensity, float flicker)
{
    lightsDirty++;
    int id = find_free();
    if (id < 0) return -1;
    lights[id] = (RLLight){
        .active = true, .x = a.x, .y = a.y, .z = a.z,
        .ex = b.x, .ey = b.y, .ez = b.z,
        .radius = radius, .color = color, .intensity = intensity,
        .flicker = flicker, .flickerSpeed = 3.0f, .seed = (float)(id * 17),
        .type = RL_LIGHT_AREA, .blocked = true, .owner = -1,
        .dirx = 1.0f, .diry = 0.0f, .aperture = 0.5f
    };
    return id;
}

int RL3D_AddTorch(Vector3 pos, float radius, Color color, float intensity, float flicker)
{
    lightsDirty++;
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
    if (id >= 0 && id < RL_MAX_LIGHTS) { lights[id].active = false; lightsDirty++; }
}

void RL3D_ClearLights(void)
{
    lightsDirty++;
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
    if (l) { l->x = pos.x; l->y = pos.y; l->z = pos.z; lightsDirty++; }
}

void RL3D_Fade(int id, float target, float dur)
{
    RLLight *l = RL3D_Get(id);
    if (l) RLC_Fade(l, target, dur, rl_now());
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

// ---- anclaje: la luz sigue a un cuerpo del juego ---------------------------

void RL3D_Attach(int id, const Vector3 *tracked, Vector3 offset)
{
    RLLight *l = RL3D_Get(id);
    if (!l || !tracked) return;
    l->anchor = tracked;
    l->anchorOfs = offset;
    lightsDirty++;
}

void RL3D_Detach(int id)
{
    RLLight *l = RL3D_Get(id);
    if (l) { l->anchor = 0; lightsDirty++; }
}

// recoloca la luz en su cuerpo (1 vez por frame, antes de propagarla)
static void apply_anchor(RLLight *l)
{
    if (!l->anchor) return;
    l->x = l->anchor->x + l->anchorOfs.x;
    l->y = l->anchor->y + l->anchorOfs.y;
    l->z = l->anchor->z + l->anchorOfs.z;
}

// ---- luces estaticas horneadas ----------------------------------------------

void RL3D_SetStatic(int id, bool on)
{
    RLLight *l = RL3D_Get(id);
    if (l) { l->isStatic = on; lightsDirty++; }
}

// FASE 5.3: hornea UNA luz estatica en sus propios planos stOne[li] (la
// rejilla del suelo hace de scratch y queda limpia al salir).
static void bake_one(int li)
{
    int n = gw * gh;
    RLLight *l = &lights[li];
    if (!stOne[li][0]) {
        for (int k = 0; k < 4; k++)
            stOne[li][k] = (unsigned char *)calloc(n, 1);
    }
    for (int k = 0; k < 4; k++) memset(stOne[li][k], 0, n);
    memset(grid.level, 0, n); // scratch limpio
    memset(grid.cr, 0, n);
    memset(grid.cg, 0, n);
    memset(grid.cb, 0, n);

    RLC_SplatInfo si = {
        .cx = (l->x - minX) / cellSize - 0.5f,
        .cy = (l->z - minZ) / cellSize - 0.5f,
        .r = l->radius / cellSize,
        .dy = l->y / cellSize,
        .type = l->type, .dirx = l->dirx, .diry = l->diry, .cosAp = cosf(l->aperture),
        .color = l->color, .intensity = l->intensity, // horneado neutro: sin estilo ni flicker
        .ignoreOcc = !l->blocked, .selfR = l->selfR / cellSize,
        .lid = -1, // horneado: fuera de la cache de visibilidad
    };
    if (l->type == RL_LIGHT_AREA) { // FASE 3: hornear la banda entera
        si.area = 1;
        si.ex = (l->ex - minX) / cellSize - 0.5f;
        si.ey = (l->ez - minZ) / cellSize - 0.5f;
    }
    RLC_Splat(&grid, &si);

    memcpy(stOne[li][0], grid.level, n);
    memcpy(stOne[li][1], grid.cr, n);
    memcpy(stOne[li][2], grid.cg, n);
    memcpy(stOne[li][3], grid.cb, n);
    memset(grid.level, 0, n); // deja el scratch limpio para el frame en curso
    memset(grid.cr, 0, n);
    memset(grid.cg, 0, n);
    memset(grid.cb, 0, n);
}

// FASE 5.3: fusiona los planes por luz en la base horneada. La suma con techo
// es asociativa: el resultado es pixel-identico al bake secuencial antiguo.
static void merge_statics(void)
{
    int n = gw * gh;
    memset(stLevel, 0, n);
    memset(stR, 0, n);
    memset(stG, 0, n);
    memset(stB, 0, n);
    for (int i = 0; i < RL_MAX_LIGHTS; i++) {
        if (!stOne[i][0] || !lights[i].active || !lights[i].isStatic) continue;
        for (int c = 0; c < n; c++) {
            int v = stLevel[c] + stOne[i][0][c];
            stLevel[c] = (unsigned char)((v > 255) ? 255 : v);
            v = stR[c] + stOne[i][1][c];
            stR[c] = (unsigned char)((v > 255) ? 255 : v);
            v = stG[c] + stOne[i][2][c];
            stG[c] = (unsigned char)((v > 255) ? 255 : v);
            v = stB[c] + stOne[i][3][c];
            stB[c] = (unsigned char)((v > 255) ? 255 : v);
        }
    }
    staticsBaked = 1;

    // bbox de las celdas horneadas (una vez por bake, no por frame): la zona
    // que la base horneada puede escribir cada frame
    stBx0 = gw; stBy0 = gh; stBx1 = -1; stBy1 = -1;
    for (int y = 0; y < gh; y++) {
        const unsigned char *lv = stLevel + (size_t)y * gw;
        int f = -1;
        for (int x = 0; x < gw; x++)
            if (lv[x]) { f = x; break; }
        if (f < 0) continue;
        int l = f;
        for (int x = gw - 1; x > f; x--)
            if (lv[x]) { l = x; break; }
        if (f < stBx0) stBx0 = f;
        if (l > stBx1) stBx1 = l;
        if (y < stBy0) stBy0 = y;
        if (y > stBy1) stBy1 = y;
    }
    packAll = 1; // la horneada cambio: 1 frame de pack completo re-sincroniza
}

// FASE 5.3: re-aplica las capas extra (AO, GI) tras un merge, si estaban.
// En el MISMO orden en que el usuario las horneo (GI antes que AO en la
// demo: el orden cambia el píxel — AO oscurece tambien el rebote).
static void rebake_layers(void)
{
    if (giBaked && aoBaked) {
        if (layerLastGi) { RL3D_BakeAO(aoStrength); RL3D_BakeGI(giStrength); }
        else             { RL3D_BakeGI(giStrength); RL3D_BakeAO(aoStrength); }
        return;
    }
    if (aoBaked) RL3D_BakeAO(aoStrength);
    if (giBaked) RL3D_BakeGI(giStrength);
}

void RL3D_BakeStatics(void)
{
    for (int i = 0; i < RL_MAX_LIGHTS; i++) {
        if (lights[i].active && lights[i].isStatic) bake_one(i);
    }
    merge_statics();

    for (int wi = 0; wi < nWalls; wi++) wall_bake_statics(&walls[wi]);
}

// FASE 5.3: re-hornea UNA luz estatica que se movio o cambio: barato (una
// luz), pixel-identico a un rebake completo, y re-aplica AO/GI si habia.
void RL3D_RebakeStatic(int id)
{
    RLLight *l = RL3D_Get(id);
    if (!l || !staticsBaked) return;
    if (!l->active || !l->isStatic) return;
    bake_one(id);
    merge_statics();
    rebake_layers();
    for (int wi = 0; wi < nWalls; wi++) wall_bake_statics(&walls[wi]);
}

// FASE 4.3: AO horneada — sombras de contacto en esquinas, UNA vez en
// load-time, multiplicadas en la base horneada (coste por frame: CERO).
void RL3D_BakeAO(float strength)
{
    if (!stLevel || strength <= 0.0f) return;
    if (strength > 1.0f) strength = 1.0f;
    aoBaked = 1; // FASE 5.3: re-aplicable tras un RebakeStatic
    aoStrength = strength;
    layerLastGi = 0;
    float aoR = 1.5f; // radio de oclusion de contacto, en unidades de mundo
    int aoCells = (int)(aoR / cellSize);
    if (aoCells < 1) aoCells = 1;

    // 8 direcciones de muestreo para las columnas (occ): fraccion bloqueada
    static const int dx8[8] = { 1, 1, 0, -1, -1, -1, 0, 1 };
    static const int dz8[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };

    for (int y = 0; y < gh; y++) {
        for (int x = 0; x < gw; x++) {
            int i = y * gw + x;
            if (!stLevel[i]) continue; // AO sobre negro: invisible, saltar
            float wx = minX + ((float)x + 0.5f) * cellSize;
            float wz = minZ + ((float)y + 0.5f) * cellSize;

            // columnas talladas: fraccion de direcciones con oclusor cerca
            int blocked = 0;
            for (int d = 0; d < 8; d++) {
                for (int s = 1; s <= aoCells; s++) {
                    int xx = x + dx8[d] * s, yy = y + dz8[d] * s;
                    if (xx < 0 || yy < 0 || xx >= gw || yy >= gh) break;
                    if (grid.occ[yy * gw + xx]) { blocked++; break; }
                }
            }
            float occ = strength * (float)blocked / 8.0f;

            // muros: proximidad al segmento (la esquina junta dos muros)
            for (int wi = 0; wi < nWalls; wi++) {
                RLWall *w = &walls[wi];
                float ax = w->a.x, az = w->a.z;
                float bx = w->b.x, bz = w->b.z;
                float abx = bx - ax, abz = bz - az;
                float l2 = abx * abx + abz * abz;
                float t = ((wx - ax) * abx + (wz - az) * abz) / l2;
                if (t < 0.0f) t = 0.0f; else if (t > 1.0f) t = 1.0f;
                float px = wx - (ax + abx * t), pz = wz - (az + abz * t);
                float d = sqrtf(px * px + pz * pz);
                if (d < aoR) {
                    float o = strength * (1.0f - d / aoR);
                    if (o > occ) occ = o;
                }
            }
            if (occ <= 0.0f) continue;
            float f = 1.0f - occ;
            stLevel[i] = (unsigned char)(stLevel[i] * f);
            stR[i] = (unsigned char)(stR[i] * f);
            stG[i] = (unsigned char)(stG[i] * f);
            stB[i] = (unsigned char)(stB[i] * f);
        }
    }
}

unsigned char RL3D_DebugStaticCell(int gx, int gz)
{
    if (gx < 0 || gz < 0 || gx >= gw || gz >= gh) return 0;
    return stLevel[gz * gw + gx];
}

// FASE 6: lectura O(1) del campo cuantizado del ultimo frame (suelo).
unsigned char RL3D_Sample(float x, float z)
{
    int gx = (int)((x - minX) / cellSize);
    int gz = (int)((z - minZ) / cellSize);
    if (gx < 0 || gz < 0 || gx >= gw || gz >= gh) return 0;
    return grid.level[gz * gw + gx];
}

void RL3D_SampleColor(float x, float z, Color *out)
{
    if (out) *out = (Color){ 0, 0, 0, 255 };
    int gx = (int)((x - minX) / cellSize);
    int gz = (int)((z - minZ) / cellSize);
    if (!out || gx < 0 || gz < 0 || gx >= gw || gz >= gh) return;
    int i = gz * gw + gx;
    out->r = grid.cr[i];
    out->g = grid.cg[i];
    out->b = grid.cb[i];
}

// FASE 5: GI de 1 rebote — cada celda iluminada de la horneada re-emite una
// fraccion a sus vecinas reusando RLC_Splat (con su LOS: el rebote respeta
// oclusores) y transportando el COLOR que recibio (color bleeding). Todo en
// load-time; el frame no cambia ni un milisegundo.
void RL3D_BakeGI(float strength)
{
    if (!staticsBaked || strength <= 0.0f) return;
    if (strength > 1.0f) strength = 1.0f;
    giBaked = 1; // FASE 5.3: re-aplicable tras un RebakeStatic
    giStrength = strength;
    layerLastGi = 1;
    int n = gw * gh;
    float rCells = 2.0f / cellSize; // alcance del rebote: 2 unidades
    if (rCells < 2.0f) rCells = 2.0f;

    // scratch = la rejilla del suelo (patron de BakeStatics): limpiar,
    // splattear los rebotes, sumar, dejar limpia
    memset(grid.level, 0, n);
    memset(grid.cr, 0, n);
    memset(grid.cg, 0, n);
    memset(grid.cb, 0, n);

    for (int y = 0; y < gh; y++) {
        for (int x = 0; x < gw; x++) {
            int i = y * gw + x;
            if (stLevel[i] < 40) continue; // solo celdas con luz que rebote
            RLC_SplatInfo si = {
                .cx = (float)x + 0.5f,
                .cy = (float)y + 0.5f,
                .r = rCells,
                .dy = 0.0f,
                .type = RL_LIGHT_POINT,
                .color = { stR[i], stG[i], stB[i], 255 },
                .intensity = strength * (float)stLevel[i] / 255.0f,
                .ignoreOcc = 0, // el rebote tambien respeta oclusores
                .selfR = 0.0f,
                .lid = -1,
            };
            RLC_Splat(&grid, &si);
        }
    }

    // suma aditiva con techo (los rebotes de todas las celdas SUMAN)
    for (int i = 0; i < n; i++) {
        int v = stLevel[i] + grid.level[i];
        stLevel[i] = (unsigned char)((v > 255) ? 255 : v);
        v = stR[i] + grid.cr[i];
        stR[i] = (unsigned char)((v > 255) ? 255 : v);
        v = stG[i] + grid.cg[i];
        stG[i] = (unsigned char)((v > 255) ? 255 : v);
        v = stB[i] + grid.cb[i];
        stB[i] = (unsigned char)((v > 255) ? 255 : v);
    }
    memset(grid.level, 0, n);
    memset(grid.cr, 0, n);
    memset(grid.cg, 0, n);
    memset(grid.cb, 0, n);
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

static void apply_bloom(int sx0, int sy0, int sx1, int sy1);

// bbox en celdas del splat de una luz, recortado a la sala activa (FASE 2).
// Devuelve 0 si el bbox cae entero fuera de la sala: coste cruzado cero.
static int room_cells(const RLLight *l, float rc, int *ax, int *ay, int *bx, int *by)
{
    float cx = (l->x - minX) / cellSize - 0.5f;
    float cy = (l->z - minZ) / cellSize - 0.5f;
    float ex = cx, ey = cy;
    if (l->type == RL_LIGHT_AREA) { // la capsula cubre el segmento entero
        ex = (l->ex - minX) / cellSize - 0.5f;
        ey = (l->ez - minZ) / cellSize - 0.5f;
    }
    float mx0 = (cx < ex) ? cx : ex, mx1 = (cx > ex) ? cx : ex;
    float my0 = (cy < ey) ? cy : ey, my1 = (cy > ey) ? cy : ey;
    int lx0 = (int)(mx0 - rc), lx1 = (int)(mx1 + rc) + 1;
    int ly0 = (int)(my0 - rc), ly1 = (int)(my1 + rc) + 1;
    *ax = 0; *ay = 0; *bx = gw; *by = gh;
    if (roomClip) {
        *ax = (int)((roomX0 - minX) / cellSize);
        *ay = (int)((roomZ0 - minZ) / cellSize);
        *bx = (int)((roomX1 - minX) / cellSize) + 1;
        *by = (int)((roomZ1 - minZ) / cellSize) + 1;
        if (lx0 >= *bx || lx1 <= *ax || ly0 >= *by || ly1 <= *ay) return 0;
    }
    if (*ax < lx0) *ax = lx0;
    if (*ay < ly0) *ay = ly0;
    if (*bx > lx1) *bx = lx1;
    if (*by > ly1) *by = ly1;
    if (*ax < 0) *ax = 0;
    if (*ay < 0) *ay = 0;
    if (*bx > gw) *bx = gw;
    if (*by > gh) *by = gh;
    return 1;
}

void RL3D_ApplyFloor(void)
{
    float t = rl_now();
    float dt = GetFrameTime();

    budget_frame(); // tabla de LOD del frame (la recalcula 1 vez: lodStamp)

    // FASE 6.5: rectangulo sucio del frame. Arranca con la zona horneada
    // (la base puede escribir ahi cada frame) y crece con cada splat.
    int pkFull = packAll || grid.decay > 0; // estela: toda la rejilla decae
    int pkX0 = gw, pkY0 = gh, pkX1 = -1, pkY1 = -1;
    if (staticsBaked && stBx1 >= 0) {
        pkX0 = stBx0; pkY0 = stBy0; pkX1 = stBx1; pkY1 = stBy1;
    }

    double tp = GetTime();
    RLC_Frame(&grid);
    if (staticsBaked) { // luces estaticas: base horneada, max con lo dinamico
        int nc = gw * gh;
        for (int i = 0; i < nc; i++) {
            if (stLevel[i] > grid.level[i]) {
                grid.level[i] = stLevel[i];
                grid.cr[i] = stR[i];
                grid.cg[i] = stG[i];
                grid.cb[i] = stB[i];
            }
        }
    }
    frameStats.baseMs += (float)(GetTime() - tp) * 1000.0f;

    for (int i = 0; i < RL_MAX_LIGHTS; i++) {
        RLLight *l = &lights[i];
        if (!l->active) continue;
        if (!lightsTicked) RLC_LightTick(l, dt); // ya tickeadas por ApplyShadows
        if (l->isStatic) continue;          // horneada: coste por frame CERO
        if (lodMode[i] == RL_LOD_GLOW) continue; // FASE 2: solo presencia

        apply_anchor(l);
        float eff = RLC_Effective(l, t);
        if (eff <= 0.0f) continue; // apagada: el splat es todo max(+0), ni escribe
        float lr = lodRadius[i]; // full: radio completo; mid: recortado pow2
        float rc = lr * RLC_Flicker(l, t) / cellSize;

        int ax, ay, bx, by;
        if (!room_cells(l, rc, &ax, &ay, &bx, &by)) {
            frameStats.skippedRoom++;
            continue; // su sala no es la activa: ni un splat fuera
        }
        // FASE 6.5: este splat solo puede escribir dentro de su bbox (+1 de
        // margen) — se acumula en el rectangulo sucio del frame
        if (ax - 1 < pkX0) pkX0 = ax - 1;
        if (ay - 1 < pkY0) pkY0 = ay - 1;
        if (bx + 1 > pkX1) pkX1 = bx + 1;
        if (by + 1 > pkY1) pkY1 = by + 1;
        frameStats.splatCells += (bx - ax) * (by - ay);

        RLC_SplatInfo si = {
            .cx = (l->x - minX) / cellSize - 0.5f,
            .cy = (l->z - minZ) / cellSize - 0.5f,
            .r = rc,
            .dy = l->y / cellSize,
            .type = l->type, .dirx = l->dirx, .diry = l->diry, .cosAp = cosf(l->aperture),
            .color = l->color, .intensity = eff,
            .ignoreOcc = !l->blocked, .selfR = l->selfR / cellSize,
            .shadowF = shadowF,
            .clip = roomClip, .rx0 = ax, .ry0 = ay, .rx1 = bx, .ry1 = by,
            .lid = i, .rBake = lr / cellSize, // FASE 4: LOS horneado
        };
        double ts = GetTime();
        if (l->type == RL_LIGHT_AREA) {
            // FASE 3: el emisor de area propaga desde el SEGMENTO con coste
            // de UN splat y SIN raster de sombras de suelo (fase 4: penumbra
            // y oclusion de 2o nivel). shadowF NULL: el fill no multiplica.
            si.area = 1;
            si.ex = (l->ex - minX) / cellSize - 0.5f;
            si.ey = (l->ez - minZ) / cellSize - 0.5f;
            si.shadowF = 0;
        } else {
            // SOMBRAS DE ESTA LUZ (por luz: colores). Memset SOLO en el bbox
            // del splat: es la unica zona donde RLC_Splat lee shadowF (la
            // raster puede escribir fuera, esas celdas nadie las lee).
            // HIBRIDO: con bbox grande un memset unico gana (menos llamadas);
            // con bbox chico, por filas.
            if ((size_t)(bx - ax) * (by - ay) > (size_t)gw * gh / 2)
                memset(shadowF, 255, gw * gh);
            else
                for (int yy = ay; yy < by; yy++)
                    memset(shadowF + (size_t)yy * gw + ax, 255, (size_t)(bx - ax));
            raster_floor_shadows(l, eff, lr);
        }
        frameStats.shadowMs += (float)(GetTime() - ts) * 1000.0f;

        ts = GetTime();
        RLC_Splat(&grid, &si);
        frameStats.splatMs += (float)(GetTime() - ts) * 1000.0f;
    }
    lightsTicked = 0;

    tp = GetTime();
    // FASE 6.5: pack por rectangulo sucio (tactica retro de lightmaps: solo
    // se re-empaqueta lo que cambio). Fuera del rectangulo la rejilla no
    // cambio: el rgba de frames anteriores sigue valido (invariante: toda
    // escritura de grid cae dentro del rectangulo). El margen de BLOOM_RADIUS
    // cubre el merge aditivo del bloom, que sangra R celdas fuera del umbral.
    int bx0 = pkX0, by0 = pkY0, bx1 = pkX1, by1 = pkY1;
    if (pkFull) {
        bx0 = 0; by0 = 0; bx1 = gw - 1; by1 = gh - 1;
    } else {
        int R = RL3D_BLOOM_RADIUS + 1;
        bx0 -= R; by0 -= R; bx1 += R; by1 += R;
        if (bx0 < 0) bx0 = 0;
        if (by0 < 0) by0 = 0;
        if (bx1 > gw - 1) bx1 = gw - 1;
        if (by1 > gh - 1) by1 = gh - 1;
    }
    if (bx0 <= bx1 && by0 <= by1) { // rect vacio: nada cambio, pack 0.0 ms
        RLC_QuantizeRect(&grid, quality, bx0, by0, bx1, by1);
        RLC_PackGlowRect(&grid, rgba, RL3D_POOL_GAIN, bx0, by0, bx1, by1);
        apply_bloom(bx0, by0, bx1, by1);
    }
    frameStats.packMs += (float)(GetTime() - tp) * 1000.0f;

    tp = GetTime();
    if (IsWindowReady()) { // headless (tests): la GPU no se toca
    if (!poolUploaded) {
        UpdateTexture(pool, rgba);
        memcpy(rgbaPrev, rgba, (size_t)gw * gh * 4);
        poolUploaded = true;
    } else {
        // RETRO (dirty rectangles): comparar fila a fila y subir SOLO los
        // tramos que cambiaron (UpdateTextureRec). La sala tipica tiene la
        // mayoria de filas identicas al frame anterior: la subida de 280 KB
        // baja a los tramos tocados por luces. Contenido final identico.
        int y = 0;
        while (y < gh) {
            if (memcmp(rgba + (size_t)y * gw * 4, rgbaPrev + (size_t)y * gw * 4,
                       (size_t)gw * 4) == 0) { y++; continue; }
            int y0 = y;
            while (y < gh && memcmp(rgba + (size_t)y * gw * 4,
                                    rgbaPrev + (size_t)y * gw * 4,
                                    (size_t)gw * 4) != 0) y++;
            Rectangle rec = { 0.0f, (float)y0, (float)gw, (float)(y - y0) };
            UpdateTextureRec(pool, rec, rgba + (size_t)y0 * gw * 4);
        }
        memcpy(rgbaPrev, rgba, (size_t)gw * gh * 4);
    }
    } // fin IsWindowReady (headless: sin subida ni draw)
    frameStats.uploadMs += (float)(GetTime() - tp) * 1000.0f;

    if (!IsWindowReady()) return;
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
    shadows[nShadows++] = (RLShadow){ .type = 0, .c = center, .half = half,
        .bound = sqrtf(half.x*half.x + half.y*half.y + half.z*half.z) };
}

void RL3D_AddShadowSphere(Vector3 center, float radius)
{
    if (nShadows >= RL3D_MAX_SHADOWS) return;
    shadows[nShadows++] = (RLShadow){ .type = 1, .c = center, .r = radius, .bound = radius };
}

// extrae los puntos de la silueta de un shape en el mundo (caja: 8 esquinas,
// esfera: muestreo de la silueta vista desde la luz, puntos: los del cuerpo)
static int shape_points(RLShadow *s, Vector3 lp, Vector3 *out)
{
    int n = 0;
    if (s->type == 2) {
        for (int i = 0; i < s->nPts && n < 40; i++) out[n++] = s->pts[i];
        return n;
    }
    if (s->type == 0) {
        for (int cx = -1; cx <= 1; cx += 2)
            for (int cy = 0; cy <= 1; cy++)
                for (int cz = -1; cz <= 1; cz += 2) {
                    Vector3 p = { s->c.x + cx * s->half.x,
                                  s->c.y + (cy ? s->half.y : -s->half.y),
                                  s->c.z + cz * s->half.z };
                    if (n < 40) out[n++] = p;
                }
        return n;
    }
    // silueta de la esfera vista desde la luz -> cono
    Vector3 v = { s->c.x - lp.x, s->c.y - lp.y, s->c.z - lp.z };
    float d = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (d <= s->r + 0.05f) return 0; // luz dentro de la esfera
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
    for (int i = 0; i < 24 && n < 40; i++) {
        float th = 6.2831f * (float)i / 24.0f;
        Vector3 u = { k * vh.x + w * (cosf(th) * a.x + sinf(th) * b.x),
                      k * vh.y + w * (cosf(th) * a.y + sinf(th) * b.y),
                      k * vh.z + w * (cosf(th) * a.z + sinf(th) * b.z) };
        out[n++] = (Vector3){ s->c.x + s->r * u.x, s->c.y + s->r * u.y,
                              s->c.z + s->r * u.z };
    }
    return n;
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
// Generico: sirve al suelo (espacio mundo) y a las paredes (espacio celda).
static void fill_hull_factor_buf(unsigned char *buf, int bw, int bh, float *cov,
                                 Vector2 *h, int n, unsigned char f,
                                 float ox, float oy, float cs)
{
    float hx0 = h[0].x, hx1 = h[0].x, hz0 = h[0].y, hz1 = h[0].y;
    for (int i = 1; i < n; i++) {
        if (h[i].x < hx0) hx0 = h[i].x;
        if (h[i].x > hx1) hx1 = h[i].x;
        if (h[i].y < hz0) hz0 = h[i].y;
        if (h[i].y > hz1) hz1 = h[i].y;
    }
    int j0 = (int)((hz0 - oy) / cs) - 1;
    int j1 = (int)((hz1 - oy) / cs) + 1;
    if (j0 < 0) j0 = 0;
    if (j1 > bh - 1) j1 = bh - 1;

    for (int j = j0; j <= j1; j++) {
        float zc = oy + (j + 0.5f) * cs;
        int spanI0 = bw, spanI1 = -1;

        for (int line = 0; line < 2; line++) {
            float z = zc + (line ? 0.25f : -0.25f) * cs;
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

            int ai = (int)((cx0 - ox) / cs);
            int ib = (int)((cx1 - ox) / cs);
            if (ai < 0) ai = 0;
            if (ib > bw - 1) ib = bw - 1;
            for (int i = ai; i <= ib; i++) {
                // solape real del intervalo [cx0,cx1] con la celda [xa,xa+cs]
                float xa = ox + i * cs;
                float lo = (cx0 > xa) ? cx0 : xa;
                float hi = (cx1 < xa + cs) ? cx1 : (xa + cs);
                float ovl = hi - lo;
                if (ovl < 0) ovl = 0;
                if (ovl > cs) ovl = cs;
                cov[i] += (ovl / cs) * 0.5f;
                if (i < spanI0) spanI0 = i;
                if (i > spanI1) spanI1 = i;
            }
        }
        if (spanI1 < 0) continue;
        for (int i = spanI0; i <= spanI1; i++) {
            if (cov[i] > 0) {
                int idx = j * bw + i;
                unsigned char fc =
                    (unsigned char)(255 - cov[i] * (255 - f));
                if (buf[idx] > fc) buf[idx] = fc;
                cov[i] = 0;
            }
        }
    }
}

static void fill_hull_factor(Vector2 *h, int n, unsigned char f)
{
    fill_hull_factor_buf(shadowF, gw, gh, covRow, h, n, f, minX, minZ, cellSize);
}

// sombras proyectadas planares (Blinn 1988) HORNEADAS en el lightmap: la
// silueta del oclusor se proyecta desde la luz y se rasteriza en la rejilla
// por CPU (como los decals horneados de PS2). POR LUZ: la sombra de cada luz
// solo apaga a ESA luz (factor en shadowF que su splat multiplica) — con
// varias luces de color, la sombra de una la pinta la otra (sombras de
// colores emergen solas, la suma aditiva mezcla los charcos).
// Avanza ADEMAS los relojes de luz (tick del frame): la sombra usa la
// intensidad del MISMO frame (sin parpadeo fantasma durante flicker/strobe).
// Es la PRIMERA llamada del frame: aqui se marca el frame nuevo para el LOD
// (budget_frame) y se captura el receptor (posicion de la camara) y la
// telemetria se pone a cero.
void RL3D_ApplyShadows(Camera cam)
{
    float dt = IsWindowReady() ? GetFrameTime() : 0.0f;
    lodStamp++; // frame nuevo: budget_frame recalcula la tabla en su 1er uso
    if (!receiverSet) { receiverCam = cam; receiverCamSet = 1; }
    frameStats = (RL3DFrameStats){ 0 };
    lightsTicked = 1; // ApplyFloor no vuelve a tick: sombra y luz del MISMO frame

    for (int li = 0; li < RL_MAX_LIGHTS; li++) {
        RLLight *l = &lights[li];
        if (!l->active) continue;
        RLC_LightTick(l, dt);
        apply_anchor(l);
    }
}

// rechazo rapido luz-shape: si no puede alcanzarlo, ni proyecta
static bool shape_in_range(const RLShadow *s, Vector3 lp, float radius)
{
    float dx = s->c.x - lp.x, dy = s->c.y - lp.y, dz = s->c.z - lp.z;
    return sqrtf(dx * dx + dy * dy + dz * dz) <= radius + s->bound;
}

// FASE 4: penumbra VARIABLE — triangulos semejantes: el borde de la sombra
// se difumina ~ bound * (altura del oclusor / altura de la luz sobre el
// oclusor). Luz alta = borde duro, luz rasante = sombra que se abre. Un
// calculo por shape (los datos ya existen), cero pasadas nuevas; se acota
// a [1.5 celdas, RL3D_PENUMBRA_MAX celdas] (borde nunca mas duro que el
// retro, ni sombra que no muere).
static float penumbra_world(const RLShadow *s, Vector3 lp, float cell)
{
    float gap = lp.y - s->c.y;
    if (gap < 0.25f) gap = 0.25f;
    float p = s->bound * (s->c.y / gap) / cell;
    if (p < 1.5f) p = 1.5f;
    if (p > RL3D_PENUMBRA_MAX) p = RL3D_PENUMBRA_MAX;
    return p * cell;
}

// rasteriza las sombras DE UNA LUZ sobre el suelo (shadowF global)
static void raster_floor_shadows(RLLight *l, float eff, float radius)
{
    Vector3 lp = { l->x, l->y, l->z };
    unsigned char coreF = (unsigned char)((1.0f - 0.88f * eff) * 255.0f);
    unsigned char penF = (unsigned char)((1.0f - 0.47f * eff) * 255.0f);

    for (int si = 0; si < nShadows; si++) {
        RLShadow *s = &shadows[si];
        if (!shape_in_range(s, lp, radius)) continue;
        Vector2 raw[40], hull[40];
        int n = 0;
        Vector3 pts3[40];
        int np = shape_points(s, lp, pts3);
        for (int i = 0; i < np; i++) {
            Vector2 q;
            if (project_ground(pts3[i], lp, &q) && n < 40) raw[n++] = q;
        }
        int m = hull2d(raw, n, hull);
        if (m < 3) continue;

        // penumbra variable: el hull se ensancha segun la geometria
        // luz-oclusor (el retro fijo era el minimo de 1.5 celdas)
        float pen = penumbra_world(s, lp, cellSize);
        Vector2 wide[40];
        float cx = 0, cz = 0;
        for (int i = 0; i < m; i++) { cx += hull[i].x; cz += hull[i].y; }
        cx /= m; cz /= m;
        for (int i = 0; i < m; i++) {
            float dx = hull[i].x - cx, dz = hull[i].y - cz;
            float dist = sqrtf(dx * dx + dz * dz);
            if (dist < 1e-4f) { wide[i] = hull[i]; continue; }
            float e = 1.0f + ((0.06f * dist > pen) ? 0.06f : pen / dist);
            wide[i].x = cx + dx * e;
            wide[i].y = cz + dz * e;
        }
        fill_hull_factor(wide, m, penF);
        fill_hull_factor(hull, m, coreF);
    }
}

// ---- paredes: charco vertical + sombras proyectadas sobre el muro ----------

static void wall_free(RLWall *w)
{
    if (IsWindowReady()) {
        UnloadMaterial(w->mat);
        UnloadMesh(w->quad);
        UnloadTexture(w->tex);
    }
    RLC_FreeGrid(&w->grid);
    free(w->rgba);
    free(w->shadowF);
    free(w->stL);
    free(w->stR);
    free(w->stG);
    free(w->stB);
    free(w->cov);
    free(w->rgbaPrev);
    memset(w, 0, sizeof(*w));
}

void RL3D_AddWall(Vector3 a, Vector3 b, float h)
{
    if (nWalls >= RL3D_MAX_WALLS || h <= 0.05f) return;
    float dx = b.x - a.x, dz = b.z - a.z;
    float len = sqrtf(dx * dx + dz * dz);
    if (len < 0.1f) return;
    if (len / cellSize > 1024) return; // rejilla absurdamente larga

    RLWall *w = &walls[nWalls];
    memset(w, 0, sizeof(*w));
    w->a = a;
    w->b = b;
    w->h = h;
    w->len = len;
    w->dir = (Vector3){ dx / len, 0, dz / len };
    w->n = (Vector3){ -w->dir.z, 0, w->dir.x }; // lado iluminado: izquierda de A->B
    w->cs = cellSize * 2.0f; // celdas de pared 2x las del suelo: 4x menos coste
    w->cu = (int)(len / w->cs);
    if (w->cu < 1) w->cu = 1;
    w->cv = (int)(h / w->cs);
    if (w->cv < 1) w->cv = 1;

    RLC_InitGrid(&w->grid, w->cu, w->cv);
    w->grid.decay = grid.decay; // misma estela que el suelo
    int n = w->cu * w->cv;
    w->rgba = (unsigned char *)calloc(n * 4, 1);
    w->rgbaPrev = (unsigned char *)calloc(n * 4, 1);
    w->texUploaded = false;
    w->shadowF = (unsigned char *)malloc(n);
    memset(w->shadowF, 255, n);
    w->stL = (unsigned char *)calloc(n, 1);
    w->stR = (unsigned char *)calloc(n, 1);
    w->stG = (unsigned char *)calloc(n, 1);
    w->stB = (unsigned char *)calloc(n, 1);
    w->cov = (float *)calloc(w->cu, sizeof(float));

    Image img = {
        .data = w->rgba, .width = w->cu, .height = w->cv,
        .mipmaps = 1, .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
    };
    // headless-safe (tests sin ventana): la GPU se toca solo si hay ventana
    w->tex = (Texture2D){ 0 };
    w->quad = (Mesh){ 0 };
    memset(&w->mat, 0, sizeof(w->mat));
    if (IsWindowReady()) {
        w->tex = LoadTextureFromImage(img);
        SetTextureFilter(w->tex, TEXTURE_FILTER_BILINEAR);
        w->quad = GenMeshPlane(len, h, 1, 1);
        w->mat = LoadMaterialDefault();
    }

    // local: plano en XZ (x = largo, z = alto invertido) -> vertical en XY.
    // el quad se despega RL3D_WALL_EPS hacia el lado iluminado para ganar el
    // depth test contra la geometria del muro (si queda DENTRO del cubo del
    // muro, el depth test lo rechaza y la luz de la pared no se ve)
    float ang = atan2f(-w->dir.z, w->dir.x);
    Matrix rx = MatrixRotateX(PI / 2.0f);
    Matrix ry = MatrixRotateY(ang);
    Matrix t = MatrixTranslate(
        (a.x + b.x) / 2 + w->n.x * RL3D_WALL_EPS, h / 2,
        (a.z + b.z) / 2 + w->n.z * RL3D_WALL_EPS);
    // OJO con el orden de MatrixMultiply en raylib 6 (aplicacion fila-vector:
    // el ultimo argumento se aplica PRIMERO): colocar = t al final. El orden
    // inverso dejaba los quads en un sitio equivocado de la sala (el
    // "cuadrado que no encaja" reportado en v0.6) y los muros a oscuras.
    w->xform = MatrixMultiply(rx, MatrixMultiply(ry, t));
    nWalls++;
}

void RL3D_ClearWalls(void)
{
    for (int i = 0; i < nWalls; i++) wall_free(&walls[i]);
    nWalls = 0;
}

// charco de una luz sobre la pared (misma matematica de caida que el suelo)
static void splat_wall(RLWall *w, RLLight *l, float eff, float t, bool splatShadow,
                       float radius)
{
    float r = radius * RLC_Flicker(l, t);
    if (r <= 0.01f || eff <= 0.0f) return;
    // coordenadas de la luz en el plano de la pared
    float sL = (l->x - w->a.x) * w->n.x + (l->z - w->a.z) * w->n.z;
    if (sL <= 0.05f || sL > r) return; // detras del muro o fuera de alcance
    float uL = (l->x - w->a.x) * w->dir.x + (l->z - w->a.z) * w->dir.z;
    float vL = l->y;

    float rc = r / w->cs;
    float sLc = sL / w->cs;
    float rr = rc * rc;
    float uLc = uL / w->cs;
    float vLc = vL / w->cs;
    int u0 = (int)(uLc - rc); if (u0 < 0) u0 = 0;
    int u1 = (int)(uLc + rc) + 1; if (u1 > w->cu) u1 = w->cu;
    int v0 = (int)(vLc - rc); if (v0 < 0) v0 = 0;
    int v1 = (int)(vLc + rc) + 1; if (v1 > w->cv) v1 = w->cv;

    for (int v = v0; v < v1; v++) {
        float dv = (float)v + 0.5f - vLc;
        int row = v * w->cu;
        for (int u = u0; u < u1; u++) {
            float du = (float)u + 0.5f - uLc;
            float d2 = du * du + dv * dv + sLc * sLc;
            if (d2 >= rr) continue;
            float val = (1.0f - sqrtf(d2) / rc) * eff;
            if (w->shadowF && splatShadow) val *= (float)w->shadowF[row + u] / 255.0f;
            if (val <= 0.0f) continue;
            int i = row + u;
            int vl = (int)(val * 255.0f);
            if (vl > w->grid.level[i]) w->grid.level[i] = (unsigned char)vl;
            int vr = (int)(l->color.r * val);
            if (vr > w->grid.cr[i]) w->grid.cr[i] = (unsigned char)((vr > 255) ? 255 : vr);
            int vg = (int)(l->color.g * val);
            if (vg > w->grid.cg[i]) w->grid.cg[i] = (unsigned char)((vg > 255) ? 255 : vg);
            int vb = (int)(l->color.b * val);
            if (vb > w->grid.cb[i]) w->grid.cb[i] = (unsigned char)((vb > 255) ? 255 : vb);
        }
    }
}

// hornea las luces estaticas de UNA pared (llamado por RL3D_BakeStatics)
static void wall_bake_statics(RLWall *w)
{
    int n = w->cu * w->cv;
    memset(w->grid.level, 0, n);
    memset(w->grid.cr, 0, n);
    memset(w->grid.cg, 0, n);
    memset(w->grid.cb, 0, n);
    memset(w->stL, 0, n);
    memset(w->stR, 0, n);
    memset(w->stG, 0, n);
    memset(w->stB, 0, n);

    for (int i = 0; i < RL_MAX_LIGHTS; i++) {
        RLLight *l = &lights[i];
        if (!l->active || !l->isStatic) continue;
        RLLight tmp = *l;
        tmp.flicker = 0; // horneado neutro: sin estilo ni flicker
        splat_wall(w, &tmp, l->intensity, 0.0f, false, tmp.radius);
    }
    memcpy(w->stL, w->grid.level, n);
    memcpy(w->stR, w->grid.cr, n);
    memcpy(w->stG, w->grid.cg, n);
    memcpy(w->stB, w->grid.cb, n);
    memset(w->grid.level, 0, n);
    memset(w->grid.cr, 0, n);
    memset(w->grid.cg, 0, n);
    memset(w->grid.cb, 0, n);
    w->baked = true;
}

// proyecta un punto del mundo al plano de la pared desde la luz
static int project_wall(RLWall *w, Vector3 p, Vector3 lp, Vector2 *out)
{
    float sL = (lp.x - w->a.x) * w->n.x + (lp.z - w->a.z) * w->n.z;
    float sP = (p.x - w->a.x) * w->n.x + (p.z - w->a.z) * w->n.z;
    if (sL <= 0.05f) return 0;       // luz del lado equivocado
    if (sP >= sL - 0.05f) return 0;  // el punto no proyecta hacia el muro
    float k = sL / (sL - sP);
    float qx = lp.x + (p.x - lp.x) * k;
    float qy = lp.y + (p.y - lp.y) * k;
    float qz = lp.z + (p.z - lp.z) * k;
    out->x = ((qx - w->a.x) * w->dir.x + (qz - w->a.z) * w->dir.z) / w->cs;
    out->y = qy / w->cs;
    return 1;
}

// empaqueta el charco de la pared con VOLTEO de filas: GenMeshPlane deja la
// fila 0 de la textura en el borde que la rotacion convierte en la PARTE
// ALTA del muro, y la rejilla indexa v=0 desde el suelo
static void wall_pack(RLWall *w)
{
    for (int v = 0; v < w->cv; v++) {
        int src = v * w->cu;
        int dst = (w->cv - 1 - v) * w->cu;
        for (int u = 0; u < w->cu; u++) {
            unsigned char *o = &w->rgba[(dst + u) * 4];
            int i = src + u;
            int vr = (int)(w->grid.cr[i] * RL3D_POOL_GAIN);
            o[0] = (unsigned char)((vr > 255) ? 255 : vr);
            int vg = (int)(w->grid.cg[i] * RL3D_POOL_GAIN);
            o[1] = (unsigned char)((vg > 255) ? 255 : vg);
            int vb = (int)(w->grid.cb[i] * RL3D_POOL_GAIN);
            o[2] = (unsigned char)((vb > 255) ? 255 : vb);
            o[3] = w->grid.level[i];
        }
    }
}

// alcanza esta luz a esta pared? (rechazo rapido antes de rasterizar)
static bool wall_in_range(RLWall *w, RLLight *l, float radius)
{
    float r = radius * 1.3f; // margen por flicker
    float sL = (l->x - w->a.x) * w->n.x + (l->z - w->a.z) * w->n.z;
    if (sL <= 0.05f || sL > r) return false;
    float uL = (l->x - w->a.x) * w->dir.x + (l->z - w->a.z) * w->dir.z;
    if (uL < -r || uL > w->len + r) return false;
    if (l->y < -r || l->y > w->h + r) return false;
    return true;
}

// rasteriza las sombras DE UNA LUZ sobre el plano de esta pared
static void raster_wall_shadows(RLWall *w, RLLight *l, float eff, float radius)
{
    Vector3 lp = { l->x, l->y, l->z };
    unsigned char coreF = (unsigned char)((1.0f - 0.88f * eff) * 255.0f);
    unsigned char penF = (unsigned char)((1.0f - 0.47f * eff) * 255.0f);

    for (int si = 0; si < nShadows; si++) {
        RLShadow *s = &shadows[si];
        if (!shape_in_range(s, lp, radius)) continue;
        Vector3 pts3[40];
        int np = shape_points(s, lp, pts3);
        Vector2 raw[40], hull[40];
        int n = 0;
        for (int i = 0; i < np; i++) {
            Vector2 q;
            if (project_wall(w, pts3[i], lp, &q) && n < 40) raw[n++] = q;
        }
        int m = hull2d(raw, n, hull);
        if (m < 3) continue;

        // penumbra variable (FASE 4): misma geometria luz-oclusor que el
        // suelo; las celdas del muro miden 1 unidad
        float pen = penumbra_world(s, lp, 1.0f);
        Vector2 wide[40];
        float cx = 0, cz = 0;
        for (int i = 0; i < m; i++) { cx += hull[i].x; cz += hull[i].y; }
        cx /= m; cz /= m;
        for (int i = 0; i < m; i++) {
            float dx = hull[i].x - cx, dz = hull[i].y - cz;
            float dist = sqrtf(dx * dx + dz * dz);
            if (dist < 1e-4f) { wide[i] = hull[i]; continue; }
            float e = 1.0f + ((0.06f * dist > pen) ? 0.06f : pen / dist);
            wide[i].x = cx + dx * e;
            wide[i].y = cz + dz * e;
        }
        fill_hull_factor_buf(w->shadowF, w->cu, w->cv, w->cov, wide, m, penF, 0, 0, 1.0f);
        fill_hull_factor_buf(w->shadowF, w->cu, w->cv, w->cov, hull, m, coreF, 0, 0, 1.0f);
    }
}

// plan B de profundidad del quad de pared (RL3D_SetWallDepthTest)
static bool wallDepthTest = true;

void RL3D_SetWallDepthTest(bool on) { wallDepthTest = on; }

// ---- iluminacion por vertice (PS2/GCN): receptor agnostico a la geometria --

// registro fijo (sin heap): meshes cuya subida de color en GPU ya son cero.
// En apagon/estados estables evita re-subir n meshes de ceros cada frame.
#define RL_MAX_VLIT_MESHES 64
static Mesh *vlitMesh[RL_MAX_VLIT_MESHES];
static bool vlitZeroGpu[RL_MAX_VLIT_MESHES];

// FASE 4: oclusion del vertex light contra los oclusores XZ del campo
static bool vtxOcc = false;

void RL3D_SetVertexOcclusion(bool on) { vtxOcc = on; }

void RL3D_VertexLight(Mesh *mesh, Matrix transform)
{
    if (!mesh || !mesh->vertices || mesh->vertexCount <= 0) return;
    int n = mesh->vertexCount;
    bool gpu = IsWindowReady();
    double tp = GetTime();
    budget_frame(); // mismo LOD que el splat: las glow-only no propagan aqui
    if (!mesh->colors) {
        mesh->colors = (unsigned char *)RL_CALLOC((size_t)n * 4, 1);
        if (!mesh->colors) return;
        if (gpu && mesh->vaoId > 0) {
            // el mesh ya esta en GPU sin atributo color: re-subida limpia.
            // (7 VBOs: GenMesh* nunca usa los slots de skinning; la constante
            // MAX_MESH_VERTEX_BUFFERS es privada de rmodels.c)
            for (int b = 0; b < 7; b++)
                if (mesh->vboId[b] > 0) {
                    rlUnloadVertexBuffer(mesh->vboId[b]);
                    mesh->vboId[b] = 0;
                }
            rlUnloadVertexArray(mesh->vaoId);
            mesh->vaoId = 0;
            UploadMesh(mesh, true);
        }
    }
    float t = gpu ? rl_now() : 0.0f;
    // perf: efectivo/radio/posicion por luz UNA vez por frame (antes se
    // recalculaban POR VERTICE: RLC_Effective evalua el string de estilo en
    // cada llamada -> nV x nLuces x strlen). Mismo resultado por construccion:
    // nada de lo precalculado depende del vertice.
    float effL[RL_MAX_LIGHTS], rcL[RL_MAX_LIGHTS];
    float lxL[RL_MAX_LIGHTS], lyL[RL_MAX_LIGHTS], lzL[RL_MAX_LIGHTS];
    // FASE 3: por luz de area, el vector del segmento (0 = luz de punto)
    float sdX[RL_MAX_LIGHTS], sdY[RL_MAX_LIGHTS], sdZ[RL_MAX_LIGHTS];
    float sdInv[RL_MAX_LIGHTS];
    int crL[RL_MAX_LIGHTS], cgL[RL_MAX_LIGHTS], cbL[RL_MAX_LIGHTS];
    int nl = 0;
    for (int li = 0; li < RL_MAX_LIGHTS; li++) {
        RLLight *l = &lights[li];
        if (!l->active) continue;
        if (lodMode[li] == RL_LOD_GLOW) continue; // FASE 2: solo presencia
        float eff = RLC_Effective(l, t);
        if (eff <= 0.02f) continue;
        float lx = l->x, ly = l->y, lz = l->z;
        if (l->anchor) { // sin mutar: la anclada se recoloca aparte
            lx = l->anchor->x + l->anchorOfs.x;
            ly = l->anchor->y + l->anchorOfs.y;
            lz = l->anchor->z + l->anchorOfs.z;
        }
        float rc = lodRadius[li] * RLC_Flicker(l, t);
        if (rc <= 0.01f) continue;
        effL[nl] = eff;
        rcL[nl] = rc;
        lxL[nl] = lx; lyL[nl] = ly; lzL[nl] = lz;
        sdX[nl] = sdY[nl] = sdZ[nl] = 0.0f;
        sdInv[nl] = 0.0f;
        if (l->type == RL_LIGHT_AREA) { // B sigue al ancla si la hay
            float bx = l->ex, by = l->ey, bz = l->ez;
            if (l->anchor) {
                bx += l->anchorOfs.x;
                by += l->anchorOfs.y;
                bz += l->anchorOfs.z;
            }
            sdX[nl] = bx - lx; sdY[nl] = by - ly; sdZ[nl] = bz - lz;
            float l2 = sdX[nl] * sdX[nl] + sdY[nl] * sdY[nl] + sdZ[nl] * sdZ[nl];
            sdInv[nl] = (l2 > 1e-6f) ? 1.0f / l2 : 0.0f;
        }
        crL[nl] = l->color.r; cgL[nl] = l->color.g; cbL[nl] = l->color.b;
        nl++;
    }
    for (int i = 0; i < n; i++) {
        Vector3 wp = Vector3Transform(
            (Vector3){ mesh->vertices[i * 3], mesh->vertices[i * 3 + 1],
                       mesh->vertices[i * 3 + 2] },
            transform);
        float accR = 0, accG = 0, accB = 0;
        for (int k = 0; k < nl; k++) {
            float dx = wp.x - lxL[k], dy = wp.y - lyL[k], dz = wp.z - lzL[k];
            float d2;
            float ox = lxL[k], oz = lzL[k]; // origen del LOS (XZ)
            if (sdInv[k] > 0.0f) { // area: distancia vertice->SEGMENTO
                float tt = (dx * sdX[k] + dy * sdY[k] + dz * sdZ[k]) * sdInv[k];
                if (tt < 0.0f) tt = 0.0f; else if (tt > 1.0f) tt = 1.0f;
                float px = dx - sdX[k] * tt, py = dy - sdY[k] * tt, pz = dz - sdZ[k] * tt;
                d2 = px * px + py * py + pz * pz;
                ox = wp.x - px; oz = wp.z - pz; // punto del tubo
            } else {
                d2 = dx * dx + dy * dy + dz * dz;
            }
            float rc = rcL[k];
            if (d2 >= rc * rc) continue;
            if (vtxOcc && grid.hasOcc) { // FASE 4: 3 muestras, early-out
                bool blocked = false;
                for (int m = 1; m <= 3 && !blocked; m++) {
                    float ft = 0.25f * (float)m;
                    float sx = ox + (wp.x - ox) * ft;
                    float sz = oz + (wp.z - oz) * ft;
                    int gx = (int)((sx - minX) / cellSize);
                    int gz = (int)((sz - minZ) / cellSize);
                    if (gx < 0 || gz < 0 || gx >= gw || gz >= gh) continue;
                    if (grid.occ[gz * gw + gx]) blocked = true;
                }
                if (blocked) continue;
            }
            float att = (1.0f - sqrtf(d2) / rc) * effL[k] * RL3D_VLIGHT_GAIN;
            accR += (float)crL[k] * att;
            accG += (float)cgL[k] * att;
            accB += (float)cbL[k] * att;
        }
        mesh->colors[i * 4 + 0] = (unsigned char)((accR > 255.0f) ? 255 : accR);
        mesh->colors[i * 4 + 1] = (unsigned char)((accG > 255.0f) ? 255 : accG);
        mesh->colors[i * 4 + 2] = (unsigned char)((accB > 255.0f) ? 255 : accB);
        mesh->colors[i * 4 + 3] = 255;
    }
    if (gpu) { // VBO de color (raylib: atributo 3) al dia para el draw
        bool allZero = true;
        for (int i = 0; i < n * 4; i++)
            if (mesh->colors[i]) { allZero = false; break; }
        int slot = -1;
        for (int i = 0; i < RL_MAX_VLIT_MESHES; i++) {
            if (vlitMesh[i] == mesh) { slot = i; break; }
            if (vlitMesh[i] == 0 && slot < 0) slot = i;
        }
        if (slot < 0) slot = 0; // registro lleno: el 0 paga siempre
        if (!allZero || !vlitZeroGpu[slot]) {
            UpdateMeshBuffer(*mesh, RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR,
                             mesh->colors, n * 4, 0);
            vlitMesh[slot] = mesh;
            vlitZeroGpu[slot] = allZero;
        }
    }
    frameStats.vertexMs += (float)(GetTime() - tp) * 1000.0f;
}

void RL3D_ApplyWalls(void)
{
    if (nWalls == 0) return;
    if (!IsWindowReady()) return; // headless (tests): la GPU no se toca
    float t = rl_now();
    budget_frame(); // mismo LOD que el suelo (tabla ya calculada este frame)

    for (int wi = 0; wi < nWalls; wi++) {
        RLWall *w = &walls[wi];
        double tp = GetTime();
        RLC_Frame(&w->grid);

        // 1+2) POR LUZ: sus sombras en el muro + su charco (sombras de colores)
        for (int li = 0; li < RL_MAX_LIGHTS; li++) {
            RLLight *l = &lights[li];
            if (!l->active || l->isStatic) continue;
            // FASE 3: el charco vertical de los muros es de PUNTOS; el area
            // ilumina los muros via vertex light (los muros son meshes). Su
            // banda en muros vendra con la fase 4.
            if (l->type == RL_LIGHT_AREA) continue;
            if (lodMode[li] == RL_LOD_GLOW) continue; // FASE 2: solo presencia
            float eff = RLC_Effective(l, t);
            if (eff <= 0.02f) continue;
            float lr = lodRadius[li];
            if (!wall_in_range(w, l, lr)) continue;
            memset(w->shadowF, 255, w->cu * w->cv);
            raster_wall_shadows(w, l, eff, lr);
            splat_wall(w, l, eff, t, true, lr);
        }

        // 3) base estatica horneada (max)
        if (w->baked) {
            int n = w->cu * w->cv;
            for (int i = 0; i < n; i++) {
                if (w->stL[i] > w->grid.level[i]) {
                    w->grid.level[i] = w->stL[i];
                    w->grid.cr[i] = w->stR[i];
                    w->grid.cg[i] = w->stG[i];
                    w->grid.cb[i] = w->stB[i];
                }
            }
        }

        RLC_Quantize(&w->grid, quality);
        wall_pack(w);
        int wn = w->cu * w->cv;
        if (!w->texUploaded) {
            UpdateTexture(w->tex, w->rgba);
            memcpy(w->rgbaPrev, w->rgba, (size_t)wn * 4);
            w->texUploaded = true;
        } else {
            // dirty rectangles por filas, igual que el pool
            int y = 0;
            while (y < w->cv) {
                if (memcmp(w->rgba + (size_t)y * w->cu * 4,
                           w->rgbaPrev + (size_t)y * w->cu * 4,
                           (size_t)w->cu * 4) == 0) { y++; continue; }
                int y0 = y;
                while (y < w->cv && memcmp(w->rgba + (size_t)y * w->cu * 4,
                                           w->rgbaPrev + (size_t)y * w->cu * 4,
                                           (size_t)w->cu * 4) != 0) y++;
                Rectangle rec = { 0.0f, (float)y0, (float)w->cu, (float)(y - y0) };
                UpdateTextureRec(w->tex, rec, w->rgba + (size_t)y0 * w->cu * 4);
            }
            memcpy(w->rgbaPrev, w->rgba, (size_t)wn * 4);
        }
        frameStats.wallMs += (float)(GetTime() - tp) * 1000.0f;

        SetMaterialTexture(&w->mat, MATERIAL_MAP_DIFFUSE, w->tex);
        BeginBlendMode(BLEND_ADDITIVE);
            rlDisableDepthMask(); // quad transparente: no deja profundidad
            if (!wallDepthTest) rlDisableDepthTest();
            DrawMesh(w->quad, w->mat, w->xform);
            if (!wallDepthTest) rlEnableDepthTest();
            rlEnableDepthMask();
        EndBlendMode();
    }
    rlSetTexture(rlGetTextureIdDefault()); // primitivos crudos no hereden el lightmap
}

// ---- bloom: umbral + box blur separable en la rejilla ----------------------

static void apply_bloom(int sx0, int sy0, int sx1, int sy1)
{
    int thr = RL3D_BLOOM_THRESHOLD;
    int R = RL3D_BLOOM_RADIUS;

    // PASADA 1: bbox EXACTO de celdas sobre el umbral. Solo comparaciones de
    // enteros y sin writes: la mayor parte de la sala esta a nivel 0 y el
    // relleno de bloomA con float (3 mults + 3 stores por celda) es lo caro.
    // FASE 6.5: el escaneo vive DENTRO del rectangulo sucio (toda celda sobre
    // el umbral fue escrita este frame: no puede estar fuera de el).
    int tx0 = gw, tx1 = -1, ty0 = gh, ty1 = -1;
    for (int y = sy0; y <= sy1; y++) {
        const unsigned char *lv = grid.level + (size_t)y * gw;
        int f = -1;
        for (int x = sx0; x <= sx1; x++)
            if (lv[x] > thr) { f = x; break; }
        if (f < 0) continue;
        int l = f;
        for (int x = sx1; x > f; x--)
            if (lv[x] > thr) { l = x; break; }
        if (f < tx0) tx0 = f;
        if (l > tx1) tx1 = l;
        if (y < ty0) ty0 = y;
        if (y > ty1) ty1 = y;
    }
    if (tx1 < 0) return;

    // PASADA 2: bloomA SOLO donde el blur lo leera (bbox del umbral +- 2R);
    // fuera del bbox del umbral k=0, asi que el resto del plano no contribuye.
    int fx0 = tx0 - 2 * R, fx1 = tx1 + 2 * R, fy0 = ty0 - 2 * R, fy1 = ty1 + 2 * R;
    if (fx0 < 0) fx0 = 0;
    if (fy0 < 0) fy0 = 0;
    if (fx1 > gw - 1) fx1 = gw - 1;
    if (fy1 > gh - 1) fy1 = gh - 1;
    for (int y = fy0; y <= fy1; y++) {
        int row = y * gw;
        for (int x = fx0; x <= fx1; x++) {
            int i = row + x;
            float k = (grid.level[i] > thr)
                          ? (float)(grid.level[i] - thr) / (255.0f - thr)
                          : 0.0f;
            bloomA[i * 3 + 0] = (unsigned char)(grid.cr[i] * k);
            bloomA[i * 3 + 1] = (unsigned char)(grid.cg[i] * k);
            bloomA[i * 3 + 2] = (unsigned char)(grid.cb[i] * k);
        }
    }

    // blur separable SOLO en el bounding box del halo (el bloom vive junto a
    // la luz; borrar 70k celdas por frame mataba al Celeron). Escaneo EXACTO:
    // un bbox rastreado al splat-ear agranda la zona de blur (el splat es mas
    // grande que el umbral) y salio MAS CARO medido (pack 0.59 -> 1.02 ms).
    int bx0 = tx0 - R, bx1 = tx1 + R, by0 = ty0 - R, by1 = ty1 + R;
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
    // alpha=level, y el bloom vive donde level es alto: sale con ese peso).
    // SOLO en el bbox del blur: fuera de el bloomA es 0 (sumar 0 no cambia
    // ningun byte), y bloomA fuera de la zona rellenada es basura vieja que
    // el codigo de grid completo nunca mezclaba.
    for (int y = by0; y <= by1; y++) {
        int row = y * gw;
        for (int x = bx0; x <= bx1; x++) {
            int i = row + x;
            for (int c = 0; c < 3; c++) {
                int v = rgba[i * 4 + c] + bloomA[i * 3 + c];
                rgba[i * 4 + c] = (unsigned char)((v > 255) ? 255 : v);
            }
        }
    }
}

void RL3D_ApplyGlows(Camera cam)
{
    if (RL3D_GLOW <= 0.0f) return;
    float t = rl_now();
    double tp = GetTime();
    BeginBlendMode(BLEND_ADDITIVE);
        rlDisableDepthMask(); // billboards aditivos: sin depth write
        for (int i = 0; i < RL_MAX_LIGHTS; i++) {
            RLLight *l = &lights[i];
            if (!l->active) continue;
            float eff = RLC_Effective(l, t);
            if (eff <= 0.01f) continue;
            // FASE 3: presencia a lo largo del tubo (muestras acotadas:
            // sigue siendo UNA luz en el budget, solo son unos quads mas)
            Vector3 gp = { l->x, l->y, l->z };
            Vector3 gs = { 0, 0, 0 };
            int gsN = 1;
            if (l->type == RL_LIGHT_AREA) {
                gs = (Vector3){ l->ex - l->x, l->ey - l->y, l->ez - l->z };
                float segLen = sqrtf(gs.x * gs.x + gs.y * gs.y + gs.z * gs.z);
                gsN = (int)(segLen / (RL3D_GLOW_RADIUS * 2.0f)) + 1;
                if (gsN > 6) gsN = 6;
                if (gsN < 1) gsN = 1;
            }
            for (int smp = 0; smp < gsN; smp++) {
                if (gsN > 1) {
                    float ft = (float)smp / (float)(gsN - 1);
                    gp = (Vector3){ l->x + gs.x * ft, l->y + gs.y * ft,
                                    l->z + gs.z * ft };
                }
                Color tint = l->color;
                // neon por capas aditivas concentricas (bloom retro sin post-proceso)
                const float layer[3] = { 1.0f, 2.4f, 4.6f };
                const float alpha[3] = { 1.0f, 0.30f, 0.12f };
                for (int k = 0; k < 3; k++) {
                    int a = (int)(eff * RL3D_GLOW * alpha[k] * 255.0f);
                    if (a <= 0) continue;
                    tint = l->color;
                    tint.a = (unsigned char)((a > 255) ? 255 : a);
                    DrawBillboard(cam, grad, gp,
                                  2.0f * RL3D_GLOW_RADIUS * layer[k], tint);
                }
            }
        }
    EndBlendMode();
    rlEnableDepthMask();
    rlSetTexture(rlGetTextureIdDefault()); // el cubo emisor no herede el gradiente
    frameStats.glowMs += (float)(GetTime() - tp) * 1000.0f;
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
