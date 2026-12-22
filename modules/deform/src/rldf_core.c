/* rldf_core.c — nucleo de Deformacion (19): material + impactos +
 * recuperacion elastica/plastica sobre buffers de vertices.
 * Puro, determinista, sin malloc. Ver docs/ENGINE.md.
 */
#include "rldf.h"

#include <math.h>
#include <string.h>

#ifndef RLDF_DISABLED

#define RLDF_MAGIC 0x524C4446u /* RLDF */

#ifndef RLDF_PI
#define RLDF_PI 3.14159265358979f
#endif

static int rldf_quality = 3;

#ifndef RLDF_PBD_CONS
#define RLDF_PBD_CONS 16384   /* 4096 verts x 4 vecinos */
#endif
#ifndef RLDF_PBD_K
#define RLDF_PBD_K 4          /* vecinos por vertice en el reposo */
#endif

/* estado del viento (global: una brisa por mundo) */
static float rldf_windDir[3] = { 0, 0, 0 };
static float rldf_windStr = 0.0f;
static float rldf_windGust = 1.0f;
static float rldf_time = 0.0f;
static int rldf_meshCount = 0;

typedef struct RLDF_Mesh {
    uint32_t magic;
    int      used;
    int      vertCount;
    float    base[RLDF_MAX_VERTS][3];    /* posiciones originales   */
    float    pos[RLDF_MAX_VERTS][3];     /* posiciones deformadas   */
    float    elastic[RLDF_MAX_VERTS][3]; /* parte que vuelve        */
    float    morph[RLDF_MAX_VERTS][3];   /* target B (si hay)       */
    int      hasMorph;
    float    morphW;
    RLDF_Material mat;
    /* solver PBD suave (v0.5): vecinos-K del reposo */
    int      pbdOn;
    float    pbdStiff;
    int      pbdIters;
    int      consCount;
    struct { int a, b; float rest; } cons[RLDF_PBD_CONS];
} RLDF_Mesh;

static RLDF_Mesh g_meshes[RLDF_MAX_MESHES];

/* ---------------- materiales predefinidos (surface types) ---------- */
RLDF_Material RLDF_Metal(void) {
    RLDF_Material m = { 0.35f, 0.10f, 0.85f, 0.6f };
    return m;
}
RLDF_Material RLDF_Rubber(void) {
    RLDF_Material m = { 0.80f, 0.90f, 0.05f, 0.4f };
    return m;
}
RLDF_Material RLDF_Clay(void) {
    RLDF_Material m = { 0.60f, 0.00f, 1.00f, 1.0f };
    return m;
}

/* ---------------- ciclo de vida ------------------------------------ */
int RLDF_Init(uint32_t seed) {
    (void)seed;
    rldf_meshCount = 0;
    rldf_quality = 3;
    memset(g_meshes, 0, sizeof(g_meshes));
    rldf_windStr = 0.0f;          /* calma tras re-init */
    rldf_time = 0.0f;             /* fase de rafaga determinista */
    return 0;
}

void RLDF_Shutdown(void) {
    memset(g_meshes, 0, sizeof(g_meshes));
    rldf_meshCount = 0;
}

int RLDF_AddMesh(const float *vertices, int count, const RLDF_Material *mat) {
    if (!vertices || count <= 0 || count > RLDF_MAX_VERTS) return -1;
    if (rldf_meshCount >= RLDF_MAX_MESHES) return -1;
    RLDF_Mesh *m = &g_meshes[rldf_meshCount];
    int id = rldf_meshCount++;
    m->magic = RLDF_MAGIC;
    m->used = 1;
    m->vertCount = count;
    for (int i = 0; i < count; i++) {
        m->base[i][0] = vertices[i*3+0];
        m->base[i][1] = vertices[i*3+1];
        m->base[i][2] = vertices[i*3+2];
        m->pos[i][0]  = m->base[i][0];
        m->pos[i][1]  = m->base[i][1];
        m->pos[i][2]  = m->base[i][2];
        m->elastic[i][0] = m->elastic[i][1] = m->elastic[i][2] = 0.0f;
    }
    m->mat = mat ? *mat : RLDF_Metal();
    return id;
}

/* ---------------- configuracion ------------------------------------ */
void RLDF_SetMaterial(int meshId, const RLDF_Material *mat) {
    if (meshId < 0 || meshId >= rldf_meshCount || !mat) return;
    g_meshes[meshId].mat = *mat;
}

void RLDF_SetQuality(int q) {
    if (q < 0) q = 0;
    if (q > 3) q = 3;
    rldf_quality = q;
}

/* ---------------- impacto ------------------------------------------ */
void RLDF_Impact(int meshId, const float point[3], const float dir[3],
                 float strength, float radius) {
    if (meshId < 0 || meshId >= rldf_meshCount || !point || !dir) return;
    if (radius <= 0.0f || strength <= 0.0f) return;
    RLDF_Mesh *m = &g_meshes[meshId];
    /* direccion normalizada una sola vez (kernel barato por vertice) */
    float dl = sqrtf(dir[0]*dir[0] + dir[1]*dir[1] + dir[2]*dir[2]);
    if (dl < 1e-6f) return;
    float nx = dir[0]/dl, ny = dir[1]/dl, nz = dir[2]/dl;
    float depth = strength * m->mat.stiffness;

    /* calidad: en niveles bajos se salta vertices alternos del calculo
     * de distancia (submuestra del kernel; el hundimiento es suave) */
    int step = (rldf_quality >= 2) ? 1 : (rldf_quality == 1 ? 2 : 4);
    for (int i = 0; i < m->vertCount; i += step) {
        float dx = m->pos[i][0] - point[0];
        float dy = m->pos[i][1] - point[1];
        float dz = m->pos[i][2] - point[2];
        float d = sqrtf(dx*dx + dy*dy + dz*dz);
        if (d > radius) continue;
        float t = d / radius;
        float k = 1.0f - t*t;              /* kernel suave 1-t^2 */
        float sink = depth * k;
        float sx = nx*sink, sy = ny*sink, sz = nz*sink;
        /* plastico: queda. elastico: vuelve. */
        float px = sx * m->mat.plasticity;
        float py = sy * m->mat.plasticity;
        float pz = sz * m->mat.plasticity;
        float ex = sx - px, ey = sy - py, ez = sz - pz;
        m->pos[i][0] += px + ex; m->pos[i][1] += py + ey; m->pos[i][2] += pz + ez;
        m->elastic[i][0] += ex;  m->elastic[i][1] += ey;  m->elastic[i][2] += ez;
        /* vecinos salteados por calidad: heredan el kernel del vecino
         * previo (misma suavidad, mitad de coste) */
        for (int j = i+1; j < (i+step < m->vertCount ? i+step : m->vertCount); j++) {
            m->pos[j][0] = m->base[j][0] + (m->pos[i][0] - m->base[i][0]) * 0.9f;
            m->pos[j][1] = m->base[j][1] + (m->pos[i][1] - m->base[i][1]) * 0.9f;
            m->pos[j][2] = m->base[j][2] + (m->pos[i][2] - m->base[i][2]) * 0.9f;
            m->elastic[j][0] = m->elastic[i][0] * 0.9f;
            m->elastic[j][1] = m->elastic[i][1] * 0.9f;
            m->elastic[j][2] = m->elastic[i][2] * 0.9f;
        }
    }
}

/* Deformacion estilizada: aplastar en un eje (factor<1), estirar los
 * otros dos para conservar aproximadamente el volumen. */
void RLDF_Squash(int meshId, int axis, float factor) {
    if (meshId < 0 || meshId >= rldf_meshCount) return;
    if (axis < 0 || axis > 2) return;
    if (factor <= 0.0f) factor = 0.01f;
    RLDF_Mesh *m = &g_meshes[meshId];
    float inv = 1.0f / sqrtf(factor > 0.0001f ? factor : 0.0001f);
    for (int i = 0; i < m->vertCount; i++) {
        float v[3] = { m->pos[i][0], m->pos[i][1], m->pos[i][2] };
        v[axis] *= factor;
        for (int a = 0; a < 3; a++) if (a != axis) v[a] *= inv;
        m->pos[i][0] = v[0]; m->pos[i][1] = v[1]; m->pos[i][2] = v[2];
    }
}

/* ---------------- operadores estilizados ----------------------------- */
/* Aplica el operador sobre un vertice (matematica pura, sin estado). */
static void rldf_op_vertex(const RLDF_OpCfg *op, float v[3]) {
    int a = op->axis;
    if (a < 0 || a > 2) return;
    int p = (a + 1) % 3, q = (a + 2) % 3;
    float out[3] = { v[0], v[1], v[2] };
    if (op->op == RLDF_OP_BEND) {
        /* curvatura circular de radio 1/amp (estándar de DCC/demoscene):
         * cada corte perpendicular rota θ = amp·coord alrededor del
         * centro (0, r). amp->0 -> cos->1, sin->0 -> identidad */
        float th = op->amp * v[a];
        float r  = 1.0f / op->amp;
        float da = v[a], dp = v[p];
        out[a] = da * cosf(th) + (r - dp) * sinf(th);
        out[p] = r - (r - dp) * cosf(th) + da * sinf(th);
    } else if (op->op == RLDF_OP_TWIST) {
        float th = op->amp * v[a];
        float c = cosf(th), s = sinf(th);
        out[p] = v[p] * c - v[q] * s;
        out[q] = v[p] * s + v[q] * c;
    } else if (op->op == RLDF_OP_WAVE) {
        out[p] = v[p] + op->amp * sinf(v[a] * op->freq + op->phase);
    }
    v[0] = out[0]; v[1] = out[1]; v[2] = out[2];
}

void RLDF_SetOperator(int meshId, const RLDF_OpCfg *cfg) {
    if (meshId < 0 || meshId >= rldf_meshCount) return;
    RLDF_Mesh *m = &g_meshes[meshId];
    if (!cfg || cfg->op == RLDF_OP_NONE) {
        for (int i = 0; i < m->vertCount; i++) {
            m->pos[i][0] = m->base[i][0];
            m->pos[i][1] = m->base[i][1];
            m->pos[i][2] = m->base[i][2];
        }
        return;
    }
    for (int i = 0; i < m->vertCount; i++) {
        float v[3] = { m->base[i][0], m->base[i][1], m->base[i][2] };
        rldf_op_vertex(cfg, v);
        m->pos[i][0] = v[0]; m->pos[i][1] = v[1]; m->pos[i][2] = v[2];
    }
}

void RLDF_SetWind(const float dir[3], float strength, float gustFreq) {
    if (!dir || strength <= 0.0f) {
        rldf_windStr = 0.0f;
        return;
    }
    float l = sqrtf(dir[0]*dir[0] + dir[1]*dir[1] + dir[2]*dir[2]);
    if (l < 1e-6f) { rldf_windStr = 0.0f; return; }
    rldf_windDir[0] = dir[0] / l;
    rldf_windDir[1] = dir[1] / l;
    rldf_windDir[2] = dir[2] / l;
    rldf_windStr = strength;
    rldf_windGust = gustFreq > 0.0f ? gustFreq : 0.0f;
}

/* ---------------- morph targets ---------------------------------------- */
int RLDF_SetMorph(int meshId, const float *target, int count) {
    if (meshId < 0 || meshId >= rldf_meshCount) return -1;
    RLDF_Mesh *m = &g_meshes[meshId];
    if (!target || count != m->vertCount) {
        m->hasMorph = 0;
        for (int i = 0; i < m->vertCount; i++) {
            m->pos[i][0] = m->base[i][0];
            m->pos[i][1] = m->base[i][1];
            m->pos[i][2] = m->base[i][2];
        }
        return -1;
    }
    memcpy(m->morph, target, (size_t)count * 3 * sizeof(float));
    m->hasMorph = 1;
    if (m->morphW <= 0.0f) m->morphW = 0.0f;
    if (m->morphW >= 1.0f) m->morphW = 1.0f;
    return 0;
}

void RLDF_MorphWeight(int meshId, float w) {
    if (meshId < 0 || meshId >= rldf_meshCount) return;
    RLDF_Mesh *m = &g_meshes[meshId];
    m->morphW = w;
    if (m->morphW < 0.0f) m->morphW = 0.0f;
    if (m->morphW > 1.0f) m->morphW = 1.0f;
    if (!m->hasMorph) return;
    for (int i = 0; i < m->vertCount; i++) {
        m->pos[i][0] = m->base[i][0]
                     + (m->morph[i][0] - m->base[i][0]) * m->morphW;
        m->pos[i][1] = m->base[i][1]
                     + (m->morph[i][1] - m->base[i][1]) * m->morphW;
        m->pos[i][2] = m->base[i][2]
                     + (m->morph[i][2] - m->base[i][2]) * m->morphW;
    }
}

/* ---------------- solver PBD suave ---------------------------------- */
int RLDF_SetPBD(int meshId, float stiffness, int iterations) {
    if (meshId < 0 || meshId >= rldf_meshCount) return -1;
    RLDF_Mesh *m = &g_meshes[meshId];
    if (stiffness <= 0.0f || iterations <= 0) {
        m->pbdOn = 0;
        m->consCount = 0;
        return 0;
    }
    if (stiffness > 1.0f) stiffness = 1.0f;
    if (iterations > 16) iterations = 16;
    m->pbdStiff = stiffness;
    m->pbdIters = iterations;
    /* topologia: K vecinos mas cercanos en el reposo (O(n^2) UNA vez;
     * insercion por seleccion, sin malloc) */
    m->consCount = 0;
    for (int i = 0; i < m->vertCount; i++) {
        float bd[RLDF_PBD_K];
        int   bi[RLDF_PBD_K];
        for (int k = 0; k < RLDF_PBD_K; k++) { bd[k] = 1e30f; bi[k] = -1; }
        for (int j = 0; j < m->vertCount; j++) {
            if (j == i) continue;
            float dx = m->base[j][0]-m->base[i][0];
            float dy = m->base[j][1]-m->base[i][1];
            float dz = m->base[j][2]-m->base[i][2];
            float d = dx*dx + dy*dy + dz*dz;
            for (int k = 0; k < RLDF_PBD_K; k++) {
                if (d < bd[k]) {
                    for (int q = RLDF_PBD_K-1; q > k; q--) {
                        bd[q] = bd[q-1]; bi[q] = bi[q-1];
                    }
                    bd[k] = d; bi[k] = j;
                    break;
                }
            }
        }
        for (int k = 0; k < RLDF_PBD_K; k++) {
            int j = bi[k];
            if (j < 0 || j <= i) continue;   /* cada arista una vez */
            if (m->consCount >= RLDF_PBD_CONS) break;
            float dx = m->base[j][0]-m->base[i][0];
            float dy = m->base[j][1]-m->base[i][1];
            float dz = m->base[j][2]-m->base[i][2];
            m->cons[m->consCount].a = i;
            m->cons[m->consCount].b = j;
            m->cons[m->consCount].rest = sqrtf(dx*dx+dy*dy+dz*dz);
            m->consCount++;
        }
    }
    m->pbdOn = 1;
    return 0;
}

int RLDF_PBDConstraints(int meshId) {
    if (meshId < 0 || meshId >= rldf_meshCount) return -1;
    const RLDF_Mesh *m = &g_meshes[meshId];
    return m->pbdOn ? m->consCount : -1;
}

/* ---------------- tick: la parte elastica vuelve ------------------- */
void RLDF_Tick(float dt) {
    if (dt <= 0) return;
    rldf_time += dt;
    /* rafaga: onda senoidal sobre la fuerza (barata, determinista) */
    float gust = 1.0f;
    if (rldf_windStr > 0.0f && rldf_windGust > 0.0f)
        gust = 0.7f + 0.3f * sinf(rldf_time * rldf_windGust);
    float wstep = rldf_windStr * gust * dt;
    for (int mi = 0; mi < rldf_meshCount; mi++) {
        RLDF_Mesh *m = &g_meshes[mi];
        float rec = 1.0f - powf(1.0f - m->mat.recovery, dt); /* frame-rate indep */
        if (rec < 0.0f) rec = 0.0f;
        if (rec > 1.0f) rec = 1.0f;
        float damp = 1.0f - m->mat.damping * 0.5f;
        for (int i = 0; i < m->vertCount; i++) {
            if (wstep > 0.0f) {
                /* el viento entra por el buffer elastico: con recovery
                 * alto hay equilibrio (sag); al cortar, vuelve solo */
                float wx = rldf_windDir[0] * wstep;
                float wy = rldf_windDir[1] * wstep;
                float wz = rldf_windDir[2] * wstep;
                m->pos[i][0] += wx; m->pos[i][1] += wy; m->pos[i][2] += wz;
                m->elastic[i][0] += wx; m->elastic[i][1] += wy; m->elastic[i][2] += wz;
            }
            if (m->elastic[i][0] == 0 && m->elastic[i][1] == 0 && m->elastic[i][2] == 0)
                continue;
            float ex = m->elastic[i][0] * rec * damp;
            float ey = m->elastic[i][1] * rec * damp;
            float ez = m->elastic[i][2] * rec * damp;
            m->pos[i][0] -= m->elastic[i][0] - ex;
            m->pos[i][1] -= m->elastic[i][1] - ey;
            m->pos[i][2] -= m->elastic[i][2] - ez;
            m->elastic[i][0] = ex; m->elastic[i][1] = ey; m->elastic[i][2] = ez;
        }
        /* PBD despues de la recuperacion: cohesion de la forma. Orden
         * fijo de restricciones (Gauss-Seidel) = determinista. */
        if (m->pbdOn) {
            float k = m->pbdStiff;
            for (int it = 0; it < m->pbdIters; it++) {
                for (int c = 0; c < m->consCount; c++) {
                    int a = m->cons[c].a, b = m->cons[c].b;
                    float dx = m->pos[b][0]-m->pos[a][0];
                    float dy = m->pos[b][1]-m->pos[a][1];
                    float dz = m->pos[b][2]-m->pos[a][2];
                    float d = sqrtf(dx*dx + dy*dy + dz*dz);
                    if (d < 1e-6f) continue;
                    float corr = (d - m->cons[c].rest) / d
                               * 0.5f * k;
                    m->pos[a][0] += dx * corr;
                    m->pos[a][1] += dy * corr;
                    m->pos[a][2] += dz * corr;
                    m->pos[b][0] -= dx * corr;
                    m->pos[b][1] -= dy * corr;
                    m->pos[b][2] -= dz * corr;
                }
            }
        }
    }
}

/* ---------------- consulta ----------------------------------------- */
const float *RLDF_GetVertices(int meshId, int *count) {
    if (meshId < 0 || meshId >= rldf_meshCount) {
        if (count) *count = 0;
        return 0;
    }
    if (count) *count = g_meshes[meshId].vertCount;
    return &g_meshes[meshId].pos[0][0];
}

float RLDF_MaxDisplacement(int meshId) {
    if (meshId < 0 || meshId >= rldf_meshCount) return 0.0f;
    RLDF_Mesh *m = &g_meshes[meshId];
    float maxd = 0.0f;
    for (int i = 0; i < m->vertCount; i++) {
        float dx = m->pos[i][0]-m->base[i][0];
        float dy = m->pos[i][1]-m->base[i][1];
        float dz = m->pos[i][2]-m->base[i][2];
        float d = sqrtf(dx*dx+dy*dy+dz*dz);
        if (d > maxd) maxd = d;
    }
    return maxd;
}

int RLDF_MeshVertexCount(int meshId) {
    if (meshId < 0 || meshId >= rldf_meshCount) return 0;
    return g_meshes[meshId].vertCount;
}

#else /* RLDF_DISABLED: stubs vacios */

RLDF_Material RLDF_Metal(void)  { RLDF_Material m = {0,0,0,0}; return m; }
RLDF_Material RLDF_Rubber(void) { RLDF_Material m = {0,0,0,0}; return m; }
RLDF_Material RLDF_Clay(void)   { RLDF_Material m = {0,0,0,0}; return m; }
int      RLDF_Init(uint32_t seed) { (void)seed; return 0; }
void     RLDF_Shutdown(void) {}
int      RLDF_AddMesh(const float *v, int c, const RLDF_Material *m) { (void)v;(void)c;(void)m; return -1; }
void     RLDF_SetMaterial(int id, const RLDF_Material *m) { (void)id;(void)m; }
void     RLDF_SetQuality(int q) { (void)q; }
void     RLDF_Impact(int id, const float p[3], const float d[3], float s, float r) { (void)id;(void)p;(void)d;(void)s;(void)r; }
void     RLDF_Squash(int id, int ax, float f) { (void)id;(void)ax;(void)f; }
void     RLDF_SetOperator(int id, const RLDF_OpCfg *c) { (void)id;(void)c; }
void     RLDF_SetWind(const float dir[3], float st, float gf) { (void)dir;(void)st;(void)gf; }
int      RLDF_SetMorph(int id, const float *t, int c) { (void)id;(void)t;(void)c; return -1; }
int      RLDF_SetPBD(int id, float s, int it) { (void)id;(void)s;(void)it; return -1; }
int      RLDF_PBDConstraints(int id) { (void)id; return -1; }
void     RLDF_MorphWeight(int id, float w) { (void)id;(void)w; }
void     RLDF_Tick(float dt) { (void)dt; }
const float *RLDF_GetVertices(int id, int *c) { (void)id; if(c)*c=0; return 0; }
float    RLDF_MaxDisplacement(int id) { (void)id; return 0.0f; }
int      RLDF_MeshVertexCount(int id) { (void)id; return 0; }

#endif /* RLDF_DISABLED */
