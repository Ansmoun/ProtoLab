/* rlr3_core.c — nucleo de Representacion 3D (7): heightmap->rejilla con
 * LOD y waypoints->Catmull-Rom remuestreado. Puro, determinista, sin malloc.
 * Ver docs/ENGINE.md.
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
    float    ox, oz;              /* offset de origen (RLR3_TerrainCfg) */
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

#ifndef RLR3_MAX_CHUNKS
#define RLR3_MAX_CHUNKS 64
#endif
#ifndef RLR3_CHUNK_MAX
#define RLR3_CHUNK_MAX 32      /* lado maximo del chunk (en verts) */
#endif
typedef struct RLR3_Chunk {
    int      used;
    int      gw, gh, vertCount, idxCount;
    float    verts[RLR3_CHUNK_MAX * RLR3_CHUNK_MAX][3];
    float    normals[RLR3_CHUNK_MAX * RLR3_CHUNK_MAX][3];
    uint32_t idx[6 * (RLR3_CHUNK_MAX - 1) * (RLR3_CHUNK_MAX - 1)];
    float    srcHeights[RLR3_CHUNK_MAX * RLR3_CHUNK_MAX];
    int      srcW, srcH;
    float    heightScale, gridStep;
    int      step;
    float    cx, cz;             /* centro del chunk en el mundo */
} RLR3_Chunk;
static RLR3_Chunk g_chunks[RLR3_MAX_CHUNKS];
static int rlr3_chunkCount = 0;

int RLR3_Init(uint32_t seed) {
    (void)seed;
    rlr3_quality = 3;
    rlr3_meshCount = 0;
    rlr3_routeCount = 0;
    rlr3_chunkCount = 0;
    memset(g_meshes, 0, sizeof(g_meshes));
    memset(g_routes, 0, sizeof(g_routes));
    memset(g_chunks, 0, sizeof(g_chunks));
    return 0;
}

void RLR3_Shutdown(void) {
    rlr3_meshCount = 0;
    rlr3_routeCount = 0;
    rlr3_chunkCount = 0;
    memset(g_meshes, 0, sizeof(g_meshes));
    memset(g_routes, 0, sizeof(g_routes));
    memset(g_chunks, 0, sizeof(g_chunks));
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
    m->ox = cfg->ox; m->oz = cfg->oz;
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
            m->verts[k][0] = si * gs + m->ox;
            m->verts[k][1] = hgt;
            m->verts[k][2] = sj * gs + m->oz;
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

/* ---- heightmap procedural (value noise fBm) -------------------------- */
/* Hash entero -> [0,1) determinista (PCG-style, sin estado). */
static float rlr3_hash01(uint32_t x, uint32_t y, uint32_t seed) {
    uint32_t h = x * 374761393u + y * 668265263u + seed * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (float)(h & 0xFFFFFFu) / (float)0xFFFFFFu;
}

static float rlr3_suave(float t) { return t * t * (3.0f - 2.0f * t); }

/* Value noise bilinear suavizado en la rejilla de 'celdas' unidades. */
static float rlr3_vnoise(float px, float pz, float cells, uint32_t seed) {
    float fx = px / cells, fz = pz / cells;
    int x0 = (int)fx, z0 = (int)fz;
    float tx = rlr3_suave(fx - (float)x0);
    float tz = rlr3_suave(fz - (float)z0);
    float n00 = rlr3_hash01((uint32_t)x0, (uint32_t)z0, seed);
    float n10 = rlr3_hash01((uint32_t)x0 + 1u, (uint32_t)z0, seed);
    float n01 = rlr3_hash01((uint32_t)x0, (uint32_t)z0 + 1u, seed);
    float n11 = rlr3_hash01((uint32_t)x0 + 1u, (uint32_t)z0 + 1u, seed);
    float a = n00 + (n10 - n00) * tx;
    float b = n01 + (n11 - n01) * tx;
    return a + (b - a) * tz;
}

int RLR3_HeightmapProcedural(float *heights, int w, int h,
                             float base, float amp, float frec,
                             int octavas, int ridg, uint32_t seed) {
    if (!heights || w <= 0 || h <= 0 || frec < 1.0f) return -1;
    if (octavas < 1) octavas = 1;
    if (octavas > 8) octavas = 8;
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            float acum = 0.0f, norm = 0.0f, cells = frec;
            for (int o = 0; o < octavas; o++) {
                float weight = 1.0f / (float)(1 << o);
                float n = rlr3_vnoise((float)i, (float)j, cells,
                                      seed + (uint32_t)o * 7919u);
                if (ridg) n = 1.0f - fabsf(2.0f * n - 1.0f);
                acum += n * weight;
                norm += weight;
                cells *= 2.0f;
            }
            float n = acum / norm;              /* [0,1] */
            heights[j * w + i] = base + amp * (2.0f * n - 1.0f);
        }
    }
    return 0;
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

/* ---------------- chunks + LOD geomorfico (v0.4) ---------------------- */
/* construye UN chunk desde un sub-rectangulo del heightmap global.
 * La posicion en el mundo conserva las coordenadas globales (offset). */
static int rlr3_chunk_build(RLR3_Chunk *c, const float *heights, int W,
                            int x0, int y0, int rw, int rh,
                            const RLR3_TerrainCfg *cfg) {
    int step = cfg->step >= 1 ? cfg->step : 1;
    int gw = (rw - 1) / step + 1;
    int gh = (rh - 1) / step + 1;
    if (gw * gh > RLR3_CHUNK_MAX * RLR3_CHUNK_MAX) return -1;
    float gs = cfg->gridStep > 0 ? cfg->gridStep : 1.0f;
    c->gw = gw; c->gh = gh;
    c->vertCount = gw * gh;
    c->heightScale = cfg->heightScale;
    c->gridStep = gs;
    c->srcW = rw; c->srcH = rh;
    for (int j = 0; j < rh; j++)
        for (int i = 0; i < rw; i++)
            c->srcHeights[j * rw + i] = heights[(y0 + j) * W + (x0 + i)];
    for (int j = 0; j < gh; j++) {
        for (int i = 0; i < gw; i++) {
            int si = i * step, sj = j * step;
            float hgt = c->srcHeights[sj * rw + si] * cfg->heightScale;
            int k = j * gw + i;
            c->verts[k][0] = (x0 + si) * gs;
            c->verts[k][1] = hgt;
            c->verts[k][2] = (y0 + sj) * gs;
        }
    }
    c->idxCount = 0;
    for (int j = 0; j < gh - 1; j++) {
        for (int i = 0; i < gw - 1; i++) {
            uint32_t v00 = (uint32_t)(j * gw + i);
            uint32_t v10 = (uint32_t)(j * gw + i + 1);
            uint32_t v01 = (uint32_t)((j + 1) * gw + i);
            uint32_t v11 = (uint32_t)((j + 1) * gw + i + 1);
            c->idx[c->idxCount++] = v00;
            c->idx[c->idxCount++] = v01;
            c->idx[c->idxCount++] = v10;
            c->idx[c->idxCount++] = v10;
            c->idx[c->idxCount++] = v01;
            c->idx[c->idxCount++] = v11;
        }
    }
    for (int j = 0; j < gh; j++) {
        for (int i = 0; i < gw; i++) {
            int k = j * gw + i;
            float hl = c->verts[j*gw + (i > 0 ? i-1 : i)][1];
            float hr = c->verts[j*gw + (i < gw-1 ? i+1 : i)][1];
            float hd = c->verts[(j > 0 ? j-1 : j)*gw + i][1];
            float hu = c->verts[(j < gh-1 ? j+1 : j)*gw + i][1];
            float dx = (hr - hl) / (2.0f * gs);
            float dz = (hu - hd) / (2.0f * gs);
            float len = sqrtf(dx*dx + 4.0f + dz*dz);
            if (len < 1e-6f) len = 1.0f;
            c->normals[k][0] = -dx / len;
            c->normals[k][1] = 2.0f / len;
            c->normals[k][2] = -dz / len;
        }
    }
    c->cx = (x0 + (rw - 1) * 0.5f) * gs;
    c->cz = (y0 + (rh - 1) * 0.5f) * gs;
    c->step = step;
    return 0;
}

int RLR3_ChunkedTerrain(const float *heights, int w, int h,
                        const RLR3_TerrainCfg *cfg, int chunkSize) {
    if (!heights || !cfg || w <= 1 || h <= 1) return -1;
    if (chunkSize < 8) chunkSize = 8;
    if (chunkSize > RLR3_CHUNK_MAX) chunkSize = RLR3_CHUNK_MAX;
    int ny = (h + chunkSize - 1) / chunkSize;
    int nx = (w + chunkSize - 1) / chunkSize;
    if (nx * ny > RLR3_MAX_CHUNKS) return -1;
    rlr3_chunkCount = 0;
    memset(g_chunks, 0, sizeof(g_chunks));
    for (int cy = 0; cy < ny; cy++) {
        for (int cx = 0; cx < nx; cx++) {
            int x0 = cx * chunkSize, y0 = cy * chunkSize;
            int rw = (x0 + chunkSize <= w) ? chunkSize : w - x0;
            int rh = (y0 + chunkSize <= h) ? chunkSize : h - y0;
            if (rw <= 1 || rh <= 1) continue;
            RLR3_Chunk *c = &g_chunks[rlr3_chunkCount];
            if (rlr3_chunk_build(c, heights, w, x0, y0, rw, rh, cfg) != 0)
                return -1;
            c->used = 1;
            rlr3_chunkCount++;
        }
    }
    return rlr3_chunkCount > 0 ? rlr3_chunkCount : -1;
}

int RLR3_ChunkCount(void) { return rlr3_chunkCount; }

const float *RLR3_ChunkVerts(int chunkId, int *count) {
    if (chunkId < 0 || chunkId >= rlr3_chunkCount) {
        if (count) *count = 0;
        return 0;
    }
    if (count) *count = g_chunks[chunkId].vertCount;
    return &g_chunks[chunkId].verts[0][0];
}

const float *RLR3_ChunkNormals(int chunkId) {
    if (chunkId < 0 || chunkId >= rlr3_chunkCount) return 0;
    return &g_chunks[chunkId].normals[0][0];
}

int RLR3_ChunkGrid(int chunkId, int *gw, int *gh) {
    if (chunkId < 0 || chunkId >= rlr3_chunkCount) return -1;
    if (gw) *gw = g_chunks[chunkId].gw;
    if (gh) *gh = g_chunks[chunkId].gh;
    return 0;
}

int RLR3_ChunkIndices(int chunkId, const uint32_t **out) {
    if (chunkId < 0 || chunkId >= rlr3_chunkCount || !out) return -1;
    *out = g_chunks[chunkId].idx;
    return g_chunks[chunkId].idxCount;
}

int RLR3_ChunkStep(int chunkId) {
    if (chunkId < 0 || chunkId >= rlr3_chunkCount) return -1;
    return g_chunks[chunkId].step;
}

void RLR3_ChunkLOD(float camX, float camZ, int stepNear, int stepFar,
                   float distNear, float distFar) {
    if (stepNear < 1) stepNear = 1;
    if (stepFar < 1) stepFar = 1;
    if (distFar <= distNear) distFar = distNear + 1e-3f;
    for (int i = 0; i < rlr3_chunkCount; i++) {
        RLR3_Chunk *c = &g_chunks[i];
        float dx = c->cx - camX, dz = c->cz - camZ;
        float d = sqrtf(dx*dx + dz*dz);
        int target;
        if (d <= distNear) target = stepNear;
        else if (d >= distFar) target = stepFar;
        else {
            float t = (d - distNear) / (distFar - distNear);
            target = stepNear + (int)((stepFar - stepNear) * t);
            if (target < 1) target = 1;
        }
        if (target == c->step) continue;   /* solo rebuild al cambiar */
        RLR3_TerrainCfg cfg = { c->heightScale, c->gridStep, target, 0.0f, 0.0f };
        float keepCx = c->cx, keepCz = c->cz;
        rlr3_chunk_build(c, c->srcHeights, c->srcW, 0, 0,
                         c->srcW, c->srcH, &cfg);
        c->cx = keepCx; c->cz = keepCz;    /* el centro es global */
    }
}

/* ---------------- columnas voxel (Comanche) --------------------------- */
static int rlr3_vclamp(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

static uint32_t rlr3_voxelPalette(float hn) {
    /* paleta por altura normalizada [0,1]: agua->pradera->roca->nieve */
    if (hn < 0.0f) hn = 0.0f;
    if (hn > 1.0f) hn = 1.0f;
    float r, g, b;
    if (hn < 0.30f) {              /* agua/pradera baja */
        float t = hn / 0.30f;
        r = 30.0f + t * 30.0f; g = 90.0f + t * 55.0f; b = 160.0f - t * 40.0f;
    } else if (hn < 0.65f) {       /* pradera -> roca */
        float t = (hn - 0.30f) / 0.35f;
        r = 60.0f + t * 65.0f; g = 145.0f - t * 20.0f; b = 120.0f - t * 60.0f;
    } else {                        /* roca -> nieve */
        float t = (hn - 0.65f) / 0.35f;
        r = 125.0f + t * 115.0f; g = 125.0f + t * 117.0f; b = 60.0f + t * 188.0f;
    }
    return ((uint32_t)rlr3_vclamp((int)r) << 0)
         | ((uint32_t)rlr3_vclamp((int)g) << 8)
         | ((uint32_t)rlr3_vclamp((int)b) << 16)
         | (uint32_t)0xFF000000u;
}

void RLR3_VoxelRender(int meshId, uint8_t *out, int w, int h,
                      float camX, float camZ, float camH,
                      float pitch, float fov) {
    if (meshId < 0 || meshId >= rlr3_meshCount || !out) return;
    if (w <= 0 || h <= 0 || w > 640 || h > 400) return;
    RLR3_Mesh *m = &g_meshes[meshId];
    if (!m->used) return;

    /* fondo: cielo degradado arriba/abajo */
    for (int y = 0; y < h; y++) {
        float t = (float)y / (float)h;
        uint8_t r = (uint8_t)(90 + 60 * t);
        uint8_t g = (uint8_t)(140 + 50 * t);
        uint8_t b = (uint8_t)(200 + 30 * t);
        for (int x = 0; x < w; x++) {
            uint8_t *p = &out[((size_t)y * w + x) * 4];
            p[0] = r; p[1] = g; p[2] = b; p[3] = 255;
        }
    }

    int ybuf[640];
    float halfFov = tanf(fov * 0.5f);
    float horizon = h * 0.5f + pitch;
    int sw = m->srcW, sh = m->srcH;
    float hs = m->heightScale, gs = m->gridStep;

    for (int x = 0; x < w; x++) {
        float ndc = ((float)x + 0.5f) / (float)w * 2.0f - 1.0f;
        float ang = atanf(ndc * halfFov);          /* yaw de la columna */
        float dx = sinf(ang), dz = cosf(ang);
        int ytop = h;
        float dist = 1.0f, dstep = 1.0f;
        while (dist < 220.0f && ytop > 0) {
            float px = camX + dx * dist * gs;
            float pz = camZ + dz * dist * gs;
            /* muestra del heightmap origen con clamp (sin wrap) */
            int mi = (int)(px / gs); if (mi < 0) mi = 0; if (mi >= sw) mi = sw - 1;
            int mj = (int)(pz / gs); if (mj < 0) mj = 0; if (mj >= sh) mj = sh - 1;
            float hn = m->srcHeights[mj * sw + mi];
            float ground = hn * hs;
            int sy = (int)((camH - ground) / dist + horizon);
            if (sy < ytop) {
                if (sy < 0) sy = 0;
                uint32_t col = rlr3_voxelPalette(hn);
                for (int yy = sy; yy < ytop; yy++) {
                    uint8_t *p = &out[((size_t)yy * w + x) * 4];
                    p[0] = (uint8_t)(col & 0xFF);
                    p[1] = (uint8_t)((col >> 8) & 0xFF);
                    p[2] = (uint8_t)((col >> 16) & 0xFF);
                    p[3] = 255;
                }
                ytop = sy;
            }
            dist += dstep;
            dstep += 1.0f;            /* muestreo progresivo (epoca) */
        }
        ybuf[x] = ytop;
        (void)ybuf;
    }
}

void RLR3_SetLOD(int meshId, int step) {
    if (meshId < 0 || meshId >= rlr3_meshCount) return;
    RLR3_Mesh *m = &g_meshes[meshId];
    RLR3_TerrainCfg cfg = { m->heightScale, m->gridStep, step, m->ox, m->oz };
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
int      RLR3_ChunkedTerrain(const float *h, int w, int hh, const RLR3_TerrainCfg *c, int s) { (void)h;(void)w;(void)hh;(void)c;(void)s; return -1; }
int      RLR3_ChunkCount(void) { return 0; }
const float *RLR3_ChunkVerts(int id, int *n) { (void)id; if (n) *n = 0; return 0; }
const float *RLR3_ChunkNormals(int id) { (void)id; return 0; }
int      RLR3_ChunkGrid(int id, int *a, int *b) { (void)id;(void)a;(void)b; return -1; }
int      RLR3_ChunkIndices(int id, const uint32_t **o) { (void)id;(void)o; return -1; }
int      RLR3_ChunkStep(int id) { (void)id; return -1; }
void     RLR3_ChunkLOD(float a, float b, int c, int d, float e, float f) { (void)a;(void)b;(void)c;(void)d;(void)e;(void)f; }

#endif /* RLR3_DISABLED */
