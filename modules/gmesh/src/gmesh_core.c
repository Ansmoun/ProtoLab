/* gmesh_core.c — núcleo de gmesh: geometría en pools y texturas administradas. */
#include "gmesh.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define STBI_NO_STDIO
#define STBI_FAILURE_USERMSG
#define STB_IMAGE_IMPLEMENTATION
#include "../vendor/stb/stb_image.h"

/* ------------------------------------------------------------ estado */

typedef struct GMELODState {
    uint32_t fmt;
    uint32_t vertFirst;   /* offset en BYTES en el pool de vértices */
    uint32_t vertCount;
    uint32_t indexFirst;  /* offset en ÍNDICES en el pool de índices */
    uint32_t indexCount;
    uint32_t stride;
    float    errPx;
    int      sealed;      /* prefijo compatible con GMELodInfo */
    uint32_t maxVerts;    /* solo mientras el LOD está en curso */
    uint32_t maxIndices;
    int      state;       /* interno: 0 vacío, 1 en curso, 2 sellado */
} GMELODState;

typedef struct GME_Mesh {
    char         name[GME_MAX_NAME];
    int          live;
    GMELODState lods[GME_MAX_LODS];
} GME_Mesh;

typedef struct GME_MaterialBuild {
    int source_material;
    int texture_id;
} GME_MaterialBuild;

typedef struct GME_TextureBuild {
    int source_image;
    GME_Texture texture;
} GME_TextureBuild;

typedef struct GMEMaterialState {
    GME_MaterialRange* ranges;
    uint32_t range_count;
    size_t range_cap;
    GME_MaterialBuild* materials;
    uint32_t material_count;
    size_t material_cap;
    GME_TextureBuild* textures;
    uint32_t texture_count;
    size_t texture_cap;
} GMEMaterialState;

#define GME_STRIDE_MAX 52u
#define GME_VPOOL_BYTES ((uint64_t)GME_MAX_VERTICES * GME_STRIDE_MAX)

static GME_Mesh  g_meshes[GME_MAX_MESHES];
static uint8_t   g_vpool[GME_MAX_VERTICES * GME_STRIDE_MAX];
static uint16_t  g_ipool[GME_MAX_INDICES];
static uint32_t  g_vpoolVerts;   /* cursor de CANTIDAD de vértices */
static uint32_t  g_vpoolBytes;   /* cursor de BYTES del pool */
static uint32_t  g_ipoolUsed;
static int       g_openMesh = -1;
static int       g_openLod  = -1;
static GMEStats g_stats;
static char      g_error[64];
static GMEMaterialState g_materials[GME_MAX_MESHES][GME_MAX_LODS];

static void gme_material_state_clear(GMEMaterialState* state)
{
    if (!state) return;
    for (uint32_t i = 0; i < state->texture_count; i++) {
        stbi_image_free((void*)state->textures[i].texture.rgba8);
    }
    free(state->ranges);
    free(state->materials);
    free(state->textures);
    memset(state, 0, sizeof(*state));
}

static void gme_material_state_free(int mesh, int lod)
{
    if (mesh < 0 || mesh >= GME_MAX_MESHES || lod < 0 || lod >= GME_MAX_LODS) return;
    gme_material_state_clear(&g_materials[mesh][lod]);
}

static void gme_set_error(const char* m) {
    uint32_t i = 0;
    while (m[i] && i < sizeof(g_error) - 1) { g_error[i] = m[i]; i++; }
    g_error[i] = 0;
}

static int gme_mesh_ok(int mesh) {
    return mesh >= 0 && mesh < GME_MAX_MESHES && g_meshes[mesh].live;
}

static int gme_lod_ok(int lod) { return lod >= 0 && lod < GME_MAX_LODS; }

static int gme_builder_busy(void) { return g_openMesh >= 0; }

/* ------------------------------------------------------- ciclo de vida */

int GME_Init(void) {
    for (int mesh = 0; mesh < GME_MAX_MESHES; mesh++) {
        for (int lod = 0; lod < GME_MAX_LODS; lod++) {
            gme_material_state_clear(&g_materials[mesh][lod]);
        }
    }
    memset(g_meshes, 0, sizeof(g_meshes));
    memset(g_vpool, 0, sizeof(g_vpool));
    memset(g_ipool, 0, sizeof(g_ipool));
    g_vpoolVerts = 0;
    g_vpoolBytes = 0;
    g_ipoolUsed  = 0;
    g_openMesh   = -1;
    g_openLod    = -1;
    memset(&g_stats, 0, sizeof(g_stats));
    gme_set_error("ok");
    return GME_OK;
}

void GME_Shutdown(void) { GME_Init(); }

/* ------------------------------------------------------- tabla de mallas */

int GME_MeshCreate(const char* name) {
    if (!name) { gme_set_error("nombre NULL"); return -1; }
    uint32_t len = 0;
    while (name[len] && len < GME_MAX_NAME) len++;
    if (len >= GME_MAX_NAME) { gme_set_error("nombre largo"); return -1; }
    for (int i = 0; i < GME_MAX_MESHES; i++) {
        if (!g_meshes[i].live) {
            memset(&g_meshes[i], 0, sizeof(GME_Mesh));
            for (uint32_t k = 0; k <= len; k++) g_meshes[i].name[k] = name[k];
            g_meshes[i].live = 1;
            g_stats.meshesLive++;
            g_stats.meshesTotal++;
            gme_set_error("ok");
            return i;
        }
    }
    gme_set_error("tabla de mallas llena");
    return -1;
}

int GME_MeshDestroy(int mesh) {
    if (!gme_mesh_ok(mesh)) { gme_set_error("id malo"); return GME_ERR_ARG; }
    if (g_openMesh == mesh) { g_openMesh = -1; g_openLod = -1; }
    for (int lod = 0; lod < GME_MAX_LODS; lod++) {
        gme_material_state_free(mesh, lod);
    }
    g_meshes[mesh].live = 0;
    g_stats.meshesLive--;
    g_stats.destroyedTotal++;
    gme_set_error("ok");
    return GME_OK;
}

int GME_MeshCount(void) { return (int)g_stats.meshesLive; }

const char* GME_MeshName(int mesh) {
    if (!gme_mesh_ok(mesh)) return 0;
    return g_meshes[mesh].name;
}

int GME_MeshLods(int mesh) {
    if (!gme_mesh_ok(mesh)) return 0;
    int n = 0;
    for (int l = 0; l < GME_MAX_LODS; l++)
        if (g_meshes[mesh].lods[l].state != 0) n++;
    return n;
}

/* ------------------------------------------------------------- builder */

uint32_t GME_Stride(uint32_t fmt) {
    if (fmt & ~GME_VF_VALID) return 0;
    if (!(fmt & GME_VF_POS)) return 0;
    uint32_t s = 12u;
    if (fmt & GME_VF_NORMAL)  s += 12u;
    if (fmt & GME_VF_UV)      s += 8u;
    if (fmt & GME_VF_TANGENT) s += 16u;
    if (fmt & GME_VF_COLOR)   s += 4u;
    return s;
}

int GME_LODBegin(int mesh, int lod, uint32_t fmt,
                 uint32_t maxVerts, uint32_t maxIndices) {
    if (gme_builder_busy()) { gme_set_error("builder ya abierto"); return GME_ERR_LOCKED; }
    if (!gme_mesh_ok(mesh) || !gme_lod_ok(lod)) {
        gme_set_error("id/lod malo"); return GME_ERR_ARG;
    }
    GMELODState* L = &g_meshes[mesh].lods[lod];
    uint32_t stride = GME_Stride(fmt);
    if (stride == 0) { gme_set_error("fmt invalido"); return GME_ERR_FMT; }
    if (maxVerts == 0u || maxVerts > GME_MAX_VERTICES ||
        maxIndices == 0u || maxIndices > GME_MAX_INDICES) {
        gme_set_error("techo invalido"); return GME_ERR_ARG;
    }
    if (L->state != 0) { gme_set_error("lod ocupado o sellado"); return GME_ERR_LOCKED; }
    gme_material_state_free(mesh, lod);
    if ((uint64_t)g_vpoolVerts + maxVerts > GME_MAX_VERTICES ||
        (uint64_t)g_vpoolBytes + (uint64_t)maxVerts * stride > GME_VPOOL_BYTES ||
        (uint64_t)g_ipoolUsed + maxIndices > GME_MAX_INDICES) {
        gme_set_error("pool agotado"); return GME_ERR_FULL;
    }
    L->fmt        = fmt;
    L->vertFirst  = g_vpoolBytes;
    L->vertCount  = 0;
    L->indexFirst = g_ipoolUsed;
    L->indexCount = 0;
    L->stride     = stride;
    L->maxVerts   = maxVerts;
    L->maxIndices = maxIndices;
    L->errPx      = 0.0f;
    L->sealed     = 0;
    L->state      = 1;
    g_openMesh    = mesh;
    g_openLod     = lod;
    gme_set_error("ok");
    return GME_OK;
}

static GMELODState* gme_open_lod(int mesh, int lod) {
    if (!gme_mesh_ok(mesh) || !gme_lod_ok(lod)) return 0;
    GMELODState* L = &g_meshes[mesh].lods[lod];
    if (L->state != 1 || g_openMesh != mesh || g_openLod != lod) return 0;
    return L;
}

/* aborta el builder en curso y RECLAMA el pool (carga GLB atómica) */
static void gme_builder_abort(void) {
    if (!gme_builder_busy()) return;
    GMELODState* L = &g_meshes[g_openMesh].lods[g_openLod];
    g_vpoolVerts -= L->vertCount;
    g_vpoolBytes  = L->vertFirst;
    g_ipoolUsed   = L->indexFirst;
    memset(L, 0, sizeof(GMELODState));
    g_openMesh = -1;
    g_openLod  = -1;
}

int GME_Vertex(int mesh, int lod, const GME_VertexData* v) {
    GMELODState* L = gme_open_lod(mesh, lod);
    if (!L) { gme_set_error("lod no abierto"); return GME_ERR_LOCKED; }
    if (!v) { gme_set_error("vertice NULL"); return GME_ERR_ARG; }
    if (L->vertCount >= L->maxVerts) { gme_set_error("maxVerts"); return GME_ERR_FULL; }
    uint32_t stride = L->stride;
    uint8_t* p = g_vpool + L->vertFirst + (uint64_t)L->vertCount * stride;
    uint32_t off = 0;
    memcpy(p + off, v->pos, 12); off += 12;
    if (L->fmt & GME_VF_NORMAL)  { memcpy(p + off, v->nrm, 12); off += 12; }
    if (L->fmt & GME_VF_UV)      { memcpy(p + off, v->uv, 8);  off += 8; }
    if (L->fmt & GME_VF_TANGENT) { memcpy(p + off, v->tan, 16); off += 16; }
    if (L->fmt & GME_VF_COLOR)   { memcpy(p + off, v->color, 4); off += 4; }
    L->vertCount++;
    g_vpoolVerts++;
    g_vpoolBytes = L->vertFirst + (uint64_t)L->vertCount * stride;
    g_stats.vertsServed++;
    return GME_OK;
}

int GME_Index(int mesh, int lod, uint16_t i) {
    GMELODState* L = gme_open_lod(mesh, lod);
    if (!L) { gme_set_error("lod no abierto"); return GME_ERR_LOCKED; }
    if (L->indexCount >= L->maxIndices) { gme_set_error("maxIndices"); return GME_ERR_FULL; }
    if ((uint32_t)i >= L->vertCount) {
        gme_set_error("indice fuera de rango"); return GME_ERR_RANGE;
    }
    g_ipool[L->indexFirst + L->indexCount] = i;
    L->indexCount++;
    g_ipoolUsed = L->indexFirst + L->indexCount;
    g_stats.indicesServed++;
    return GME_OK;
}

int GME_Tri(int mesh, int lod, uint16_t a, uint16_t b, uint16_t c) {
    int r = GME_Index(mesh, lod, a);
    if (r != GME_OK) return r;
    r = GME_Index(mesh, lod, b);
    if (r != GME_OK) return r;
    return GME_Index(mesh, lod, c);
}

int GME_LODEnd(int mesh, int lod, float errPx) {
    GMELODState* L = gme_open_lod(mesh, lod);
    if (!L) { gme_set_error("lod no abierto"); return GME_ERR_LOCKED; }
    if (L->vertCount < 1u || L->indexCount < 3u || (L->indexCount % 3u) != 0u) {
        gme_set_error("LOD incompleto (verts>=1, indices>=3 y %3==0)");
        return GME_ERR_FMT;
    }
    g_vpoolBytes = L->vertFirst + (uint64_t)L->vertCount * L->stride;
    g_ipoolUsed  = L->indexFirst + L->indexCount;
    L->errPx   = errPx;
    L->sealed  = 1;
    L->state   = 2;
    g_openMesh = -1;
    g_openLod  = -1;
    gme_set_error("ok");
    return GME_OK;
}

/* ------------------------------------------------------------ consulta */

const GMELodInfo* GME_GetLODInfo(int mesh, int lod) {
    if (!gme_mesh_ok(mesh) || !gme_lod_ok(lod)) return 0;
    GMELODState* L = &g_meshes[mesh].lods[lod];
    if (L->state == 0) return 0;
    return (const GMELodInfo*)L;
}

const void* GME_VertexPtr(int mesh, int lod) {
    const GMELodInfo* I = GME_GetLODInfo(mesh, lod);
    if (!I) return 0;
    return g_vpool + I->vertFirst;
}

const uint16_t* GME_IndexPtr(int mesh, int lod) {
    const GMELodInfo* I = GME_GetLODInfo(mesh, lod);
    if (!I) return 0;
    return g_ipool + I->indexFirst;
}

static const GMEMaterialState* gme_material_state_get(int mesh, int lod)
{
    const GMELodInfo* info = GME_GetLODInfo(mesh, lod);
    if (!info || !info->sealed) return 0;
    return &g_materials[mesh][lod];
}

int GME_GetMaterialRangeCount(int mesh, int lod)
{
    const GMEMaterialState* state = gme_material_state_get(mesh, lod);
    return state ? (int)state->range_count : 0;
}

const GME_MaterialRange* GME_GetMaterialRanges(int mesh, int lod)
{
    const GMEMaterialState* state = gme_material_state_get(mesh, lod);
    return state && state->range_count ? state->ranges : 0;
}

int GME_GetMaterialCount(int mesh, int lod)
{
    const GMEMaterialState* state = gme_material_state_get(mesh, lod);
    return state ? (int)state->material_count : 0;
}

int GME_GetMaterialTexture(int mesh, int lod, int material_id)
{
    const GMEMaterialState* state = gme_material_state_get(mesh, lod);
    if (!state || material_id < 0 || (uint32_t)material_id >= state->material_count)
        return -1;
    return state->materials[material_id].texture_id;
}

int GME_GetTextureCount(int mesh, int lod)
{
    const GMEMaterialState* state = gme_material_state_get(mesh, lod);
    return state ? (int)state->texture_count : 0;
}

const GME_Texture* GME_GetTexture(int mesh, int lod, int idx)
{
    const GMEMaterialState* state = gme_material_state_get(mesh, lod);
    if (!state || idx < 0 || (uint32_t)idx >= state->texture_count) return 0;
    return &state->textures[idx].texture;
}

int GME_SelectLOD(int mesh, float screenErrorPx) {
    if (!gme_mesh_ok(mesh)) { gme_set_error("id malo"); return -1; }
    int last = -1;
    for (int l = 0; l < GME_MAX_LODS; l++) {
        GMELODState* L = &g_meshes[mesh].lods[l];
        if (L->state != 2) continue;
        if (L->errPx >= screenErrorPx) {
            g_stats.lodSelectsTotal++;
            gme_set_error("ok");
            return l;   /* el más detallado cuyo umbral aún alcanza */
        }
        last = l;
    }
    if (last == -1) { gme_set_error("sin LODs sellados"); return -1; }
    g_stats.lodSelectsTotal++;
    gme_set_error("ok");
    return last;        /* ninguno alcanza: el más burdo */
}

/* --------------------------------------------------------- JSON mínimo */

typedef struct JVal { const char* s; const char* e; } JVal;

static const char* js_ws(const char* p) {
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

static const char* js_skip(const char* p) {
    p = js_ws(p);
    if (*p == '"') {
        p++;
        while (*p && *p != '"') { if (*p == '\\' && p[1]) p++; p++; }
        return *p ? p + 1 : p;
    }
    if (*p == '{' || *p == '[') {
        char open = *p, close = (open == '{') ? '}' : ']';
        int depth = 0;
        while (*p) {
            if (*p == '"') {
                p++;
                while (*p && *p != '"') { if (*p == '\\' && p[1]) p++; p++; }
                if (!*p) return p;
            } else if (*p == open) {
                depth++;
            } else if (*p == close) {
                depth--;
                if (depth == 0) return p + 1;
            }
            p++;
        }
        return p;
    }
    while (*p && *p != ',' && *p != '}' && *p != ']') p++;
    return p;
}

static int js_member(const char* os, const char* oe, const char* key, JVal* out) {
    const char* p = js_ws(os);
    if (p >= oe || *p != '{') return 0;
    p++;
    for (;;) {
        p = js_ws(p);
        if (p >= oe || *p == '}') return 0;
        if (*p != '"') return 0;
        const char* ks = p + 1;
        p++;
        while (*p && *p != '"') { if (*p == '\\' && p[1]) p++; p++; }
        if (!*p) return 0;
        uint32_t klen = (uint32_t)(p - ks);
        p++;
        p = js_ws(p);
        if (*p != ':') return 0;
        p++;
        const char* vs = js_ws(p);
        const char* ve = js_skip(vs);
        uint32_t i = 0;
        while (i < klen && key[i] && ks[i] == key[i]) i++;
        if (i == klen && !key[i]) { out->s = vs; out->e = ve; return 1; }
        p = ve;
        p = js_ws(p);
        if (*p == ',') { p++; continue; }
        return 0;
    }
}

static int js_int(const JVal* v, long long* out) {
    const char* p = js_ws(v->s);
    int neg = 0;
    if (*p == '-') { neg = 1; p++; }
    if (*p < '0' || *p > '9') return 0;
    long long n = 0;
    while (*p >= '0' && *p <= '9') { n = n * 10 + (*p - '0'); p++; }
    *out = neg ? -n : n;
    return 1;
}

static int js_str(const JVal* v, char* out, uint32_t cap) {
    const char* p = js_ws(v->s);
    if (*p != '"') return 0;
    p++;
    uint32_t i = 0;
    while (*p && *p != '"' && i + 1 < cap) out[i++] = *p++;
    out[i] = 0;
    return *p == '"';
}

static int js_elem(const JVal* arr, long idx, JVal* out) {
    const char* p = js_ws(arr->s);
    if (*p != '[') return 0;
    p++;
    long i = 0;
    for (;;) {
        p = js_ws(p);
        if (*p == ']') return 0;
        const char* vs = p;
        const char* ve = js_skip(vs);
        if (i == idx) { out->s = vs; out->e = ve; return 1; }
        i++;
        p = js_ws(ve);
        if (*p == ',') { p++; continue; }
        return 0;
    }
}

/* ------------------------------------------------------------ GLB load */

static uint32_t rd_u32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

typedef struct AccSpec {
    uint32_t view;
    uint32_t offset;
    uint32_t compType;
    uint32_t count;
    uint32_t elems;
} AccSpec;

typedef struct ViewSpec {
    uint32_t offset;
    uint32_t length;
    uint32_t stride;
} ViewSpec;

static int gme_parse_acc(JVal acc, AccSpec* out) {
    JVal v;
    long long n;
    if (!js_member(acc.s, acc.e, "bufferView", &v)) return 0;
    if (!js_int(&v, &n) || n < 0) return 0;
    out->view = (uint32_t)n;
    out->offset = 0;
    if (js_member(acc.s, acc.e, "byteOffset", &v)) {
        if (!js_int(&v, &n) || n < 0) return 0;
        out->offset = (uint32_t)n;
    }
    if (!js_member(acc.s, acc.e, "componentType", &v)) return 0;
    if (!js_int(&v, &n) || n < 0) return 0;
    out->compType = (uint32_t)n;
    if (!js_member(acc.s, acc.e, "count", &v)) return 0;
    if (!js_int(&v, &n) || n < 0) return 0;
    out->count = (uint32_t)n;
    out->elems = 1;
    if (js_member(acc.s, acc.e, "type", &v)) {
        char t[8];
        if (!js_str(&v, t, sizeof(t))) return 0;
        if      (!strcmp(t, "SCALAR")) out->elems = 1;
        else if (!strcmp(t, "VEC2"))   out->elems = 2;
        else if (!strcmp(t, "VEC3"))   out->elems = 3;
        else if (!strcmp(t, "VEC4"))   out->elems = 4;
        else return 0;
    }
    return 1;
}

static int gme_parse_view(JVal view, ViewSpec* out) {
    JVal v;
    long long n;
    out->offset = 0;
    out->stride = 0;
    if (js_member(view.s, view.e, "byteOffset", &v)) {
        if (!js_int(&v, &n) || n < 0) return 0;
        out->offset = (uint32_t)n;
    }
    if (!js_member(view.s, view.e, "byteLength", &v)) return 0;
    if (!js_int(&v, &n) || n < 0) return 0;
    out->length = (uint32_t)n;
    if (js_member(view.s, view.e, "byteStride", &v)) {
        if (!js_int(&v, &n) || n < 0) return 0;
        out->stride = (uint32_t)n;
    }
    if (js_member(view.s, view.e, "buffer", &v)) {
        if (!js_int(&v, &n) || n != 0) return 0;
    }
    return 1;
}

static uint32_t gme_comp_size(uint32_t ct) {
    switch (ct) {
        case 5120: case 5121: return 1u;
        case 5122: case 5123: return 2u;
        default:              return 4u;
    }
}

static int gme_read_f32(const uint8_t* base, const AccSpec* a,
                        const ViewSpec* vw, uint32_t idx,
                        uint32_t comp, float* out) {
    if (a->compType != 5126 || comp >= a->elems) return 0;
    uint32_t esz = gme_comp_size(a->compType) * a->elems;
    uint32_t st  = vw->stride ? vw->stride : esz;
    uint64_t off = (uint64_t)vw->offset + a->offset + (uint64_t)idx * st +
                   (uint64_t)comp * 4u;
    if (off + 4u > (uint64_t)vw->offset + vw->length) return 0;
    uint32_t bits = rd_u32(base + off);
    memcpy(out, &bits, 4);
    return 1;
}

static int gme_read_idx(const uint8_t* base, const AccSpec* a,
                        const ViewSpec* vw, uint32_t idx, uint32_t* out) {
    if (a->elems != 1) return 0;
    uint32_t cs = gme_comp_size(a->compType);
    uint32_t st = vw->stride ? vw->stride : cs;
    uint64_t off = (uint64_t)vw->offset + a->offset + (uint64_t)idx * st;
    if (off + cs > (uint64_t)vw->offset + vw->length) return 0;
    const uint8_t* p = base + off;
    if (a->compType == 5121)      *out = p[0];
    else if (a->compType == 5123) *out = (uint32_t)p[0] | ((uint32_t)p[1] << 8);
    else if (a->compType == 5125) *out = rd_u32(p);
    else return 0;
    return 1;
}

static int gme_grow_array(void** data, size_t* cap, size_t needed, size_t item_size)
{
    if (needed < *cap) return 1;
    size_t new_cap = *cap ? *cap : 8;
    while (new_cap <= needed) {
        if (new_cap > ((size_t)-1) / 2) return 0;
        new_cap *= 2;
    }
    if (new_cap > ((size_t)-1) / item_size) return 0;
    void* p = realloc(*data, new_cap * item_size);
    if (!p) return 0;
    *data = p;
    *cap = new_cap;
    return 1;
}

static int gme_material_add_range(GMEMaterialState* state, uint32_t start,
                                  uint32_t count, int material_id)
{
    if (!count) return 1;
    if ((uint64_t)start + count > (uint64_t)INT_MAX) return 0;
    if (!gme_grow_array((void**)&state->ranges, &state->range_cap,
                        state->range_count, sizeof(*state->ranges))) return 0;
    GME_MaterialRange* range = &state->ranges[state->range_count++];
    range->index_start = (int)start;
    range->index_count = (int)count;
    range->material_id = material_id;
    return 1;
}

static int gme_find_material(const GMEMaterialState* state, int source)
{
    for (uint32_t i = 0; i < state->material_count; i++) {
        if (state->materials[i].source_material == source) return (int)i;
    }
    return -1;
}

static int gme_find_texture(const GMEMaterialState* state, int source)
{
    for (uint32_t i = 0; i < state->texture_count; i++) {
        if (state->textures[i].source_image == source) return (int)i;
    }
    return -1;
}

static int gme_material_add(GMEMaterialState* state, int source, int texture_id)
{
    if (!gme_grow_array((void**)&state->materials, &state->material_cap,
                        state->material_count, sizeof(*state->materials))) return 0;
    GME_MaterialBuild* material = &state->materials[state->material_count++];
    material->source_material = source;
    material->texture_id = texture_id;
    return 1;
}

static int gme_texture_add(GMEMaterialState* state, int source,
                           stbi_uc* pixels, int width, int height)
{
    if (!gme_grow_array((void**)&state->textures, &state->texture_cap,
                        state->texture_count, sizeof(*state->textures))) {
        stbi_image_free(pixels);
        return 0;
    }
    GME_TextureBuild* texture = &state->textures[state->texture_count++];
    texture->source_image = source;
    texture->texture.rgba8 = pixels;
    texture->texture.width = width;
    texture->texture.height = height;
    return 1;
}

static int gme_load_texture(GMEMaterialState* state, JVal* images, JVal* views,
                            const uint8_t* bin, uint32_t bin_len,
                            int image_index, int* texture_id)
{
    *texture_id = -1;
    int existing = gme_find_texture(state, image_index);
    if (existing >= 0) {
        *texture_id = existing;
        return 1;
    }
    if (image_index < 0) return 1;

    JVal image, view_value;
    long long view_index;
    if (!js_elem(images, image_index, &image) ||
        !js_member(image.s, image.e, "bufferView", &view_value) ||
        !js_int(&view_value, &view_index) || view_index < 0 ||
        view_index > INT_MAX || !js_elem(views, view_index, &view_value)) return 1;

    ViewSpec view;
    if (!gme_parse_view(view_value, &view) || !bin ||
        view.offset > bin_len || view.length > bin_len - view.offset ||
        view.length == 0 || view.length > (uint32_t)INT_MAX) return 1;

    int width = 0, height = 0, channels = 0;
    stbi_uc* pixels = stbi_load_from_memory(bin + view.offset, (int)view.length,
                                             &width, &height, &channels, 4);
    if (!pixels) return 1;
    if (width <= 0 || height <= 0) {
        stbi_image_free(pixels);
        return 1;
    }
    if (!gme_texture_add(state, image_index, pixels, width, height)) return 0;
    *texture_id = (int)state->texture_count - 1;
    return 1;
}

static int gme_material_for_primitive(GMEMaterialState* state,
                                      JVal* materials, JVal* textures, JVal* images,
                                      JVal* views, const uint8_t* bin, uint32_t bin_len,
                                      JVal primitive, int* material_id)
{
    *material_id = -1;
    JVal material_ref;
    long long source;
    if (!js_member(primitive.s, primitive.e, "material", &material_ref) ||
        !js_int(&material_ref, &source) || source < 0 || source > INT_MAX) return 1;

    int existing = gme_find_material(state, (int)source);
    if (existing >= 0) {
        *material_id = existing;
        return 1;
    }

    JVal material;
    if (!js_elem(materials, source, &material)) return 1;
    int texture_id = -1;
    JVal pbr, base_color, texture_ref;
    if (js_member(material.s, material.e, "pbrMetallicRoughness", &pbr) &&
        js_member(pbr.s, pbr.e, "baseColorTexture", &base_color) &&
        js_member(base_color.s, base_color.e, "index", &texture_ref)) {
        long long texture_index;
        if (js_int(&texture_ref, &texture_index) && texture_index >= 0 &&
            texture_index <= INT_MAX) {
            JVal texture, image_ref;
            long long image_index;
            if (js_elem(textures, texture_index, &texture) &&
                js_member(texture.s, texture.e, "source", &image_ref) &&
                js_int(&image_ref, &image_index) && image_index >= 0 &&
                image_index <= INT_MAX) {
                if (!gme_load_texture(state, images, views, bin, bin_len,
                                      (int)image_index, &texture_id)) return 0;
            }
        }
    }
    if (!gme_material_add(state, (int)source, texture_id)) return 0;
    *material_id = (int)state->material_count - 1;
    return 1;
}

int GME_LoadGLB(int mesh, int lod, const void* data, size_t n) {
    if (!gme_mesh_ok(mesh) || !gme_lod_ok(lod)) {
        gme_set_error("id/lod malo"); return GME_ERR_ARG;
    }
    if (gme_builder_busy()) { gme_set_error("builder ya abierto"); return GME_ERR_LOCKED; }
    if (g_meshes[mesh].lods[lod].state != 0) {
        gme_set_error("lod ocupado"); return GME_ERR_LOCKED;
    }
    if (!data || n < 20) { gme_set_error("GLB vacio"); return GME_ERR_FMT; }
    const uint8_t* b = (const uint8_t*)data;
    if (rd_u32(b) != 0x46546C67u) { gme_set_error("magic GLB"); return GME_ERR_FMT; }
    if (rd_u32(b + 4) != 2u) { gme_set_error("version GLB != 2"); return GME_ERR_FMT; }
    uint32_t total = rd_u32(b + 8);
    if ((uint64_t)total > n) { gme_set_error("longitud GLB"); return GME_ERR_FMT; }
    uint32_t off = 12u;
    const uint8_t* json = 0;
    uint32_t jsonLen = 0;
    const uint8_t* bin = 0;
    uint32_t binLen = 0;
    while (off + 8u <= total) {
        uint32_t clen  = rd_u32(b + off);
        uint32_t ctype = rd_u32(b + off + 4);
        if ((uint64_t)off + 8u + clen > total) {
            gme_set_error("chunk GLB truncado"); return GME_ERR_FMT;
        }
        if (ctype == 0x4E4F534Au) { json = b + off + 8; jsonLen = clen; }
        else if (ctype == 0x004E4942u) { bin = b + off + 8; binLen = clen; }
        off += 8u + clen;
    }
    if (!json || !jsonLen) { gme_set_error("JSON chunk ausente"); return GME_ERR_FMT; }
    const char* js = (const char*)json;
    const char* je = js + jsonLen;

    JVal meshes, accessors, views;
    JVal materials = { js, js }, textures = { js, js }, images = { js, js };
    if (!js_member(js, je, "meshes", &meshes)) { gme_set_error("sin meshes"); return GME_ERR_FMT; }
    if (!js_member(js, je, "accessors", &accessors)) { gme_set_error("sin accessors"); return GME_ERR_FMT; }
    if (!js_member(js, je, "bufferViews", &views)) { gme_set_error("sin bufferViews"); return GME_ERR_FMT; }
    js_member(js, je, "materials", &materials);
    js_member(js, je, "textures", &textures);
    js_member(js, je, "images", &images);
    if (!bin) { gme_set_error("BIN chunk ausente"); return GME_ERR_FMT; }

    /* pasada 1: validar TODO antes de escribir (Godot G2) */
    uint32_t totVerts = 0, totIdx = 0;
    uint32_t fmt = GME_VF_POS;
    int meshCount = 0;
    for (long mi = 0;; mi++) {
        JVal meshObj, prims;
        if (!js_elem(&meshes, mi, &meshObj)) break;
        meshCount++;
        if (!js_member(meshObj.s, meshObj.e, "primitives", &prims)) {
            gme_set_error("sin primitives"); return GME_ERR_FMT;
        }
        for (long pi = 0;; pi++) {
            JVal prim, attrs, aPos, acc;
            if (!js_elem(&prims, pi, &prim)) break;
            if (!js_member(prim.s, prim.e, "attributes", &attrs)) {
                gme_set_error("primitive sin attributes"); return GME_ERR_FMT;
            }
            if (!js_member(attrs.s, attrs.e, "POSITION", &aPos)) {
                gme_set_error("POSITION requerido"); return GME_ERR_FMT;
            }
            if (js_member(attrs.s, attrs.e, "NORMAL", &acc)) fmt |= GME_VF_NORMAL;
            if (js_member(attrs.s, attrs.e, "TEXCOORD_0", &acc)) fmt |= GME_VF_UV;
            if (js_member(attrs.s, attrs.e, "TANGENT", &acc)) fmt |= GME_VF_TANGENT;
            if (js_member(attrs.s, attrs.e, "COLOR_0", &acc)) fmt |= GME_VF_COLOR;
            AccSpec spec;
            long long ai;
            if (!js_int(&aPos, &ai)) { gme_set_error("POSITION malo"); return GME_ERR_FMT; }
            if (!js_elem(&accessors, ai, &acc)) { gme_set_error("accessor POSITION"); return GME_ERR_FMT; }
            if (!gme_parse_acc(acc, &spec)) { gme_set_error("accessor POSITION malo"); return GME_ERR_FMT; }
            if (spec.elems != 3 || spec.compType != 5126u) {
                gme_set_error("POSITION no VEC3 f32"); return GME_ERR_FMT;
            }
            if (spec.count > GME_MAX_VERTICES - totVerts) {
                gme_set_error("verts GLB fuera de rango"); return GME_ERR_SIZE;
            }
            totVerts += spec.count;
            JVal aIdx;
            if (js_member(prim.s, prim.e, "indices", &aIdx)) {
                if (!js_int(&aIdx, &ai)) { gme_set_error("indices malo"); return GME_ERR_FMT; }
                if (!js_elem(&accessors, ai, &acc)) { gme_set_error("accessor indices"); return GME_ERR_FMT; }
                if (!gme_parse_acc(acc, &spec)) { gme_set_error("accessor indices malo"); return GME_ERR_FMT; }
                if (spec.elems != 1) { gme_set_error("indices no SCALAR"); return GME_ERR_FMT; }
                if (spec.compType != 5121u && spec.compType != 5123u && spec.compType != 5125u) {
                    gme_set_error("componentType de indices"); return GME_ERR_FMT;
                }
                if (spec.count > GME_MAX_INDICES - totIdx) {
                    gme_set_error("indices GLB fuera de rango"); return GME_ERR_SIZE;
                }
                totIdx += spec.count;
            }
        }
    }
    if (meshCount == 0) { gme_set_error("sin meshes"); return GME_ERR_FMT; }
    if (totVerts == 0u || totVerts > GME_MAX_VERTICES) {
        gme_set_error("verts GLB fuera de rango"); return GME_ERR_SIZE;
    }
    if (totIdx == 0u || totIdx > GME_MAX_INDICES || (totIdx % 3u) != 0u) {
        gme_set_error("indices GLB fuera de rango"); return GME_ERR_SIZE;
    }

    GMEMaterialState material_state;
    memset(&material_state, 0, sizeof(material_state));
    int rc = GME_LODBegin(mesh, lod, fmt, totVerts, totIdx);
    if (rc != GME_OK) {
        gme_material_state_clear(&material_state);
        return rc;
    }

    /* pasada 2: materializar con re-basado por primitive (lección OMEGA) */
    uint32_t vbase = 0;
    for (long mi = 0;; mi++) {
        JVal meshObj, prims;
        if (!js_elem(&meshes, mi, &meshObj)) break;
        if (!js_member(meshObj.s, meshObj.e, "primitives", &prims)) {
            rc = GME_ERR_FMT; goto fail;
        }
        for (long pi = 0;; pi++) {
            JVal prim, attrs, aTmp, acc, vwv;
            if (!js_elem(&prims, pi, &prim)) break;
            if (!js_member(prim.s, prim.e, "attributes", &attrs)) { rc = GME_ERR_FMT; goto fail; }
            if (!js_member(attrs.s, attrs.e, "POSITION", &aTmp)) { rc = GME_ERR_FMT; goto fail; }
            long long ai;
            if (!js_int(&aTmp, &ai)) { rc = GME_ERR_FMT; goto fail; }
            if (!js_elem(&accessors, ai, &acc)) { rc = GME_ERR_FMT; goto fail; }
            AccSpec sPos;
            if (!gme_parse_acc(acc, &sPos)) { rc = GME_ERR_FMT; goto fail; }
            if (!js_elem(&views, sPos.view, &vwv)) { rc = GME_ERR_FMT; goto fail; }
            ViewSpec vPos;
            if (!gme_parse_view(vwv, &vPos)) { rc = GME_ERR_FMT; goto fail; }
            uint32_t pv = sPos.count;
            int material_id = -1;
            if (!gme_material_for_primitive(&material_state, &materials, &textures,
                                            &images, &views, bin, binLen,
                                            prim, &material_id)) {
                rc = GME_ERR_FULL;
                goto fail;
            }

            AccSpec sNrm, sUv, sTan, sCol;
            ViewSpec vNrm, vUv, vTan, vCol;
            int hasNrm = 0, hasUv = 0, hasTan = 0, hasCol = 0;
            JVal aA;
            hasNrm = js_member(attrs.s, attrs.e, "NORMAL", &aA) &&
                     js_int(&aA, &ai) && js_elem(&accessors, ai, &acc) &&
                     gme_parse_acc(acc, &sNrm) && js_elem(&views, sNrm.view, &vwv) &&
                     gme_parse_view(vwv, &vNrm);
            if (js_member(attrs.s, attrs.e, "NORMAL", &aA) && !hasNrm) {
                rc = GME_ERR_FMT; goto fail;
            }
            hasUv = js_member(attrs.s, attrs.e, "TEXCOORD_0", &aA) &&
                    js_int(&aA, &ai) && js_elem(&accessors, ai, &acc) &&
                    gme_parse_acc(acc, &sUv) && js_elem(&views, sUv.view, &vwv) &&
                    gme_parse_view(vwv, &vUv);
            if (js_member(attrs.s, attrs.e, "TEXCOORD_0", &aA) && !hasUv) {
                rc = GME_ERR_FMT; goto fail;
            }
            hasTan = js_member(attrs.s, attrs.e, "TANGENT", &aA) &&
                     js_int(&aA, &ai) && js_elem(&accessors, ai, &acc) &&
                     gme_parse_acc(acc, &sTan) && js_elem(&views, sTan.view, &vwv) &&
                     gme_parse_view(vwv, &vTan);
            if (js_member(attrs.s, attrs.e, "TANGENT", &aA) && !hasTan) {
                rc = GME_ERR_FMT; goto fail;
            }
            hasCol = js_member(attrs.s, attrs.e, "COLOR_0", &aA) &&
                     js_int(&aA, &ai) && js_elem(&accessors, ai, &acc) &&
                     gme_parse_acc(acc, &sCol) && js_elem(&views, sCol.view, &vwv) &&
                     gme_parse_view(vwv, &vCol);
            if (js_member(attrs.s, attrs.e, "COLOR_0", &aA)) {
                if (!hasCol || (sCol.compType != 5121u && sCol.compType != 5126u)) {
                    gme_set_error("COLOR componentType"); rc = GME_ERR_FMT; goto fail;
                }
            }

            GME_VertexData vd;
            memset(&vd, 0, sizeof(vd));
            for (uint32_t i = 0; i < pv; i++) {
                if (!gme_read_f32(bin, &sPos, &vPos, i, 0, &vd.pos[0]) ||
                    !gme_read_f32(bin, &sPos, &vPos, i, 1, &vd.pos[1]) ||
                    !gme_read_f32(bin, &sPos, &vPos, i, 2, &vd.pos[2])) {
                    gme_set_error("POSITION fuera del buffer"); rc = GME_ERR_FMT; goto fail;
                }
                if (hasNrm &&
                    (!gme_read_f32(bin, &sNrm, &vNrm, i, 0, &vd.nrm[0]) ||
                     !gme_read_f32(bin, &sNrm, &vNrm, i, 1, &vd.nrm[1]) ||
                     !gme_read_f32(bin, &sNrm, &vNrm, i, 2, &vd.nrm[2]))) {
                    gme_set_error("NORMAL fuera del buffer"); rc = GME_ERR_FMT; goto fail;
                }
                if (hasUv &&
                    (!gme_read_f32(bin, &sUv, &vUv, i, 0, &vd.uv[0]) ||
                     !gme_read_f32(bin, &sUv, &vUv, i, 1, &vd.uv[1]))) {
                    gme_set_error("UV fuera del buffer"); rc = GME_ERR_FMT; goto fail;
                }
                if (hasTan &&
                    (!gme_read_f32(bin, &sTan, &vTan, i, 0, &vd.tan[0]) ||
                     !gme_read_f32(bin, &sTan, &vTan, i, 1, &vd.tan[1]) ||
                     !gme_read_f32(bin, &sTan, &vTan, i, 2, &vd.tan[2]) ||
                     !gme_read_f32(bin, &sTan, &vTan, i, 3, &vd.tan[3]))) {
                    gme_set_error("TANGENT fuera del buffer"); rc = GME_ERR_FMT; goto fail;
                }
                if (hasCol) {
                    uint32_t esz = gme_comp_size(sCol.compType) * sCol.elems;
                    for (int k = 0; k < 4; k++) {
                        if (sCol.compType == 5121u) {
                            uint32_t st = vCol.stride ? vCol.stride : esz;
                            uint64_t o = (uint64_t)vCol.offset + sCol.offset +
                                         (uint64_t)i * st + (uint32_t)k;
                            if (o + 1u > (uint64_t)vCol.offset + vCol.length) {
                                gme_set_error("COLOR fuera del buffer"); rc = GME_ERR_FMT; goto fail;
                            }
                            vd.color[k] = bin[o];
                        } else {
                            float f;
                            if (!gme_read_f32(bin, &sCol, &vCol, i, (uint32_t)k, &f)) {
                                gme_set_error("COLOR fuera del buffer"); rc = GME_ERR_FMT; goto fail;
                            }
                            long c = (long)(f * 255.0f + 0.5f);
                            if (c < 0) c = 0;
                            if (c > 255) c = 255;
                            vd.color[k] = (uint8_t)c;
                        }
                    }
                }
                if (GME_Vertex(mesh, lod, &vd) != GME_OK) { rc = GME_ERR_FMT; goto fail; }
            }

            if (js_member(prim.s, prim.e, "indices", &aTmp)) {
                long long ii;
                if (!js_int(&aTmp, &ii) || !js_elem(&accessors, ii, &acc)) { rc = GME_ERR_FMT; goto fail; }
                AccSpec sI;
                if (!gme_parse_acc(acc, &sI)) { rc = GME_ERR_FMT; goto fail; }
                JVal vIv;
                if (!js_elem(&views, sI.view, &vIv)) { rc = GME_ERR_FMT; goto fail; }
                ViewSpec vI;
                if (!gme_parse_view(vIv, &vI)) { rc = GME_ERR_FMT; goto fail; }
                if (!gme_material_add_range(&material_state,
                        g_meshes[mesh].lods[lod].indexCount, sI.count, material_id)) {
                    rc = GME_ERR_FULL;
                    goto fail;
                }
                for (uint32_t i = 0; i < sI.count; i++) {
                    uint32_t raw;
                    if (!gme_read_idx(bin, &sI, &vI, i, &raw)) {
                        gme_set_error("indices fuera del buffer"); rc = GME_ERR_FMT; goto fail;
                    }
                    if (raw > 65535u) { gme_set_error("indice u16 overflow"); rc = GME_ERR_RANGE; goto fail; }
                    uint32_t reb = raw + vbase;
                    if (reb > 65535u) { gme_set_error("indice u16 overflow"); rc = GME_ERR_RANGE; goto fail; }
                    if (reb >= vbase + pv) { gme_set_error("indice fuera del primitive"); rc = GME_ERR_RANGE; goto fail; }
                    if (GME_Index(mesh, lod, (uint16_t)reb) != GME_OK) { rc = GME_ERR_FMT; goto fail; }
                }
            }
            vbase += pv;
        }
    }
    if (vbase != totVerts) { gme_set_error("verts GLB inconsistentes"); rc = GME_ERR_FMT; goto fail; }

    rc = GME_LODEnd(mesh, lod, 0.0f);
    if (rc != GME_OK) goto fail;
    gme_material_state_free(mesh, lod);
    g_materials[mesh][lod] = material_state;
    memset(&material_state, 0, sizeof(material_state));
    g_stats.glbLoadsTotal++;
    gme_set_error("ok");
    return GME_OK;

fail:
    gme_builder_abort();
    gme_material_state_clear(&material_state);
    return rc;
}

/* ------------------------------------------------------ kit procedural */

static uint32_t gme_kit_hash(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

static void gme_kit_color(const uint8_t base[4], float jitter,
                          uint32_t seed, uint32_t face, uint8_t out[4]) {
    uint32_t h = gme_kit_hash(seed ^ (face * 0x9e3779b9u));
    int k = (int)(h % 2001u) - 1000;
    float f = 1.0f + ((float)k / 1000.0f) * jitter;
    for (int c = 0; c < 3; c++) {
        int v = (int)((float)base[c] * f + 0.5f);
        if (v < 0) v = 0;
        if (v > 255) v = 255;
        out[c] = (uint8_t)v;
    }
    out[3] = base[3];
}

static void gme_kit_normalize(float n[3]) {
    float len = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if (len > 1e-12f) {
        n[0] /= len; n[1] /= len; n[2] /= len;
    } else {
        n[0] = 0.0f; n[1] = 1.0f; n[2] = 0.0f;
    }
}

static float gme_kit_dot(const float a[3], const float b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static int gme_kit_vertices(int mesh, int lod, const float pts[][3], int n,
                            const float normal[3], const uint8_t color[4],
                            uint32_t *base) {
    const GMELodInfo *info = GME_GetLODInfo(mesh, lod);
    if (!info) return GME_ERR_ARG;
    *base = info->vertCount;
    if (*base + (uint32_t)n > GME_MAX_VERTICES) return GME_ERR_FULL;
    for (int i = 0; i < n; i++) {
        GME_VertexData v;
        memset(&v, 0, sizeof v);
        memcpy(v.pos, pts[i], sizeof v.pos);
        memcpy(v.nrm, normal, sizeof v.nrm);
        memcpy(v.color, color, sizeof v.color);
        int r = GME_Vertex(mesh, lod, &v);
        if (r != GME_OK) return r;
    }
    return GME_OK;
}

static int gme_kit_tri(int mesh, int lod, const float p[3][3],
                       const float normal[3], const uint8_t color[4]) {
    uint32_t base;
    int r = gme_kit_vertices(mesh, lod, p, 3, normal, color, &base);
    if (r != GME_OK) return r;
    float e1[3] = { p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2] };
    float e2[3] = { p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2] };
    float cross[3] = {
        e1[1] * e2[2] - e1[2] * e2[1],
        e1[2] * e2[0] - e1[0] * e2[2],
        e1[0] * e2[1] - e1[1] * e2[0]
    };
    if (gme_kit_dot(cross, normal) < 0.0f)
        return GME_Tri(mesh, lod, (uint16_t)base, (uint16_t)(base + 2),
                       (uint16_t)(base + 1));
    return GME_Tri(mesh, lod, (uint16_t)base, (uint16_t)(base + 1),
                   (uint16_t)(base + 2));
}

static int gme_kit_quad(int mesh, int lod, const float p[4][3],
                        const float normal[3], const uint8_t color[4]) {
    uint32_t base;
    int r = gme_kit_vertices(mesh, lod, p, 4, normal, color, &base);
    if (r != GME_OK) return r;
    float e1[3] = { p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2] };
    float e2[3] = { p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2] };
    float cross[3] = {
        e1[1] * e2[2] - e1[2] * e2[1],
        e1[2] * e2[0] - e1[0] * e2[2],
        e1[0] * e2[1] - e1[1] * e2[0]
    };
    if (gme_kit_dot(cross, normal) < 0.0f) {
        r = GME_Tri(mesh, lod, (uint16_t)base, (uint16_t)(base + 2),
                    (uint16_t)(base + 1));
        if (r != GME_OK) return r;
        return GME_Tri(mesh, lod, (uint16_t)base, (uint16_t)(base + 3),
                       (uint16_t)(base + 2));
    }
    r = GME_Tri(mesh, lod, (uint16_t)base, (uint16_t)(base + 1),
                (uint16_t)(base + 2));
    if (r != GME_OK) return r;
    return GME_Tri(mesh, lod, (uint16_t)base, (uint16_t)(base + 2),
                   (uint16_t)(base + 3));
}

static int gme_kit_face_color(const uint8_t color[4], float jitter,
                              uint32_t seed, uint32_t face, uint8_t out[4]) {
    gme_kit_color(color, jitter, seed, face, out);
    return GME_OK;
}

int GME_KitBox(const char *name, const float center[3],
               const float half[3], float bevel, float jitter,
               const uint8_t color[4], uint32_t seed) {
    if (!name || !center || !half || !color || !isfinite(bevel) ||
        !isfinite(jitter) || bevel < 0.0f || jitter < 0.0f ||
        half[0] <= 0.0f || half[1] <= 0.0f || half[2] <= 0.0f)
        return GME_ERR_ARG;
    float minH = half[0];
    if (half[1] < minH) minH = half[1];
    if (half[2] < minH) minH = half[2];
    if (bevel > 0.45f * minH) bevel = 0.45f * minH;
    if (jitter > 0.5f) jitter = 0.5f;

    int mesh = GME_MeshCreate(name);
    if (mesh < 0)
        return GME_MeshCount() >= GME_MAX_MESHES ? GME_ERR_FULL : GME_ERR_ARG;
    uint32_t fmt = GME_VF_POS | GME_VF_NORMAL | GME_VF_COLOR;
    int beveled = bevel > 0.0f;
    int r = GME_LODBegin(mesh, 0, fmt, beveled ? 96u : 24u,
                         beveled ? 132u : 36u);
    if (r != GME_OK) {
        GME_MeshDestroy(mesh);
        return r;
    }

    float h[3] = { half[0], half[1], half[2] };
    float hi[3] = { h[0] - bevel, h[1] - bevel, h[2] - bevel };
    static const int cornerSign[4][2] = {
        { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 }
    };
    uint32_t face = 0;

    for (int axis = 0; axis < 3; axis++) {
        for (int si = 0; si < 2; si++) {
            int sign = si ? 1 : -1;
            int b = (axis + 1) % 3, c = (axis + 2) % 3;
            float p[4][3] = {{0}};
            float n[3] = {0};
            n[axis] = (float)sign;
            for (int k = 0; k < 4; k++) {
                p[k][axis] = (float)sign * h[axis];
                p[k][b] = (float)cornerSign[k][0] * (beveled ? hi[b] : h[b]);
                p[k][c] = (float)cornerSign[k][1] * (beveled ? hi[c] : h[c]);
                for (int a = 0; a < 3; a++) p[k][a] += center[a];
            }
            uint8_t fc[4];
            gme_kit_face_color(color, jitter, seed, face++, fc);
            r = gme_kit_quad(mesh, 0, p, n, fc);
            if (r != GME_OK) goto fail;
        }
    }

    if (beveled) {
        for (int a = 0; a < 3; a++) {
            for (int b = a + 1; b < 3; b++) {
                int c = 3 - a - b;
                for (int sai = 0; sai < 2; sai++) {
                    for (int sbi = 0; sbi < 2; sbi++) {
                        int sa = sai ? 1 : -1, sb = sbi ? 1 : -1;
                        float p[4][3] = {{0}};
                        float n[3] = {0};
                        n[a] = (float)sa; n[b] = (float)sb;
                        gme_kit_normalize(n);
                        p[0][a] = (float)sa * h[a]; p[0][b] = (float)sb * hi[b]; p[0][c] = -hi[c];
                        p[1][a] = (float)sa * h[a]; p[1][b] = (float)sb * hi[b]; p[1][c] =  hi[c];
                        p[2][a] = (float)sa * hi[a]; p[2][b] = (float)sb * h[b]; p[2][c] =  hi[c];
                        p[3][a] = (float)sa * hi[a]; p[3][b] = (float)sb * h[b]; p[3][c] = -hi[c];
                        for (int k = 0; k < 4; k++)
                            for (int q = 0; q < 3; q++) p[k][q] += center[q];
                        uint8_t fc[4];
                        gme_kit_face_color(color, jitter, seed, face++, fc);
                        r = gme_kit_quad(mesh, 0, p, n, fc);
                        if (r != GME_OK) goto fail;
                    }
                }
            }
        }
        for (int sxi = 0; sxi < 2; sxi++) {
            for (int syi = 0; syi < 2; syi++) {
                for (int szi = 0; szi < 2; szi++) {
                    int sx = sxi ? 1 : -1, sy = syi ? 1 : -1, sz = szi ? 1 : -1;
                    float p[3][3] = {{0}};
                    float n[3] = { (float)sx, (float)sy, (float)sz };
                    gme_kit_normalize(n);
                    p[0][0] = (float)sx * h[0]; p[0][1] = (float)sy * hi[1]; p[0][2] = (float)sz * hi[2];
                    p[1][0] = (float)sx * hi[0]; p[1][1] = (float)sy * h[1]; p[1][2] = (float)sz * hi[2];
                    p[2][0] = (float)sx * hi[0]; p[2][1] = (float)sy * hi[1]; p[2][2] = (float)sz * h[2];
                    for (int k = 0; k < 3; k++)
                        for (int q = 0; q < 3; q++) p[k][q] += center[q];
                    uint8_t fc[4];
                    gme_kit_face_color(color, jitter, seed, face++, fc);
                    r = gme_kit_tri(mesh, 0, p, n, fc);
                    if (r != GME_OK) goto fail;
                }
            }
        }
    }

    r = GME_LODEnd(mesh, 0, 0.0f);
    if (r != GME_OK) goto fail;
    return mesh;

fail:
    gme_builder_abort();
    GME_MeshDestroy(mesh);
    return r;
}

int GME_KitOcta(const char *name, const float center[3], float radius,
                float jitter, const uint8_t color[4], uint32_t seed) {
    if (!name || !center || !color || !isfinite(radius) || radius <= 0.0f ||
        !isfinite(jitter) || jitter < 0.0f)
        return GME_ERR_ARG;
    if (jitter > 0.5f) jitter = 0.5f;
    int mesh = GME_MeshCreate(name);
    if (mesh < 0)
        return GME_MeshCount() >= GME_MAX_MESHES ? GME_ERR_FULL : GME_ERR_ARG;
    int r = GME_LODBegin(mesh, 0, GME_VF_POS | GME_VF_NORMAL | GME_VF_COLOR,
                         24u, 24u);
    if (r != GME_OK) {
        GME_MeshDestroy(mesh);
        return r;
    }
    uint32_t face = 0;
    for (int sxi = 0; sxi < 2; sxi++) {
        for (int syi = 0; syi < 2; syi++) {
            for (int szi = 0; szi < 2; szi++) {
                int sx = sxi ? 1 : -1, sy = syi ? 1 : -1, sz = szi ? 1 : -1;
                float p[3][3] = {{0}};
                float n[3] = { (float)sx, (float)sy, (float)sz };
                gme_kit_normalize(n);
                p[0][0] = (float)sx * radius; p[0][1] = center[1]; p[0][2] = center[2];
                p[1][0] = center[0]; p[1][1] = (float)sy * radius; p[1][2] = center[2];
                p[2][0] = center[0]; p[2][1] = center[1]; p[2][2] = (float)sz * radius;
                p[0][0] += center[0]; p[1][1] += center[1]; p[2][2] += center[2];
                uint8_t fc[4];
                gme_kit_face_color(color, jitter, seed, face++, fc);
                r = gme_kit_tri(mesh, 0, p, n, fc);
                if (r != GME_OK) goto fail;
            }
        }
    }
    r = GME_LODEnd(mesh, 0, 0.0f);
    if (r != GME_OK) goto fail;
    return mesh;

fail:
    gme_builder_abort();
    GME_MeshDestroy(mesh);
    return r;
}

int GME_KitMerge(const char *name, const int *meshes, int n, float errPx) {
    if (!name || !meshes || n <= 0) return GME_ERR_ARG;
    uint32_t fmt = 0;
    uint64_t totalVerts = 0, totalIndices = 0;
    for (int i = 0; i < n; i++) {
        if (!gme_mesh_ok(meshes[i])) return GME_ERR_ARG;
        GMELODState *S = &g_meshes[meshes[i]].lods[0];
        if (S->state != 2) return GME_ERR_FMT;
        if (i == 0) fmt = S->fmt;
        else if (S->fmt != fmt) return GME_ERR_FMT;
        totalVerts += S->vertCount;
        totalIndices += S->indexCount;
    }
    if (totalVerts > GME_MAX_VERTICES || totalIndices > GME_MAX_INDICES)
        return GME_ERR_FULL;

    int dst = GME_MeshCreate(name);
    if (dst < 0)
        return GME_MeshCount() >= GME_MAX_MESHES ? GME_ERR_FULL : GME_ERR_ARG;
    int r = GME_LODBegin(dst, 0, fmt, (uint32_t)totalVerts,
                         (uint32_t)totalIndices);
    if (r != GME_OK) {
        GME_MeshDestroy(dst);
        return r;
    }

    for (int i = 0; i < n; i++) {
        GMELODState *S = &g_meshes[meshes[i]].lods[0];
        GMELODState *D = &g_meshes[dst].lods[0];
        uint32_t base = D->vertCount;
        memcpy(g_vpool + D->vertFirst + (uint64_t)base * D->stride,
               g_vpool + S->vertFirst, (uint64_t)S->vertCount * S->stride);
        for (uint32_t k = 0; k < S->indexCount; k++) {
            uint32_t idx = (uint32_t)g_ipool[S->indexFirst + k] + base;
            if (idx > 65535u) {
                r = GME_ERR_RANGE;
                goto fail;
            }
            g_ipool[D->indexFirst + D->indexCount + k] = (uint16_t)idx;
        }
        D->vertCount += S->vertCount;
        D->indexCount += S->indexCount;
        g_vpoolVerts += S->vertCount;
        g_vpoolBytes = D->vertFirst + (uint64_t)D->vertCount * D->stride;
        g_ipoolUsed = D->indexFirst + D->indexCount;
        g_stats.vertsServed += S->vertCount;
        g_stats.indicesServed += S->indexCount;
    }
    r = GME_LODEnd(dst, 0, errPx);
    if (r != GME_OK) goto fail;
    return dst;

fail:
    gme_builder_abort();
    GME_MeshDestroy(dst);
    return r;
}

/* --------------------------------------------------------------- stats */

const GMEStats* GME_GetStats(void) { return &g_stats; }

const char* GME_GetError(void) { return g_error; }
