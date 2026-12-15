/* rlr3_core.c — nucleo de Representacion 3D (7): heightmap->rejilla con
 * LOD y waypoints->Catmull-Rom remuestreado. Puro, determinista, sin malloc.
 * Ver docs/MOTOR.md.
 */
#include "rlr3.h"

#include <math.h>
#include <string.h>

#ifndef RLR3_DISABLED

#define RLR3_MAGIC 0x524C5233u /* RLR3 */

static int rlr3_quality = 3;
static int rlr3_meshCount = 0;
static int rlr3_routeCount = 0;

typedef struct RLR3_Mesh {
    uint32_t magic;
    int      used;
    int      gw, gh;              /* rejilla efectiva (tras LOD) */
    int      vertCount;
    float    verts[RLR3_MAX_VERTS][3];
    float    normals[RLR3_MAX_VERTS][3];
    float    heightScale, gridStep;
    int      srcW, srcH;
    float    srcHeights[4096];    /* origen para regenerar con otro LOD */
    int      idxCount;
    uint32_t idx[RLR3_MAX_IDX];
} RLR3_Mesh;

typedef struct RLR3_Route {
    uint32_t magic;
    int      used;
    int      count;
    float    pts[RLR3_MAX_ROUTE_PTS][3];
} RLR3_Route;

static RLR3_Mesh  g_meshes[RLR3_MAX_MESHES];
static RLR3_Route g_routes[RLR3_MAX_ROUTES];

int RLR3_Init(uint32_t seed) {
    (void)seed;
    rlr3_quality = 3;
    rlr3_meshCount = 0;
    rlr3_routeCount = 0;
    memset(g_meshes, 0, sizeof(g_meshes));
    memset(g_routes, 0, sizeof(g_routes));
    return 0;
}

void RLR3_Shutdown(void) {
    rlr3_meshCount = 0;
    rlr3_routeCount = 0;
    memset(g_meshes, 0, sizeof(g_meshes));
    memset(g_routes, 0, sizeof(g_routes));
}

/* ---------------- generacion de terreno ----------------------------- */
static int rlr3_build(RLR3_Mesh *m, const float *heights, int w, int h,
                      const RLR3_TerrainCfg *cfg) {
    if (!heights || !cfg || w <= 1 || h <= 1) return -1;
    int step = cfg->step >= 1 ? cfg->step : 1;
    int gw = (w - 1) / step + 1;
    int gh = (h - 1) / step + 1;
    if (gw * gh > RLR3_MAX_VERTS) return -1;
    m->gw = gw; m->gh = gh;
    m->vertCount = gw * gh;
    m->heightScale = cfg->heightScale;
    m->gridStep = cfg->gridStep > 0 ? cfg->gridStep : 1.0f;
    m->srcW = w; m->srcH = h;
    int copy = w * h;
    if (copy > 4096) copy = 4096;
    memcpy(m->srcHeights, heights, sizeof(float) * (size_t)copy);
    float gs = m->gridStep;
    for (int j = 0; j < gh; j++) {
        for (int i = 0; i < gw; i++) {
            int si = i * step, sj = j * step;
            float hgt = heights[sj * w + si] * cfg->heightScale;
            int k = j * gw + i;
            m->verts[k][0] = si * gs;
            m->verts[k][1] = hgt;
            m->verts[k][2] = sj * gs;
        }
    }
    /* indices de triangulos: 2 tri por celda, CCW visto desde +Y.
     * t1 = (v00, v01, v10), t2 = (v10, v01, v11) */
    m->idxCount = 0;
    for (int j = 0; j < gh - 1; j++) {
        for (int i = 0; i < gw - 1; i++) {
            uint32_t v00 = (uint32_t)(j * gw + i);
            uint32_t v10 = (uint32_t)(j * gw + i + 1);
            uint32_t v01 = (uint32_t)((j + 1) * gw + i);
            uint32_t v11 = (uint32_t)((j + 1) * gw + i + 1);
            if (m->idxCount + 6 > RLR3_MAX_IDX) return -1;
            m->idx[m->idxCount++] = v00;
            m->idx[m->idxCount++] = v01;
            m->idx[m->idxCount++] = v10;
            m->idx[m->idxCount++] = v10;
            m->idx[m->idxCount++] = v01;
            m->idx[m->idxCount++] = v11;
        }
    }
    /* normales por diferencia finita de la REJILLA (la epoca, barata):
     * n = normalize(dh/dx, 2*gridStep, dh/dz) */
    for (int j = 0; j < gh; j++) {
        for (int i = 0; i < gw; i++) {
            int k = j * gw + i;
            float hl = m->verts[j*gw + (i > 0 ? i-1 : i)][1];
            float hr = m->verts[j*gw + (i < gw-1 ? i+1 : i)][1];
            float hd = m->verts[(j > 0 ? j-1 : j)*gw + i][1];
            float hu = m->verts[(j < gh-1 ? j+1 : j)*gw + i][1];
            float dx = (hr - hl) / (2.0f * gs * (i > 0 && i < gw-1 ? 1.0f : 1.0f));
            float dz = (hu - hd) / (2.0f * gs);
            float len = sqrtf(dx*dx + 4.0f + dz*dz);
            if (len < 1e-6f) len = 1.0f;
            m->normals[k][0] = -dx / len;
            m->normals[k][1] = 2.0f / len;
            m->normals[k][2] = -dz / len;
        }
    }
    return 0;
}

int RLR3_TerrainFromHeight(const float *heights, int w, int h,
                           const RLR3_TerrainCfg *cfg) {
    if (rlr3_meshCount >= RLR3_MAX_MESHES) return -1;
    RLR3_Mesh *m = &g_meshes[rlr3_meshCount];
    if (rlr3_build(m, heights, w, h, cfg) != 0) return -1;
    m->magic = RLR3_MAGIC;
    m->used = 1;
    return rlr3_meshCount++;
}

int RLR3_TerrainFromBytes(const uint8_t *bytes, int w, int h,
                          const RLR3_TerrainCfg *cfg) {
    if (!bytes || w * h > 4096) return -1;
    float hs[4096];
    for (int i = 0; i < w * h; i++) hs[i] = bytes[i] / 255.0f;
    return RLR3_TerrainFromHeight(hs, w, h, cfg);
}

const float *RLR3_MeshVerts(int meshId, int *count) {
    if (meshId < 0 || meshId >= rlr3_meshCount) {
        if (count) *count = 0;
        return 0;
    }
    if (count) *count = g_meshes[meshId].vertCount;
    return &g_meshes[meshId].verts[0][0];
}

const float *RLR3_MeshNormals(int meshId) {
    if (meshId < 0 || meshId >= rlr3_meshCount) return 0;
    return &g_meshes[meshId].normals[0][0];
}

int RLR3_MeshGrid(int meshId, int *gw, int *gh) {
    if (meshId < 0 || meshId >= rlr3_meshCount) return -1;
    if (gw) *gw = g_meshes[meshId].gw;
    if (gh) *gh = g_meshes[meshId].gh;
    return 0;
}

int RLR3_MeshIndices(int meshId, const uint32_t **out) {
    if (meshId < 0 || meshId >= rlr3_meshCount || !out) return -1;
    RLR3_Mesh *m = &g_meshes[meshId];
    if (!m->used) return -1;
    *out = m->idx;
    return m->idxCount;
}

void RLR3_SetLOD(int meshId, int step) {
    if (meshId < 0 || meshId >= rlr3_meshCount) return;
    RLR3_Mesh *m = &g_meshes[meshId];
    RLR3_TerrainCfg cfg = { m->heightScale, m->gridStep, step };
    rlr3_build(m, m->srcHeights, m->srcW, m->srcH, &cfg);
}

/* ---------------- rutas: Catmull-Rom -------------------------------- */
static float rlr3_cr(float p0, float p1, float p2, float p3, float t) {
    float t2 = t * t, t3 = t2 * t;
    return 0.5f * ((2.0f * p1) + (-p0 + p2) * t +
                   (2.0f*p0 - 5.0f*p1 + 4.0f*p2 - p3) * t2 +
                   (-p0 + 3.0f*p1 - 3.0f*p2 + p3) * t3);
}

int RLR3_AddRoute(const float *waypoints, int n, int samples) {
    if (!waypoints || n < 2 || samples < 2) return -1;
    if (samples > RLR3_MAX_ROUTE_PTS) return -1;
    if (rlr3_routeCount >= RLR3_MAX_ROUTES) return -1;
    RLR3_Route *r = &g_routes[rlr3_routeCount];
    r->count = samples;
    for (int s = 0; s < samples; s++) {
        /* segmento global: s en [0, samples-1] -> f en [0, n-1] */
        float f = (float)s / (samples - 1) * (n - 1);
        int seg = (int)f;
        if (seg > n - 2) seg = n - 2;
        float t = f - seg;
        int i0 = seg > 0 ? seg - 1 : 0;
        int i1 = seg;
        int i2 = seg + 1;
        int i3 = seg + 2 < n ? seg + 2 : n - 1;
        r->pts[s][0] = rlr3_cr(waypoints[i0*3], waypoints[i1*3],
                               waypoints[i2*3], waypoints[i3*3], t);
        r->pts[s][1] = rlr3_cr(waypoints[i0*3+1], waypoints[i1*3+1],
                               waypoints[i2*3+1], waypoints[i3*3+1], t);
        r->pts[s][2] = rlr3_cr(waypoints[i0*3+2], waypoints[i1*3+2],
                               waypoints[i2*3+2], waypoints[i3*3+2], t);
    }
    r->magic = RLR3_MAGIC;
    r->used = 1;
    return rlr3_routeCount++;
}

const float *RLR3_RoutePts(int routeId, int *count) {
    if (routeId < 0 || routeId >= rlr3_routeCount) {
        if (count) *count = 0;
        return 0;
    }
    if (count) *count = g_routes[routeId].count;
    return &g_routes[routeId].pts[0][0];
}

void RLR3_SetQuality(int q) {
    if (q < 0) q = 0;
    if (q > 3) q = 3;
    rlr3_quality = q;
}

#else /* RLR3_DISABLED: stubs vacios */

int      RLR3_Init(uint32_t seed) { (void)seed; return 0; }
void     RLR3_Shutdown(void) {}
int      RLR3_TerrainFromHeight(const float *h, int w, int hh, const RLR3_TerrainCfg *c) { (void)h;(void)w;(void)hh;(void)c; return -1; }
int      RLR3_TerrainFromBytes(const uint8_t *b, int w, int h, const RLR3_TerrainCfg *c) { (void)b;(void)w;(void)h;(void)c; return -1; }
const float *RLR3_MeshVerts(int id, int *c) { (void)id; if(c)*c=0; return 0; }
const float *RLR3_MeshNormals(int id) { (void)id; return 0; }
int      RLR3_MeshGrid(int id, int *gw, int *gh) { (void)id;(void)gw;(void)gh; return -1; }
void     RLR3_SetLOD(int id, int s) { (void)id;(void)s; }
int      RLR3_AddRoute(const float *wp, int n, int s) { (void)wp;(void)n;(void)s; return -1; }
const float *RLR3_RoutePts(int id, int *c) { (void)id; if(c)*c=0; return 0; }
void     RLR3_SetQuality(int q) { (void)q; }

#endif /* RLR3_DISABLED */
