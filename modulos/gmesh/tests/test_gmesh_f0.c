/* test_gmesh_f0.c — oráculo F1 #4 de gmesh: formatos declarativos (I1),
 * handles con generación (I2), techos/índices (I3), pools fijos (I4),
 * LODs (I5), bounds (I6), carga glb (I7), determinismo (I8).
 * Golden de traza SIN timings + FNV; presupuestos GT_Budget con holgura
 * ASan x10; fuzz GT_Fuzz 20k con modelo espejo. Determinista, headless,
 * sin raylib.
 */
#include "../src/gmesh.h"
#include "../../gtest/src/gtest.h"

#include <stdio.h>
#include <string.h>

#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 10
#define ASAN_X_B 0  /* Bounds: bajo sanitizadores SOLO reporte (precedente gsprite) */
#else
#define ASAN_X 1
#define ASAN_X_B 1
#endif

/* ---------------- helper: GLB fixture en memoria ---------------- */

static uint8_t fxbin[8192];
static size_t n_fxbin;
static char fxjson[4096];
static uint8_t fxglb[16384];
static size_t n_glb_fix;

static size_t fx_bin_add(const void* d, size_t n)   /* mantiene 4-align */
{
    while (n_fxbin % 4u) fxbin[n_fxbin++] = 0;
    memcpy(fxbin + n_fxbin, d, n);
    size_t off = n_fxbin;
    n_fxbin += n;
    while (n_fxbin % 4u) fxbin[n_fxbin++] = 0;
    return off;
}

static void fx_build(void)
{
    size_t jLen = strlen(fxjson);
    while (jLen % 4u) fxjson[jLen++] = ' ';
    uint8_t* p = fxglb;
    uint32_t magic = 0x46546C67u, version = 2;
    memcpy(p, &magic, 4); memcpy(p + 4, &version, 4);
    uint32_t t32 = (uint32_t)(20 + jLen + 8 + n_fxbin);
    memcpy(p + 8, &t32, 4);
    t32 = (uint32_t)jLen;
    memcpy(p + 12, &t32, 4);
    t32 = 0x4E4F534Au;
    memcpy(p + 16, &t32, 4);
    memcpy(p + 20, fxjson, jLen);
    p = fxglb + 20 + jLen;
    t32 = (uint32_t)n_fxbin;
    memcpy(p, &t32, 4);
    t32 = 0x004E4942u;
    memcpy(p + 4, &t32, 4);
    memcpy(p + 8, fxbin, n_fxbin);
    n_glb_fix = 20 + jLen + 8 + n_fxbin;
}

/* fixture estándar: mesh0 = P3+UV2 idx16 (6 verts, 2 triángulos);
 * mesh1 = P3+N3+C4 idx32 (4 verts, 2 triángulos) */
static void fixture_std(void)
{
    static const float pos0[6][3] = {
        {0,0,0},{1,0,0},{0,1,0},{0,0,1},{1,0,1},{0,1,1}};
    static const float uv0[6][2] = {{0,0},{1,0},{0,1},{0,0},{1,0},{0,1}};
    static const uint16_t ix0[6] = {0,1,2,3,4,5};
    static const float pos1[4][3] = {{2,2,2},{3,2,2},{2,3,2},{2,2,3}};
    static const float nrm1[4][3] = {{0,0,1},{0,0,1},{0,0,1},{0,0,1}};
    static const float col1[4][4] = {{1,0,0,1},{0,1,0,1},{0,0,1,1},{1,1,0,1}};
    static const uint32_t ix1[6] = {0,1,2,0,2,3};

    n_fxbin = 0;
    size_t oPos0 = fx_bin_add(pos0, sizeof pos0);
    size_t oUv0  = fx_bin_add(uv0, sizeof uv0);
    size_t oIx0  = fx_bin_add(ix0, sizeof ix0);
    size_t oPos1 = fx_bin_add(pos1, sizeof pos1);
    size_t oNrm1 = fx_bin_add(nrm1, sizeof nrm1);
    size_t oCol1 = fx_bin_add(col1, sizeof col1);
    size_t oIx1  = fx_bin_add(ix1, sizeof ix1);

    snprintf(fxjson, sizeof fxjson,
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"buffers\":[{\"byteLength\":%u}],"
        "\"bufferViews\":["
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":72},"
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":48},"
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":12},"
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":48},"
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":48},"
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":64},"
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":24}],"
        "\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":6,\"type\":\"VEC3\"},"
        "{\"bufferView\":1,\"componentType\":5126,\"count\":6,\"type\":\"VEC2\"},"
        "{\"bufferView\":2,\"componentType\":5123,\"count\":6,\"type\":\"SCALAR\"},"
        "{\"bufferView\":3,\"componentType\":5126,\"count\":4,\"type\":\"VEC3\"},"
        "{\"bufferView\":4,\"componentType\":5126,\"count\":4,\"type\":\"VEC3\"},"
        "{\"bufferView\":5,\"componentType\":5126,\"count\":4,\"type\":\"VEC4\"},"
        "{\"bufferView\":6,\"componentType\":5125,\"count\":6,\"type\":\"SCALAR\"}],"
        "\"meshes\":["
        "{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"TEXCOORD_0\":1},"
        "\"indices\":2}]},"
        "{\"primitives\":[{\"attributes\":{\"POSITION\":3,\"NORMAL\":4,"
        "\"COLOR_0\":5},\"indices\":6}]}]}",
        (unsigned)n_fxbin,
        (unsigned)oPos0, (unsigned)oUv0, (unsigned)oIx0,
        (unsigned)oPos1, (unsigned)oNrm1, (unsigned)oCol1, (unsigned)oIx1);
    fx_build();
}

/* fixture con UN solo mesh y atributos/acc per-llamada (para errores) */
static void fixture_min(const char* attrsJson, const char* meshJsonExtra)
{
    static const float pos[3][3] = {{0,0,0},{1,0,0},{0,1,0}};
    static const uint16_t ix[3] = {0,1,2};
    n_fxbin = 0;
    size_t oPos = fx_bin_add(pos, sizeof pos);
    size_t oIx  = fx_bin_add(ix, sizeof ix);
    snprintf(fxjson, sizeof fxjson,
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"buffers\":[{\"byteLength\":%u}],"
        "\"bufferViews\":["
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":36},"
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":6}],"
        "\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":1,\"componentType\":5123,\"count\":3,\"type\":\"SCALAR\"}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{%s},"
        "\"indices\":1%s}]}]}",
        (unsigned)n_fxbin, (unsigned)oPos, (unsigned)oIx,
        attrsJson, meshJsonExtra ? meshJsonExtra : "");
    fx_build();
}

/* ---------------- 1. formato (I1) ----------------------------------- */

static void sección_formato(GTTester* t)
{
    uint32_t off[5];
    GT_CheckEqI64(t, GMESH_Stride(GMESH_P3), 12, "stride P3");
    GT_CheckEqI64(t, GMESH_Stride(GMESH_P3 | GMESH_N3), 24, "stride P3+N3");
    GT_CheckEqI64(t, GMESH_Stride(GMESH_P3 | GMESH_N3 | GMESH_UV2), 32, "stride +UV2");
    GT_CheckEqI64(t, GMESH_Stride(GMESH_P3 | GMESH_N3 | GMESH_UV2 | GMESH_T4 | GMESH_C4),
                  64, "stride completo");
    GT_CheckEqI64(t, GMESH_Stride(0), 0, "stride vacio");
    GMESH_Offsets(GMESH_P3 | GMESH_UV2 | GMESH_C4, off);
    GT_CheckEqU64(t, off[0], 0, "offset P");
    GT_CheckEqU64(t, off[1], 0, "offset N ausente = 0");
    GT_CheckEqU64(t, off[2], 12, "offset UV tras P");
    GT_CheckEqU64(t, off[3], 0, "offset T ausente");
    GT_CheckEqU64(t, off[4], 20, "offset C tras P+UV");
    uint32_t offF[5];
    GMESH_Offsets(GMESH_P3 | GMESH_N3 | GMESH_UV2 | GMESH_T4 | GMESH_C4, offF);
    GT_CheckEqU64(t, offF[1], 12, "offset N");
    GT_CheckEqU64(t, offF[2], 24, "offset UV");
    GT_CheckEqU64(t, offF[3], 32, "offset T");
    GT_CheckEqU64(t, offF[4], 48, "offset C");
    /* I1: dos llamadas idénticas -> layout idéntico */
    uint32_t o2[5];
    GMESH_Offsets(GMESH_P3 | GMESH_UV2 | GMESH_C4, o2);
    GT_CheckBytes(t, o2, off, sizeof o2, "I1: layout puro reproducido");
}

/* ---------------- 2. create + consultas ------------------------------ */

static float g_verts_buf[64 * 16];
static uint16_t g_idx_buf[192];
static uint32_t g_idx32_buf[192];

static void llena_verts_en(void* dst, uint32_t attrs, uint32_t n, uint32_t semilla)
{
    uint32_t off[5];
    GMESH_Offsets(attrs, off);
    uint32_t stride = (uint32_t)GMESH_Stride(attrs);
    for (uint32_t i = 0; i < n; ++i) {
        uint8_t* v = (uint8_t*)dst + (size_t)i * stride;
        float* p = (float*)(v + off[0]);
        for (int c = 0; c < 3; ++c)
            p[c] = ((float)((semilla + i * 7u + (uint32_t)c * 3u) % 11u)) * 0.5f - 2.5f;
        if (attrs & GMESH_N3) {
            float* q = (float*)(v + off[1]);
            q[0] = 0; q[1] = 1; q[2] = 0;
        }
        if (attrs & GMESH_UV2) {
            float* q = (float*)(v + off[2]);
            q[0] = (float)(i % 4u) * 0.25f; q[1] = (float)(i % 2u) * 0.5f;
        }
        if (attrs & GMESH_T4) {
            float* q = (float*)(v + off[3]);
            q[0] = 1; q[1] = 0; q[2] = 0; q[3] = 0;
        }
        if (attrs & GMESH_C4) {
            float* q = (float*)(v + off[4]);
            for (int c = 0; c < 4; ++c) q[c] = (float)(c + 1) / 4.0f;
        }
    }
}

static void llena_verts(uint32_t attrs, uint32_t n, uint32_t semilla)
{
    llena_verts_en(g_verts_buf, attrs, n, semilla);
}

static void sección_create(GTTester* t)
{
    GMESH_Init();
    GMESH_Desc d;
    memset(&d, 0, sizeof d);
    d.attrs = GMESH_P3 | GMESH_N3 | GMESH_UV2;
    d.vertexCount = 6;
    llena_verts(d.attrs, 6, 0);
    d.vertices = g_verts_buf;
    d.indexType = GMESH_IDX16;
    d.indexCount = 6;
    for (int i = 0; i < 6; ++i) g_idx_buf[i] = (uint16_t)(5 - i);
    d.indices = g_idx_buf;

    GMESH_MeshId id;
    GT_CheckEqI64(t, GMESH_Create(&d, &id), GMESH_OK, "create OK");
    GT_Check(t, id.idx >= 1 && id.idx <= GMESH_MAX_MESHES, "handle en rango %u",
             (unsigned)id.idx);
    GT_Check(t, id.gen != 0, "generacion no cero");

    uint32_t n = 0;
    GT_CheckEqI64(t, GMESH_VertexCount(id, &n), GMESH_OK, "VertexCount OK");
    GT_CheckEqU64(t, n, 6, "VertexCount = 6");
    GT_CheckEqI64(t, GMESH_IndexCount(id, &n), GMESH_OK, "IndexCount OK");
    GT_CheckEqU64(t, n, 6, "IndexCount = 6");

    uint32_t attrs = 0;
    GMESH_IndexType it = GMESH_IDX32;
    GT_CheckEqI64(t, GMESH_Format(id, &attrs, &it), GMESH_OK, "Format OK");
    GT_CheckEqU64(t, attrs, GMESH_P3 | GMESH_N3 | GMESH_UV2, "attrs redondos");
    GT_CheckEqI64(t, it, GMESH_IDX16, "indexType redondo");

    const void* vp = 0;
    uint32_t stride = 0;
    GT_CheckEqI64(t, GMESH_Vertices(id, &vp, &stride), GMESH_OK, "Vertices OK");
    GT_CheckEqU64(t, stride, 32, "stride de mesh");
    GT_CheckBytes(t, vp, g_verts_buf, 6 * 32, "vertices copiados bit a bit");
    const void* ip = 0;
    GT_CheckEqI64(t, GMESH_Indices(id, &ip), GMESH_OK, "Indices OK");
    GT_CheckBytes(t, ip, g_idx_buf, 12, "indices copiados bit a bit");

    /* IDX32 con indices uint32 */
    d.indexType = GMESH_IDX32;
    d.indexCount = 6;
    for (int i = 0; i < 6; ++i) g_idx32_buf[i] = (uint32_t)i;
    d.indices = g_idx32_buf;
    GMESH_MeshId id32;
    GT_CheckEqI64(t, GMESH_Create(&d, &id32), GMESH_OK, "create IDX32 OK");
    GT_Check(t, id32.idx != id.idx, "slots distintos");
    GT_CheckEqI64(t, GMESH_Destroy(id32), GMESH_OK, "destroy id32");
}

/* ---------------- 3. techos e índices (I3) --------------------------- */

static void sección_techos(GTTester* t)
{
    GMESH_Init();
    GMESH_Desc d;
    memset(&d, 0, sizeof d);
    d.attrs = GMESH_P3;
    d.vertexCount = 3;
    llena_verts(d.attrs, 3, 0);
    d.vertices = g_verts_buf;
    d.indexType = GMESH_IDX16;
    d.indexCount = 3;
    g_idx_buf[0] = 0; g_idx_buf[1] = 1; g_idx_buf[2] = 2;
    d.indices = g_idx_buf;

    GMESH_MeshId id;
    GT_CheckEqI64(t, GMESH_Create(0, &id), GMESH_ERR_ARGS, "desc NULL = ARGS");
    GT_CheckEqI64(t, GMESH_Create(&d, 0), GMESH_ERR_ARGS, "out NULL = ARGS");
    d.attrs = 0;
    GT_CheckEqI64(t, GMESH_Create(&d, &id), GMESH_ERR_FORMATO, "attrs 0 = FORMATO");
    d.attrs = GMESH_P3 | (1u << 9);
    GT_CheckEqI64(t, GMESH_Create(&d, &id), GMESH_ERR_FORMATO, "attrs raros = FORMATO");
    d.attrs = GMESH_P3;
    d.vertexCount = 0;
    GT_CheckEqI64(t, GMESH_Create(&d, &id), GMESH_ERR_TECHO, "0 verts = TECHO");
    d.vertexCount = GMESH_MAX_VERTS + 1;
    GT_CheckEqI64(t, GMESH_Create(&d, &id), GMESH_ERR_TECHO, ">MAX_VERTS = TECHO");
    d.vertexCount = 3;
    d.indexCount = 4;
    GT_CheckEqI64(t, GMESH_Create(&d, &id), GMESH_ERR_TECHO, "indexCount%3 = TECHO");
    d.indexCount = GMESH_MAX_IDX + 3;
    GT_CheckEqI64(t, GMESH_Create(&d, &id), GMESH_ERR_TECHO, ">MAX_IDX = TECHO");
    d.indexCount = 3;
    g_idx_buf[2] = 3;
    GT_CheckEqI64(t, GMESH_Create(&d, &id), GMESH_ERR_INDICES,
                  "indice fuera de rango = INDICES");
    g_idx_buf[2] = 2;
    d.indexType = GMESH_IDX16;
    d.vertexCount = 65537; /* excede 16 bits */
    GT_CheckEqI64(t, GMESH_Create(&d, &id), GMESH_ERR_TECHO,
                  "IDX16 con 65537 verts = TECHO");

    /* I3: el rechazo NO deja estado a medias — pool sigue utilizable */
    d.vertexCount = 3;
    GT_CheckEqI64(t, GMESH_Create(&d, &id), GMESH_OK, "tras rechazos, create OK");
    GT_CheckEqI64(t, GMESH_Destroy(id), GMESH_OK, "limpieza");
}

/* ---------------- 4. generación (I2) --------------------------------- */

static GMESH_MeshId mk_tri(uint32_t semilla)
{
    GMESH_Desc d;
    memset(&d, 0, sizeof d);
    d.attrs = GMESH_P3;
    d.vertexCount = 3;
    llena_verts(d.attrs, 3, semilla);
    d.vertices = g_verts_buf;
    d.indexType = GMESH_IDX16;
    d.indexCount = 3;
    g_idx_buf[0] = 0; g_idx_buf[1] = 1; g_idx_buf[2] = 2;
    d.indices = g_idx_buf;
    GMESH_MeshId id = GMESH_ID_NULO;
    if (GMESH_Create(&d, &id) != GMESH_OK) id.idx = 0;
    return id;
}

static void sección_generacion(GTTester* t)
{
    GMESH_Init();
    GMESH_MeshId a = mk_tri(1);
    GT_Check(t, a.idx != 0, "triangulo A creado");
    GT_CheckEqI64(t, GMESH_Alive(a), GMESH_OK, "A vivo");
    GT_CheckEqI64(t, GMESH_Destroy(a), GMESH_OK, "destroy A");
    GT_CheckEqI64(t, GMESH_Destroy(a), GMESH_ERR_GENERACION,
                  "doble destroy = GENERACION");
    GT_CheckEqI64(t, GMESH_Alive(a), GMESH_ERR_GENERACION, "A muerto");
    uint32_t n;
    GT_CheckEqI64(t, GMESH_VertexCount(a, &n), GMESH_ERR_GENERACION,
                  "consulta muerto = GENERACION");
    GMESH_MeshId b = mk_tri(2);
    GT_Check(t, b.idx == a.idx, "slot reusado");
    GT_Check(t, b.gen != a.gen, "I2: generacion distinta al reusar");
    GT_CheckEqI64(t, GMESH_Alive(b), GMESH_OK, "B vivo en slot reusado");
    GMESH_MeshId fantasma = { b.idx, a.gen };
    GT_CheckEqI64(t, GMESH_Alive(fantasma), GMESH_ERR_GENERACION,
                  "handle viejo del slot = GENERACION (sin aliasing)");
    GMESH_MeshId nulo = GMESH_ID_NULO;
    GT_CheckEqI64(t, GMESH_Alive(nulo), GMESH_ERR_GENERACION, "id nulo muerto");
    GT_CheckEqI64(t, GMESH_Destroy(nulo), GMESH_ERR_GENERACION,
                  "destroy nulo = GENERACION");
}

/* ---------------- 5. LODs (I5) --------------------------------------- */

static void sección_lods(GTTester* t)
{
    GMESH_Init();
    GMESH_MeshId a = mk_tri(1), b = mk_tri(2), c = mk_tri(3), e = mk_tri(4);
    GT_Check(t, a.idx && b.idx && c.idx && e.idx, "cuatro meshes");
    GT_CheckEqI64(t, GMESH_SetLOD(a, 3, b), GMESH_ERR_ARGS, "nivel 3 = ARGS");
    GT_CheckEqI64(t, GMESH_SetLOD(a, 1, b), GMESH_ERR_ARGS,
                  "nivel 1 sin nivel 0 = ARGS (contiguos)");
    GT_CheckEqI64(t, GMESH_SetLOD(a, 0, a), GMESH_ERR_ARGS, "auto-LOD = ARGS");
    GT_CheckEqI64(t, GMESH_SetLOD(a, 0, b), GMESH_OK, "a.lod0 = b");
    GT_CheckEqI64(t, GMESH_SetLOD(a, 1, c), GMESH_OK, "a.lod1 = c");
    GT_CheckEqI64(t, GMESH_SetLOD(b, 0, a), GMESH_ERR_ARGS,
                  "ciclo b->a con a->b = ARGS");
    GT_CheckEqI64(t, GMESH_SetLOD(c, 0, b), GMESH_OK, "c.lod0 = b");
    GT_CheckEqI64(t, GMESH_SetLOD(b, 0, c), GMESH_ERR_ARGS,
                  "ciclo largo b->c->b = ARGS");
    GMESH_MeshId l = GMESH_ID_NULO;
    GT_CheckEqI64(t, GMESH_LODOf(a, 0, &l), GMESH_OK, "LODOf 0");
    GT_CheckEqU64(t, l.idx, b.idx, "a.lod0 = b (leido)");
    GT_CheckEqI64(t, GMESH_SetLOD(a, 2, e), GMESH_OK, "a.lod2 = e");
    GT_CheckEqI64(t, GMESH_LODOf(a, 2, &l), GMESH_OK, "LODOf 2");
    GT_CheckEqU64(t, l.idx, e.idx, "a.lod2 = e (leido)");

    float dists[2] = { 10.0f, 20.0f };
    GT_CheckEqI64(t, GMESH_SetLODDists(a, dists), GMESH_OK, "dists 10/20");
    GT_CheckEqI64(t, GMESH_SelectLOD(a, 5.0f), 0, "5 -> lod0");
    GT_CheckEqI64(t, GMESH_SelectLOD(a, 9.999f), 0, "9.999 -> lod0");
    GT_CheckEqI64(t, GMESH_SelectLOD(a, 10.0f), 1, "empate 10 sube a lod1");
    GT_CheckEqI64(t, GMESH_SelectLOD(a, 15.0f), 1, "15 -> lod1");
    GT_CheckEqI64(t, GMESH_SelectLOD(a, 20.0f), 2, "empate 20 sube a lod2");
    GT_CheckEqI64(t, GMESH_SelectLOD(a, 100.0f), 2, "100 -> lod2");
    GT_CheckEqI64(t, GMESH_SelectLOD(b, 100.0f), 0, "sin dists = lod0");
    GMESH_MeshId muerto = { a.idx, 999 };
    GT_CheckEqI64(t, GMESH_SelectLOD(muerto, 1.0f), -1, "muerto = -1");

    float malas[2] = { 20.0f, 10.0f };
    GT_CheckEqI64(t, GMESH_SetLODDists(b, malas), GMESH_ERR_ARGS, "dists decrecientes");
    float neg[2] = { -1.0f, 5.0f };
    GT_CheckEqI64(t, GMESH_SetLODDists(b, neg), GMESH_ERR_ARGS, "dists negativas");

    /* enlace vacio en nivel elegido: baja determinista */
    GT_CheckEqI64(t, GMESH_SetLODDists(c, dists), GMESH_OK, "dists en c");
    GT_CheckEqI64(t, GMESH_SetLOD(c, 0, b), GMESH_OK, "c.lod0 = b (re-set)");
    GT_CheckEqI64(t, GMESH_SelectLOD(c, 100.0f), 0,
                  "c sin lod1/lod2: 100 baja a lod0");
}

/* ---------------- 6. bounds (I6) ------------------------------------- */

static void sección_bounds(GTTester* t)
{
    GMESH_Init();
    GMESH_Desc d;
    memset(&d, 0, sizeof d);
    d.attrs = GMESH_P3;
    d.vertexCount = 6;
    llena_verts(d.attrs, 6, 3);
    d.vertices = g_verts_buf;
    d.indexType = GMESH_IDX16;
    d.indexCount = 6;
    for (int i = 0; i < 6; ++i) g_idx_buf[i] = (uint16_t)i;
    d.indices = g_idx_buf;
    GMESH_MeshId id;
    GT_CheckEqI64(t, GMESH_Create(&d, &id), GMESH_OK, "create para bounds");

    /* esperado por la construccion: valores = (semilla+i*7+c*3)%11*0.5-2.5 */
    float mn[3], mx[3];
    GT_CheckEqI64(t, GMESH_Bounds(id, mn, mx), GMESH_OK, "Bounds OK");
    for (int c = 0; c < 3; ++c) {
        float emn = 9.0f, emx = -9.0f;
        for (uint32_t i = 0; i < 6; ++i) {
            float v = ((float)((3u + i * 7u + (uint32_t)c * 3u) % 11u)) * 0.5f - 2.5f;
            if (v < emn) emn = v;
            if (v > emx) emx = v;
        }
        GT_CheckEqF64(t, mn[c], emn, 1e-6, "bounds min exacto");
        GT_CheckEqF64(t, mx[c], emx, 1e-6, "bounds max exacto");
    }
    GT_Check(t, mn[0] <= mx[0] && mn[1] <= mx[1] && mn[2] <= mx[2],
             "min <= max por eje");
}

/* ---------------- 7. glb (I7) + determinismo (I8) -------------------- */

static void sección_glb(GTTester* t)
{
    GMESH_Init();
    fixture_std();
    GMESH_MeshId ids[GMESH_GLB_MAX];
    int nc = 0;
    GMESH_Result r = GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc);
    GT_CheckEqI64(t, r, GMESH_OK, "glb estandar carga");
    GT_CheckEqI64(t, nc, 2, "2 meshes del fixture");

    uint32_t n = 0, attrs = 0;
    GMESH_IndexType it = GMESH_IDX32;
    GT_CheckEqI64(t, GMESH_VertexCount(ids[0], &n), GMESH_OK, "mesh0 vivo");
    GT_CheckEqU64(t, n, 6, "mesh0: 6 verts");
    GT_CheckEqI64(t, GMESH_Format(ids[0], &attrs, &it), GMESH_OK, "mesh0 format");
    GT_CheckEqU64(t, attrs, GMESH_P3 | GMESH_UV2, "mesh0: P3+UV2");
    GT_CheckEqI64(t, it, GMESH_IDX16, "mesh0: idx16");
    const void* vp = 0;
    uint32_t stride = 0;
    GT_CheckEqI64(t, GMESH_Vertices(ids[0], &vp, &stride), GMESH_OK, "mesh0 verts");
    static const float esp0[6][5] = {
        {0,0,0,0,0},{1,0,0,1,0},{0,1,0,0,1},{0,0,1,0,0},{1,0,1,1,0},{0,1,1,0,1}};
    GT_Check(t, stride == 20, "mesh0 stride 20");
    int ok0 = 1;
    for (int i = 0; i < 6 && ok0; ++i) {
        const float* v = (const float*)((const uint8_t*)vp + (size_t)i * stride);
        if (memcmp(v, esp0[i], 12) != 0) ok0 = 0;
        if (memcmp(v + 3, esp0[i] + 3, 8) != 0) ok0 = 0;
    }
    GT_Check(t, ok0, "mesh0: P y UV interleave exactos");

    GT_CheckEqI64(t, GMESH_Format(ids[1], &attrs, &it), GMESH_OK, "mesh1 format");
    GT_CheckEqU64(t, attrs, GMESH_P3 | GMESH_N3 | GMESH_C4, "mesh1: P3+N3+C4");
    GT_CheckEqI64(t, it, GMESH_IDX32, "mesh1: idx32");
    GT_CheckEqI64(t, GMESH_IndexCount(ids[1], &n), GMESH_OK, "mesh1 icount");
    GT_CheckEqU64(t, n, 6, "mesh1: 6 indices");
    const void* ip = 0;
    GT_CheckEqI64(t, GMESH_Indices(ids[1], &ip), GMESH_OK, "mesh1 indices");
    static const uint32_t esp1[6] = {0,1,2,0,2,3};
    GT_CheckBytes(t, ip, esp1, sizeof esp1, "mesh1: idx32 exactos");

    /* I8: segunda carga identica byte a byte */
    GMESH_MeshId ids2[GMESH_GLB_MAX];
    int nc2 = 0;
    GT_CheckEqI64(t, GMESH_LoadGLBMem(fxglb, n_glb_fix, ids2, &nc2), GMESH_OK,
                  "segunda carga OK");
    GT_CheckEqI64(t, nc2, 2, "segunda carga: 2");
    for (int i = 0; i < 2; ++i) {
        const void *va = 0, *vb = 0;
        uint32_t sa = 0, sb = 0, na = 0, ni = 0;
        GMESH_VertexCount(ids[i], &na);
        GMESH_IndexCount(ids[i], &ni);
        GMESH_Vertices(ids[i], &va, &sa);
        GMESH_Vertices(ids2[i], &vb, &sb);
        GT_CheckEqU64(t, sb, sa, "I8: stride igual");
        GT_CheckBytes(t, vb, va, (size_t)na * sa, "I8: vertices identicos");
        GMESH_Indices(ids[i], &va);
        GMESH_Indices(ids2[i], &vb);
        GT_CheckBytes(t, vb, va, (size_t)ni * (i == 0 ? 2u : 4u),
                      "I8: indices identicos");
    }

    /* errores honestos */
    fxglb[0] = 'X';
    GT_CheckEqI64(t, GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc),
                  GMESH_ERR_GLB_MAGIC, "magic malo = GLB_MAGIC");
    fxglb[0] = 'g';
    fxglb[4] = 1;
    GT_CheckEqI64(t, GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc),
                  GMESH_ERR_GLB_MAGIC, "version 1 = GLB_MAGIC");
    fxglb[4] = 2;
    uint8_t total8 = fxglb[8];
    fxglb[8] = 0;
    GT_CheckEqI64(t, GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc),
                  GMESH_ERR_GLB_MAGIC, "longitud incoherente = GLB_MAGIC");
    fxglb[8] = total8;
    fxglb[18] ^= 0xFF; /* tipo del chunk JSON */
    GT_CheckEqI64(t, GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc),
                  GMESH_ERR_GLB_CHUNK, "chunk JSON malo = GLB_CHUNK");
    fxglb[18] ^= 0xFF;

    fixture_min("\"POSITION\":0", 0);
    GT_CheckEqI64(t, GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc), GMESH_OK,
                  "min carga");
    GT_CheckEqI64(t, nc, 1, "min: 1 mesh");
    fixture_min("\"NORMAL\":0", 0);
    GT_CheckEqI64(t, GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc),
                  GMESH_ERR_GLB_SIN_POS, "sin POSITION = GLB_SIN_POS");
    fixture_min("\"POSITION\":0", ",\"mode\":4");
    GT_CheckEqI64(t, GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc), GMESH_OK,
                  "mode 4 ignorado");
    /* accessor de indices con count NO multiplo de 3: JSON a mano */
    {
        static const float pos[3][3] = {{0,0,0},{1,0,0},{0,1,0}};
        static const uint16_t ix[4] = {0,1,2,0};
        n_fxbin = 0;
        size_t oPos = fx_bin_add(pos, sizeof pos);
        size_t oIx = fx_bin_add(ix, sizeof ix);
        snprintf(fxjson, sizeof fxjson,
            "{\"asset\":{\"version\":\"2.0\"},"
            "\"buffers\":[{\"byteLength\":%u}],"
            "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":36},"
            "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":8}],"
            "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,"
            "\"type\":\"VEC3\"},{\"bufferView\":1,\"componentType\":5123,"
            "\"count\":4,\"type\":\"SCALAR\"}],"
            "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},"
            "\"indices\":1}]}]}",
            (unsigned)n_fxbin, (unsigned)oPos, (unsigned)oIx);
        fx_build();
        GT_CheckEqI64(t, GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc),
                      GMESH_ERR_GLB_ACCESOR, "indices 4 = GLB_ACCESOR");
    }
    /* bufferView fuera del BIN */
    {
        static const float pos[3][3] = {{0,0,0},{1,0,0},{0,1,0}};
        static const uint16_t ix[3] = {0,1,2};
        n_fxbin = 0;
        size_t oPos = fx_bin_add(pos, sizeof pos);
        size_t oIx = fx_bin_add(ix, sizeof ix);
        (void)oIx;
        snprintf(fxjson, sizeof fxjson,
            "{\"asset\":{\"version\":\"2.0\"},"
            "\"buffers\":[{\"byteLength\":%u}],"
            "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":9999}],"
            "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,"
            "\"type\":\"VEC3\"}],"
            "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},"
            "\"indices\":0}]}]}",
            (unsigned)n_fxbin, (unsigned)oPos);
        fx_build();
        GT_CheckEqI64(t, GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc),
                      GMESH_ERR_GLB_ACCESOR, "bufferView fuera de BIN = GLB_ACCESOR");
    }
    /* JSON truncado */
    fixture_min("\"POSITION\":0", 0);
    GT_CheckEqI64(t, GMESH_LoadGLBMem(fxglb, n_glb_fix - 4, ids, &nc),
                  GMESH_ERR_GLB_MAGIC, "recorte rompe longitud = GLB_MAGIC");
}

static void sección_glb_fichero(GTTester* t)
{
    fixture_std();
    FILE* f = fopen("/tmp/gmesh_fixture.glb", "wb");
    GT_Check(t, f != 0, "fixture a disco");
    if (f) {
        fwrite(fxglb, 1, n_glb_fix, f);
        fclose(f);
    }
    GMESH_MeshId ids[GMESH_GLB_MAX];
    int nc = 0;
    GT_CheckEqI64(t, GMESH_LoadGLB("/tmp/gmesh_fixture.glb", ids, &nc), GMESH_OK,
                  "LoadGLB por ruta");
    GT_CheckEqI64(t, nc, 2, "ruta: 2 meshes");
    GT_CheckEqI64(t, GMESH_LoadGLB("/tmp/gmesh_no_existe.glb", ids, &nc),
                  GMESH_ERR_IO, "fichero ausente = IO");
}

/* ---------------- 8. llenado de pools (I4) --------------------------- */

static void sección_llenado(GTTester* t)
{
    GMESH_Init();
    GMESH_MeshId ids[GMESH_MAX_MESHES];
    int hechos = 0;
    for (int i = 0; i < GMESH_MAX_MESHES; ++i) {
        ids[i] = mk_tri((uint32_t)(i + 1));
        if (ids[i].idx) ++hechos;
    }
    GT_CheckEqI64(t, hechos, GMESH_MAX_MESHES, "256 meshes caben");
    GT_CheckEqI64(t, mk_tri(0).idx, 0, "mesh 257 = LLENO honesto");
    for (int i = 0; i < 8; ++i) GT_CheckEqI64(t, GMESH_Destroy(ids[i]), GMESH_OK,
                                              "liberacion");
    GT_Check(t, mk_tri(7).idx != 0, "hueco reutilizado");
}

/* ---------------- 9. golden de traza (sin timings) ------------------- */

static void traza(char* buf, size_t cap)
{
    size_t n = 0;
    n += (size_t)snprintf(buf + n, cap - n, "formato: stride P3N3UV2TC=%d\n",
                          GMESH_Stride(GMESH_P3 | GMESH_N3 | GMESH_UV2 |
                                       GMESH_T4 | GMESH_C4));
    GMESH_Init();
    GMESH_MeshId ids[GMESH_GLB_MAX];
    int nc = 0;
    fixture_std();
    GMESH_Result r = GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc);
    n += (size_t)snprintf(buf + n, cap - n, "glb: r=%s n=%d\n",
                          GMESH_ResultStr(r), nc);
    if (r == GMESH_OK) {
        for (int i = 0; i < nc; ++i) {
            uint32_t attrs = 0, nV = 0, nI = 0;
            GMESH_IndexType it = GMESH_IDX16;
            uint32_t stride = 0;
            GMESH_Format(ids[i], &attrs, &it);
            GMESH_VertexCount(ids[i], &nV);
            GMESH_IndexCount(ids[i], &nI);
            const void* vp = 0;
            GMESH_Vertices(ids[i], &vp, &stride);
            n += (size_t)snprintf(buf + n, cap - n,
                                  "mesh%d: attrs=%u idx=%u v=%u i=%u s=%u h=%016llx\n",
                                  i, (unsigned)attrs, (int)it, nV, nI, stride,
                                  (unsigned long long)GT_Hash(vp,
                                      (size_t)nV * stride));
        }
        float mn[3], mx[3];
        GMESH_Bounds(ids[0], mn, mx);
        n += (size_t)snprintf(buf + n, cap - n,
                              "bounds0: %.3f,%.3f,%.3f .. %.3f,%.3f,%.3f\n",
                              mn[0], mn[1], mn[2], mx[0], mx[1], mx[2]);
        GMESH_SetLOD(ids[0], 0, ids[1]);
        float dists[2] = { 10.0f, 20.0f };
        GMESH_SetLODDists(ids[0], dists);
        n += (size_t)snprintf(buf + n, cap - n, "lod: 5->%d 15->%d 30->%d\n",
                              GMESH_SelectLOD(ids[0], 5.0f),
                              GMESH_SelectLOD(ids[0], 15.0f),
                              GMESH_SelectLOD(ids[0], 30.0f));
    }
    /* rechazos con codigo */
    fixture_min("\"NORMAL\":0", 0);
    r = GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc);
    n += (size_t)snprintf(buf + n, cap - n, "sin_pos: %s\n", GMESH_ResultStr(r));
}

static void sección_golden(GTTester* t)
{
    static char a[4096], b[4096];
    traza(a, sizeof a);
    traza(b, sizeof b);
    GT_CheckEqHash(t, GT_Hash(a, strlen(a)), GT_Hash(b, strlen(b)),
                   "I8: traza reproducible (FNV igual)");
    GT_Golden(t, "tests/golden/gmesh_f0_trace.golden", a, strlen(a));
}

/* ---------------- 10. presupuestos ----------------------------------- */

static double min_ms(int tandas, void (*fn)(void))
{
    double m = 1e30;
    for (int i = 0; i < tandas; ++i) {
        double a = GT_NowMs();
        fn();
        double d = GT_NowMs() - a;
        if (d < m) m = d;
    }
    return m;
}

static GMESH_MeshId g_b1;
static GMESH_Desc g_bd;
static uint16_t g_bidx[6144];
static float g_bverts[4096 * 8];

static void budget_prepara(void)
{
    GMESH_Init();
    memset(&g_bd, 0, sizeof g_bd);
    g_bd.attrs = GMESH_P3 | GMESH_N3 | GMESH_UV2;
    g_bd.vertexCount = 4096;
    llena_verts_en(g_bverts, g_bd.attrs, 4096, 9);
    g_bd.vertices = g_bverts;
    g_bd.indexType = GMESH_IDX16;
    g_bd.indexCount = 6144;
    for (uint32_t i = 0; i < 6144; ++i) g_bidx[i] = (uint16_t)(i % 4096);
    g_bd.indices = g_bidx;
    fixture_std();
}

static void b_create(void)
{
    GMESH_MeshId id;
    GMESH_Create(&g_bd, &id);
    GMESH_Destroy(id);
}

static void b_select(void)
{
    GMESH_SelectLOD(g_b1, 12.0f);
}

static void b_bounds(void)
{
    float mn[3], mx[3];
    GMESH_Bounds(g_b1, mn, mx);
}

static void b_glb(void)
{
    GMESH_MeshId ids[GMESH_GLB_MAX];
    int nc = 0;
    GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc);
}

static void sección_presupuestos(GTTester* t)
{
    budget_prepara();
    GMESH_MeshId id;
    GMESH_Create(&g_bd, &id);
    g_b1 = id;
    float dists[2] = { 10.0f, 20.0f };
    GMESH_SetLODDists(g_b1, dists);

    GT_Budget(t, "create 4096 verts + 6144 idx",
              min_ms(50, b_create) * ASAN_X, 0.10 * ASAN_X);
    GT_Budget(t, "SelectLOD",
              min_ms(1000, b_select) * ASAN_X, 0.0005 * ASAN_X);
#if ASAN_X_B == 1
    GT_Budget(t, "Bounds 4096 verts",
              min_ms(100, b_bounds) * ASAN_X_B, 0.05 * ASAN_X_B);
#else
    /* bajo sanitizadores el bucle de bounds se satura (~0.5-17 ms medido,
     * varianza del backend): SOLO reporte, certificado a -O2
     * (precedente gsprite: metodo de la casa) */
    GT_Check(t, min_ms(100, b_bounds) > 0.0, "Bounds 4096 verts bajo ASan: SOLO reporte");
#endif
    GT_Budget(t, "LoadGLBMem fixture",
              min_ms(50, b_glb) * ASAN_X, 1.0 * ASAN_X);
    GMESH_Destroy(id);
}

/* ---------------- 11. fuzz (modelo espejo) --------------------------- */

typedef struct {
    uint32_t gen[GMESH_MAX_MESHES + 1];   /* espejo de generaciones */
    int alive[GMESH_MAX_MESHES + 1];
    int n_alive;
    uint32_t siguienteGen;
    int fCreates, fDestroys, fCiclos, fSelects;
} Fz;

static Fz g_fz;

static void fz_init(void)
{
    memset(&g_fz, 0, sizeof g_fz);
    g_fz.siguienteGen = 1;
}

static int fz_fn(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)ud;
    uint32_t op = a % 5u;
    if (op == 0 || g_fz.n_alive == 0) {
        /* create pequeño determinista */
        GMESH_Desc d;
        memset(&d, 0, sizeof d);
        static const uint32_t opts[4] = {
            GMESH_P3, GMESH_P3 | GMESH_N3,
            GMESH_P3 | GMESH_N3 | GMESH_UV2, GMESH_P3 | GMESH_UV2 };
        d.attrs = opts[(b >> 3) % 4u];
        d.vertexCount = 3 + (b % 32u);
        llena_verts(d.attrs, d.vertexCount, caso & 0xFFu);
        d.vertices = g_verts_buf;
        d.indexType = (b & 4u) ? GMESH_IDX32 : GMESH_IDX16;
        uint32_t trip = 1 + ((b >> 7) % 8u);
        d.indexCount = trip * 3;
        for (uint32_t i = 0; i < d.indexCount; ++i) {
            uint32_t v = i % d.vertexCount;
            if (d.indexType == GMESH_IDX32) g_idx32_buf[i] = v;
            else g_idx_buf[i] = (uint16_t)v;
        }
        d.indices = (d.indexType == GMESH_IDX32)
                  ? (const void*)g_idx32_buf : (const void*)g_idx_buf;
        GMESH_MeshId id;
        GMESH_Result r = GMESH_Create(&d, &id);
        if (r == GMESH_ERR_LLENO) return 0;      /* arena lleno: honesto (I4) */
        if (r != GMESH_OK) return 1;             /* con arena, jamas */
        ++g_fz.fCreates;
        if (id.idx == 0 || id.idx > GMESH_MAX_MESHES) return 2;
        if (g_fz.alive[id.idx]) return 3;        /* jamas dos vivos por slot */
        if (id.gen != g_fz.siguienteGen) return 4; /* gen global esperado */
        g_fz.siguienteGen++;
        if (g_fz.siguienteGen == 0) g_fz.siguienteGen = 1;
        g_fz.alive[id.idx] = 1;
        g_fz.gen[id.idx] = id.gen;
        ++g_fz.n_alive;
        uint32_t n = 0;
        if (GMESH_VertexCount(id, &n) != GMESH_OK || n != d.vertexCount) return 5;
        const void* vp = 0;
        uint32_t st = 0;
        if (GMESH_Vertices(id, &vp, &st) != GMESH_OK) return 6;
        if (st != (uint32_t)GMESH_Stride(d.attrs)) return 7;
        static const uint32_t szs[5] = { 12, 12, 8, 16, 16 };
        (void)szs;
        /* primer vertice bit a bit contra lo servido */
        uint32_t off[5];
        GMESH_Offsets(d.attrs, off);
        const float* p = (const float*)((const uint8_t*)vp + off[0]);
        float e0 = ((float)((caso & 0xFFu) % 11u)) * 0.5f - 2.5f;
        if (p[0] != e0) return 8;
        return 0;
    }
    if (op == 1) {
        /* destroy de un vivo */
        uint32_t slot = (b % (uint32_t)GMESH_MAX_MESHES) + 1u;
        if (!g_fz.alive[slot]) return 0;
        GMESH_MeshId id = { slot, g_fz.gen[slot] };
        if (GMESH_Destroy(id) != GMESH_OK) return 9;
        g_fz.alive[slot] = 0;
        --g_fz.n_alive;
        ++g_fz.fDestroys;
        GMESH_MeshId viejo = { slot, g_fz.gen[slot] };
        if (GMESH_Alive(viejo) != GMESH_ERR_GENERACION) return 10;
        return 0;
    }
    if (op == 2) {
        /* SetLOD entre dos vivos: sin ciclos en el espejo */
        uint32_t s1 = (b % (uint32_t)GMESH_MAX_MESHES) + 1u;
        uint32_t s2 = ((b >> 8) % (uint32_t)GMESH_MAX_MESHES) + 1u;
        if (!g_fz.alive[s1] || !g_fz.alive[s2] || s1 == s2) return 0;
        GMESH_MeshId m = { s1, g_fz.gen[s1] }, l = { s2, g_fz.gen[s2] };
        GMESH_Result r = GMESH_SetLOD(m, 0, l);
        if (r == GMESH_ERR_ARGS) { ++g_fz.fCiclos; return 0; } /* ciclo real */
        if (r != GMESH_OK) return 11;
        GMESH_MeshId l2 = GMESH_ID_NULO;
        if (GMESH_LODOf(m, 0, &l2) != GMESH_OK) return 12;
        if (l2.idx != s2 || l2.gen != g_fz.gen[s2]) return 13;
        /* crear el ciclo inverso DEBE fallar */
        GMESH_MeshId inv = { s2, g_fz.gen[s2] };
        GMESH_MeshId invL = { s1, g_fz.gen[s1] };
        if (GMESH_SetLOD(inv, 1, invL) != GMESH_ERR_ARGS) return 14;
        ++g_fz.fCiclos;
        return 0;
    }
    if (op == 3) {
        /* SelectLOD en vivo con dists: dentro de {0,1,2} */
        uint32_t s1 = (b % (uint32_t)GMESH_MAX_MESHES) + 1u;
        if (!g_fz.alive[s1]) return 0;
        GMESH_MeshId m = { s1, g_fz.gen[s1] };
        float dists[2] = { 10.0f, 20.0f };
        if (GMESH_SetLODDists(m, dists) != GMESH_OK) return 15;
        int l1 = GMESH_SelectLOD(m, 15.0f);
        int l2 = GMESH_SelectLOD(m, 500.0f);
        if (l1 < 0 || l1 > 2 || l2 < 0 || l2 > 2) return 16;
        if (l2 < l1) return 17;                 /* monotonia */
        ++g_fz.fSelects;
        return 0;
    }
    /* op 4: Bounds en vivo dentro de los valores generados */
    uint32_t s1 = (b % (uint32_t)GMESH_MAX_MESHES) + 1u;
    if (!g_fz.alive[s1]) return 0;
    GMESH_MeshId m = { s1, g_fz.gen[s1] };
    uint32_t attrs = 0;
    GMESH_IndexType it;
    if (GMESH_Format(m, &attrs, &it) != GMESH_OK) return 18;
    if (!(attrs & GMESH_P3)) return 19;
    float mn[3], mx[3];
    if (GMESH_Bounds(m, mn, mx) != GMESH_OK) return 20;
    for (int c = 0; c < 3; ++c)
        if (!(mn[c] >= -3.0f && mx[c] <= 3.0f && mn[c] <= mx[c])) return 21;
    return 0;
}

static void sección_fuzz(GTTester* t)
{
    GMESH_Init(); /* pools limpios: los presupuestos llenaron el arena */
    fz_init();
    GT_Fuzz(t, "fuzz 20k modelo espejo", 0x674D4553u, 20000, fz_fn, 0);
    GT_Check(t, g_fz.fCreates > 1000, "fuzz creo meshes (%d)", g_fz.fCreates);
    GT_Check(t, g_fz.fDestroys > 100, "fuzz destruyo (%d)", g_fz.fDestroys);
    GT_Check(t, g_fz.fCiclos > 10, "fuzz ciclo rechazado (%d)", g_fz.fCiclos);
    GT_Check(t, g_fz.fSelects > 100, "fuzz selects (%d)", g_fz.fSelects);
}

/* ---------------- main ------------------------------------------------ */

int main(void)
{
    GTTester* t = GT_New("gmesh F1#4");

    sección_formato(t);
    sección_create(t);
    sección_techos(t);
    sección_generacion(t);
    sección_lods(t);
    sección_bounds(t);
    sección_glb(t);
    sección_glb_fichero(t);
    sección_llenado(t);
    sección_golden(t);
    sección_presupuestos(t);
    sección_fuzz(t);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
