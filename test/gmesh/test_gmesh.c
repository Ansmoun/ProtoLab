/* test_gmesh.c — oráculo de gmesh sobre gtest (framework de la casa).
 * Checks exactos de stride/builder/sellado/contratos, SelectLOD exacto,
 * LoadGLB de GLB SINTÉTICO construido en el propio test (lección
 * OMEGA: chunk JSON con padding, primitives re-basados, u32→u16),
 * atomicidad de la carga, reset post-Init, golden byte a byte y
 * presupuestos GT_Budget. Determinista: cero reloj en la lógica. */
#include "../../modules/gmesh/src/gmesh.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------- helpers GLB */

static void pu32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

static void pf32(uint8_t* p, float f) {
    uint32_t b;
    memcpy(&b, &f, 4);
    pu32(p, b);
}

/* JSON chunk con padding de ESPACIOS y longitud CON padding incluida
 * (lección OMEGA): el parser debe tolerar los bytes de más. */
static uint32_t build_glb(uint8_t* buf, uint32_t cap, const char* json,
                          const uint8_t* bin, uint32_t binLen) {
    uint32_t jl = 0;
    while (json[jl]) jl++;
    uint32_t jp = (jl + 3u) & ~3u;
    uint32_t bp = (binLen + 3u) & ~3u;
    uint32_t total = 12u + 8u + jp + 8u + bp;
    if (total > cap) return 0;
    pu32(buf, 0x46546C67u);
    pu32(buf + 4, 2u);
    pu32(buf + 8, total);
    pu32(buf + 12, jp);
    pu32(buf + 16, 0x4E4F534Au);
    memcpy(buf + 20, json, jl);
    for (uint32_t i = jl; i < jp; i++) buf[20 + i] = ' ';
    uint8_t* bc = buf + 20 + jp;
    pu32(bc, bp);
    pu32(bc + 4, 0x004E4942u);
    memcpy(bc + 8, bin, binLen);
    for (uint32_t i = binLen; i < bp; i++) bc[8 + i] = 0;
    return total;
}

static const char* GLB_JSON_2PRIM =
    "{\"asset\":{\"version\":\"2.0\"},"
    "\"meshes\":[{\"primitives\":["

    "{\"attributes\":{\"POSITION\":0,\"NORMAL\":1,\"TEXCOORD_0\":2},"
    "\"indices\":3},"

    "{\"attributes\":{\"POSITION\":4},"
    "\"indices\":5}]}],"

    "\"accessors\":["
    "{\"bufferView\":0,\"componentType\":5126,\"count\":4,\"type\":\"VEC3\"},"
    "{\"bufferView\":1,\"componentType\":5126,\"count\":4,\"type\":\"VEC3\"},"
    "{\"bufferView\":2,\"componentType\":5126,\"count\":4,\"type\":\"VEC2\"},"
    "{\"bufferView\":3,\"componentType\":5125,\"count\":6,\"type\":\"SCALAR\"},"
    "{\"bufferView\":4,\"componentType\":5126,\"count\":2,\"type\":\"VEC3\"},"
    "{\"bufferView\":5,\"componentType\":5123,\"count\":3,\"type\":\"SCALAR\"}],"

    "\"bufferViews\":["
    "{\"buffer\":0,\"byteOffset\":0,\"byteLength\":48},"
    "{\"buffer\":0,\"byteOffset\":48,\"byteLength\":48},"
    "{\"buffer\":0,\"byteOffset\":96,\"byteLength\":32},"
    "{\"buffer\":0,\"byteOffset\":128,\"byteLength\":24},"
    "{\"buffer\":0,\"byteOffset\":152,\"byteLength\":24},"
    "{\"buffer\":0,\"byteOffset\":176,\"byteLength\":6}],"

    "\"buffers\":[{\"byteLength\":182}]}";

/* BIN: prim0 = 4 verts POS+NRM+UV + 6 idx u32; prim1 = 2 verts POS +
 * 3 idx u16 (re-basados → 4,5,4). */
static void build_bin_2prim(uint8_t* bin) {
    float pos0[12] = {0,0,0, 1,0,0, 0,1,0, 1,1,0};
    float nrm0[12] = {0,0,1, 0,0,1, 0,0,1, 0,0,1};
    float uv0[8]   = {0,0, 1,0, 0,1, 1,1};
    uint32_t idx0[6] = {0,1,2, 2,1,3};
    float pos1[6]  = {100.0f,0,0, 0,100.0f,0};
    uint16_t idx1[3] = {0,1,0};
    for (int i = 0; i < 4; i++) pf32(bin + i * 12, pos0[i]);
    for (int i = 0; i < 4; i++) pf32(bin + 48 + i * 12, nrm0[i]);
    for (int i = 0; i < 4; i++) pf32(bin + 96 + i * 8, uv0[i]);
    for (int i = 0; i < 6; i++) pu32(bin + 128 + i * 4, idx0[i]);
    for (int i = 0; i < 2; i++) pf32(bin + 152 + i * 12, pos1[i]);
    for (int i = 0; i < 3; i++) {
        bin[176 + i * 2] = (uint8_t)idx1[i];
        bin[177 + i * 2] = (uint8_t)(idx1[i] >> 8);
    }
}

static uint8_t  g_bin[512];
static uint8_t  g_glb[16384];
static uint32_t g_glbLen;

static void build_glb_2prim(void) {
    build_bin_2prim(g_bin);
    g_glbLen = build_glb(g_glb, sizeof(g_glb), GLB_JSON_2PRIM, g_bin, 182u);
}

/* GLB grande (512 verts, 510 idx u16) para el presupuesto */
static void build_glb_big(uint8_t* buf, uint32_t cap, uint32_t* outLen) {
    static uint8_t bin[512 * 12 + 510 * 2 + 16];
    static char json[2048];
    const uint32_t V = 512, I = 510;
    for (uint32_t i = 0; i < V; i++) {
        pf32(bin + i * 12, (float)i);
        pf32(bin + i * 12 + 4, 0.0f);
        pf32(bin + i * 12 + 8, 0.0f);
    }
    for (uint32_t t = 0; t < I / 3; t++) {
        uint16_t tri[3] = {(uint16_t)t, (uint16_t)(t + 1), (uint16_t)(t + 2)};
        bin[V * 12 + t * 6]     = (uint8_t)tri[0];
        bin[V * 12 + t * 6 + 1] = (uint8_t)(tri[0] >> 8);
        bin[V * 12 + t * 6 + 2] = (uint8_t)tri[1];
        bin[V * 12 + t * 6 + 3] = (uint8_t)(tri[1] >> 8);
        bin[V * 12 + t * 6 + 4] = (uint8_t)tri[2];
        bin[V * 12 + t * 6 + 5] = (uint8_t)(tri[2] >> 8);
    }
    uint32_t binLen = V * 12 + I * 2;
    snprintf(json, sizeof(json),
             "{\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},"
             "\"indices\":1}]}],"
             "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,"
             "\"count\":%u,\"type\":\"VEC3\"},"
             "{\"bufferView\":1,\"componentType\":5123,\"count\":%u,"
             "\"type\":\"SCALAR\"}],"
             "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,"
             "\"byteLength\":%u},{\"buffer\":0,\"byteOffset\":%u,"
             "\"byteLength\":%u}],\"buffers\":[{\"byteLength\":%u}]}",
             V, I, V * 12, V * 12, I * 2, binLen);
    *outLen = build_glb(buf, cap, json, bin, binLen);
}

/* ------------------------------------------------------- helpers build */

static GME_VertexData vdata(float x, float y, float z, float nx, float ny,
                            float nz, float u, float v) {
    GME_VertexData d;
    memset(&d, 0, sizeof d);
    d.pos[0] = x; d.pos[1] = y; d.pos[2] = z;
    d.nrm[0] = nx; d.nrm[1] = ny; d.nrm[2] = nz;
    d.uv[0] = u; d.uv[1] = v;
    return d;
}

/* cuadrilátero 2 tris en POS|NORMAL|UV */
static int build_quad(int mesh, int lod, float errPx) {
    int r = GME_LODBegin(mesh, lod, GME_VF_POS | GME_VF_NORMAL | GME_VF_UV,
                         4, 6);
    if (r != GME_OK) return r;
    GME_VertexData q[4] = {
        vdata(1, 2, 3, 0, 1, 0, 0, 0),
        vdata(4, 5, 6, 0, 1, 0, 1, 0),
        vdata(7, 8, 9, 0, 1, 0, 0, 1),
        vdata(10, 11, 12, 0, 1, 0, 1, 1)};
    for (int i = 0; i < 4; i++)
        if ((r = GME_Vertex(mesh, lod, &q[i])) != GME_OK) return r;
    if ((r = GME_Tri(mesh, lod, 0, 1, 2)) != GME_OK) return r;
    if ((r = GME_Tri(mesh, lod, 2, 1, 3)) != GME_OK) return r;
    return GME_LODEnd(mesh, lod, errPx);
}

/* --------------------------------------------------------------- test */

int main(void) {
    GTTester* t = GT_New("gmesh");

    /* ---- Init / reset ---- */
    GT_CheckEqI64(t, GME_Init(), 0, "Init devuelve OK");
    GT_CheckEqI64(t, GME_MeshCount(), 0, "Init: 0 mallas");
    GT_Check(t, strcmp(GME_GetError(), "ok") == 0, "error inicial = ok");

    /* ---- stride: tabla exacta ---- */
    GT_CheckEqU64(t, GME_Stride(GME_VF_POS), 12, "stride POS");
    GT_CheckEqU64(t, GME_Stride(GME_VF_POS | GME_VF_NORMAL), 24, "stride POS|NORMAL");
    GT_CheckEqU64(t, GME_Stride(GME_VF_POS | GME_VF_UV), 20, "stride POS|UV");
    GT_CheckEqU64(t, GME_Stride(GME_VF_POS | GME_VF_NORMAL | GME_VF_UV), 32,
                  "stride POS|NORMAL|UV");
    GT_CheckEqU64(t, GME_Stride(GME_VF_POS | GME_VF_NORMAL | GME_VF_UV |
                                GME_VF_TANGENT), 48, "stride +TANGENT");
    GT_CheckEqU64(t, GME_Stride(GME_VF_POS | GME_VF_NORMAL | GME_VF_UV |
                                GME_VF_TANGENT | GME_VF_COLOR), 52,
                  "stride completo");
    GT_CheckEqU64(t, GME_Stride(GME_VF_NORMAL), 0, "sin POS = fmt malo");
    GT_CheckEqU64(t, GME_Stride(0xFFFFFFFFu), 0, "bits desconocidos = fmt malo");

    /* ---- tabla de mallas ---- */
    GT_CheckEqI64(t, GME_MeshCreate("tri"), 0, "primera malla = id 0");
    GT_CheckEqI64(t, GME_MeshCreate("glb"), 1, "segunda malla = id 1");
    GT_CheckEqI64(t, GME_MeshCount(), 2, "count 2");
    GT_Check(t, strcmp(GME_MeshName(0), "tri") == 0, "nombre malla 0");
    GT_CheckEqI64(t, GME_MeshCreate(0), -1, "nombre NULL rechazado");
    char long_name[40];
    memset(long_name, 'x', sizeof(long_name));
    long_name[sizeof(long_name) - 1] = 0;
    GT_CheckEqI64(t, GME_MeshCreate(long_name), -1, "nombre >=32 rechazado");
    GT_CheckEqI64(t, GME_MeshDestroy(0), 0, "destroy id 0");
    GT_CheckEqI64(t, GME_MeshCount(), 1, "count 1 tras destroy");
    GT_CheckEqI64(t, GME_MeshCreate("reuso"), 0, "hueco de tabla reutilizado");
    GT_CheckEqI64(t, GME_MeshDestroy(0), 0, "re-destroy id 0");
    GT_CheckEqI64(t, GME_MeshDestroy(999), GME_ERR_ARG, "destroy id malo");

    /* ---- builder + layout byte a byte ---- */
    GME_Init();
    GT_CheckEqI64(t, GME_MeshCreate("quad"), 0, "malla quad");
    GT_CheckEqI64(t, build_quad(0, 0, 0.5f), 0, "build quad lod0");
    const GMELodInfo* I0 = GME_GetLODInfo(0, 0);
    GT_Check(t, I0 != 0, "LODInfo lod0 existe");
    if (I0) {
        GT_CheckEqU64(t, I0->fmt, GME_VF_POS | GME_VF_NORMAL | GME_VF_UV,
                      "fmt lod0");
        GT_CheckEqU64(t, I0->vertFirst, 0, "vertFirst lod0 = 0");
        GT_CheckEqU64(t, I0->vertCount, 4, "vertCount lod0");
        GT_CheckEqU64(t, I0->indexFirst, 0, "indexFirst lod0 = 0");
        GT_CheckEqU64(t, I0->indexCount, 6, "indexCount lod0");
        GT_CheckEqU64(t, I0->stride, 32, "stride lod0 = 32");
        GT_Check(t, I0->sealed == 1, "lod0 sellado");
    }
    /* layout interleavado exacto: pos,nrm,uv por vértice */
    {
        const uint8_t* vp = GME_VertexPtr(0, 0);
        GT_Check(t, vp != 0, "VertexPtr lod0");
        if (vp) {
            for (int i = 0; i < 4; i++) {
                float x, y, z, nx, ny, nz, u, v;
                memcpy(&x, vp + i * 32, 4);
                memcpy(&y, vp + i * 32 + 4, 4);
                memcpy(&z, vp + i * 32 + 8, 4);
                memcpy(&nx, vp + i * 32 + 12, 4);
                memcpy(&ny, vp + i * 32 + 16, 4);
                memcpy(&nz, vp + i * 32 + 20, 4);
                memcpy(&u, vp + i * 32 + 24, 4);
                memcpy(&v, vp + i * 32 + 28, 4);
                GT_CheckEqF64(t, x, 1.0f + 3.0f * i, 1e-6, "pos x v0..3");
                GT_CheckEqF64(t, y, 2.0f + 3.0f * i, 1e-6, "pos y v0..3");
                GT_CheckEqF64(t, z, 3.0f + 3.0f * i, 1e-6, "pos z v0..3");
                GT_CheckEqF64(t, nx, 0, 1e-6, "nrm x");
                GT_CheckEqF64(t, ny, 1, 1e-6, "nrm y");
                GT_CheckEqF64(t, nz, 0, 1e-6, "nrm z");
                GT_CheckEqF64(t, u, (i % 2) ? 1 : 0, 1e-6, "uv u");
                GT_CheckEqF64(t, v, (i / 2) ? 1 : 0, 1e-6, "uv v");
            }
        }
        const uint16_t* ip = GME_IndexPtr(0, 0);
        GT_Check(t, ip != 0, "IndexPtr lod0");
        if (ip) {
            uint16_t want[6] = {0, 1, 2, 2, 1, 3};
            GT_CheckBytes(t, ip, want, 12, "índices lod0 exactos");
        }
    }
    /* segundo LOD: contiguo bump-style y POS solo */
    GT_CheckEqI64(t, GME_LODBegin(0, 1, GME_VF_POS, 3, 3), 0, "begin lod1");
    GME_VertexData w1 = vdata(9, 9, 9, 0, 0, 0, 0, 0);
    GME_VertexData w2 = vdata(8, 9, 9, 0, 0, 0, 0, 0);
    GME_VertexData w3 = vdata(7, 9, 9, 0, 0, 0, 0, 0);
    GT_CheckEqI64(t, GME_Vertex(0, 1, &w1), 0, "vert lod1 v0");
    GT_CheckEqI64(t, GME_Vertex(0, 1, &w2), 0, "vert lod1 v1");
    GT_CheckEqI64(t, GME_Vertex(0, 1, &w3), 0, "vert lod1 v2");
    GT_CheckEqI64(t, GME_Tri(0, 1, 0, 1, 2), 0, "tri lod1");
    GT_CheckEqI64(t, GME_LODEnd(0, 1, 2.0f), 0, "end lod1");
    const GMELodInfo* I1 = GME_GetLODInfo(0, 1);
    GT_Check(t, I1 != 0, "LODInfo lod1 existe");
    if (I1) {
        GT_CheckEqU64(t, I1->vertFirst, 4u * 32u, "vertFirst lod1 = fin lod0");
        GT_CheckEqU64(t, I1->indexFirst, 6, "indexFirst lod1 = fin lod0");
        GT_CheckEqU64(t, I1->stride, 12, "stride lod1 = 12");
    }
    GT_CheckEqI64(t, GME_MeshLods(0), 2, "2 LODs con datos");

    /* ---- contratos de builder ---- */
    GT_CheckEqI64(t, GME_LODBegin(0, 0, GME_VF_POS, 4, 3), GME_ERR_LOCKED,
                  "begin sobre LOD sellado");
    GT_CheckEqI64(t, GME_Vertex(0, 0, &(GME_VertexData){{0},{0},{0},{0},{0}}),
                  GME_ERR_LOCKED, "vertex sobre LOD no abierto");
    GT_CheckEqI64(t, GME_LODBegin(0, 2, GME_VF_POS, 3, 3), 0, "begin lod2");
    GT_CheckEqI64(t, GME_LODBegin(9, 0, GME_VF_POS, 3, 3), GME_ERR_LOCKED,
                  "builder ÚNICO: segundo begin rechazado");
    GT_CheckEqI64(t, GME_Index(0, 2, 5), GME_ERR_RANGE,
                  "índice >= verts escritos");
    GT_CheckEqI64(t, GME_Index(0, 2, 0), GME_ERR_RANGE,
                  "índice 0 sin verts escritos");
    GT_CheckEqI64(t, GME_Vertex(0, 2, 0), GME_ERR_ARG, "vertex NULL");
    GT_CheckEqI64(t, GME_LODEnd(0, 2, 0), GME_ERR_FMT,
                  "end sin verts ni %3 = FMT");
    GT_CheckEqI64(t, GME_Vertex(0, 2, &(GME_VertexData){{1,1,1},{0},{0},{0},{0}}),
                  0, "builder sigue abierto tras FMT (corregible)");
    GT_CheckEqI64(t, GME_Index(0, 2, 0), 0, "índice 0 tras 1 vert");
    GT_CheckEqI64(t, GME_Index(0, 2, 0), 0, "índice dup válido");
    GT_CheckEqI64(t, GME_Index(0, 2, 0), 0, "índice dup válido 2");
    GT_CheckEqI64(t, GME_LODEnd(0, 2, 8.0f), 0, "end lod2 OK");
    GT_CheckEqI64(t, GME_MeshLods(0), 3, "3 LODs sellados");
    GT_CheckEqI64(t, GME_LODBegin(0, 3, GME_VF_POS, 3, 3), GME_ERR_ARG,
                  "lod 3 fuera de rango");
    GT_CheckEqI64(t, GME_LODBegin(0, -1, GME_VF_POS, 3, 3), GME_ERR_ARG,
                  "lod -1");
    GT_CheckEqI64(t, GME_LODBegin(0, 0, GME_VF_NORMAL, 3, 3), GME_ERR_FMT,
                  "fmt sin POS en begin");
    GT_CheckEqI64(t, GME_LODBegin(0, 0, GME_VF_POS, 0, 3), GME_ERR_ARG,
                  "maxVerts 0");
    GT_CheckEqI64(t, GME_LODBegin(0, 0, GME_VF_POS, 3, 0), GME_ERR_ARG,
                  "maxIndices 0");

    /* ---- agotamiento del pool + reclaim ---- */
    GME_Init();
    GT_CheckEqI64(t, GME_MeshCreate("lleno"), 0, "malla lleno");
    GT_CheckEqI64(t, GME_MeshCreate("otro"), 1, "malla otro");
    GT_CheckEqI64(t, GME_LODBegin(0, 0, GME_VF_POS, GME_MAX_VERTICES, 3), 0,
                  "reserva completa de vértices");
    GT_CheckEqI64(t, GME_Vertex(0, 0, &(GME_VertexData){{1,2,3},{0},{0},{0},{0}}),
                  0, "1 vert");
    GT_CheckEqI64(t, GME_Index(0, 0, 0), 0, "idx 0");
    GT_CheckEqI64(t, GME_Index(0, 0, 0), 0, "idx 1");
    GT_CheckEqI64(t, GME_Index(0, 0, 0), 0, "idx 2");
    GT_CheckEqI64(t, GME_LODEnd(0, 0, 0.5f), 0, "end lleno (reclaim 65535)");
    GT_CheckEqI64(t, GME_LODBegin(1, 0, GME_VF_POS, GME_MAX_VERTICES, 3),
                  GME_ERR_FULL, "solo queda hueco para 65535 verts");
    GT_CheckEqI64(t, GME_LODBegin(1, 0, GME_VF_POS, GME_MAX_VERTICES - 1, 3),
                  0, "65535 verts sí caben (reclaim exacto)");
    GT_CheckEqI64(t, GME_Vertex(1, 0, &(GME_VertexData){{4,5,6},{0},{0},{0},{0}}),
                  0, "1 vert mesh1");
    GT_CheckEqI64(t, GME_Tri(1, 0, 0, 0, 0), 0, "tri mesh1");
    GT_CheckEqI64(t, GME_LODEnd(1, 0, 0.5f), 0, "end mesh1");
    GT_CheckEqI64(t, GME_LODBegin(0, 1, GME_VF_POS, 2, GME_MAX_INDICES + 1),
                  GME_ERR_ARG, "maxIndices sobre techo");
    GT_CheckEqI64(t, GME_LODBegin(0, 1, GME_VF_POS, 2, GME_MAX_INDICES),
                  GME_ERR_FULL, "pool de índices agotado");
    GT_CheckEqI64(t, GME_MeshDestroy(1), 0, "destroy mesh1");
    GT_CheckEqI64(t, GME_LODBegin(1, 0, GME_VF_POS, 3, 3), GME_ERR_ARG,
                  "op sobre id muerto");
    GT_Check(t, GME_VertexPtr(1, 0) == 0, "VertexPtr id muerto = NULL");
    GT_CheckEqI64(t, GME_SelectLOD(1, 1.0f), -1, "SelectLOD id muerto");

    /* ---- reset post-Init (regresión lección OMEGA: el estado NO
     *      sobrevive al ciclo) ---- */
    GME_Init();
    GT_CheckEqI64(t, GME_MeshCount(), 0, "reset: 0 mallas");
    GT_CheckEqI64(t, GME_MeshCreate("post"), 0, "malla post-reset id 0");
    GT_CheckEqI64(t, build_quad(0, 0, 0.0f), 0, "build post-reset");
    const GMELodInfo* Ir = GME_GetLODInfo(0, 0);
    GT_Check(t, Ir != 0 && Ir->vertFirst == 0,
             "pool reseteado: vertFirst vuelve a 0");
    GT_Check(t, GME_GetLODInfo(0, 1) == 0, "lod1 vacío tras reset");
    GT_Check(t, GME_GetStats()->meshesTotal == 1, "stats reseteadas");
    GT_CheckEqI64(t, GME_GetStats()->meshesTotal, 1, "stats vía GetStats");

    /* ---- SelectLOD exacto ---- */
    GME_Init();
    GT_CheckEqI64(t, GME_MeshCreate("lods"), 0, "malla lods");
    GT_CheckEqI64(t, GME_SelectLOD(0, 1.0f), -1, "sin LODs = -1");
    GT_CheckEqI64(t, build_quad(0, 0, 0.5f), 0, "lod0 errPx 0.5");
    GT_CheckEqI64(t, GME_LODBegin(0, 1, GME_VF_POS, 3, 3), 0, "begin lod1");
    GT_CheckEqI64(t, GME_Vertex(0, 1, &(GME_VertexData){{1,1,1},{0},{0},{0},{0}}), 0, "v");
    GT_CheckEqI64(t, GME_Tri(0, 1, 0, 0, 0), 0, "t");
    GT_CheckEqI64(t, GME_LODEnd(0, 1, 2.0f), 0, "lod1 errPx 2.0");
    GT_CheckEqI64(t, GME_LODBegin(0, 2, GME_VF_POS, 3, 3), 0, "begin lod2");
    GT_CheckEqI64(t, GME_Vertex(0, 2, &(GME_VertexData){{1,1,1},{0},{0},{0},{0}}), 0, "v");
    GT_CheckEqI64(t, GME_Tri(0, 2, 0, 0, 0), 0, "t");
    GT_CheckEqI64(t, GME_LODEnd(0, 2, 8.0f), 0, "lod2 errPx 8.0");
    GT_CheckEqI64(t, GME_SelectLOD(0, 0.0f), 0, "select 0.0 → lod0");
    GT_CheckEqI64(t, GME_SelectLOD(0, 0.5f), 0, "select 0.5 → lod0");
    GT_CheckEqI64(t, GME_SelectLOD(0, 0.51f), 1, "select 0.51 → lod1");
    GT_CheckEqI64(t, GME_SelectLOD(0, 2.0f), 1, "select 2.0 → lod1");
    GT_CheckEqI64(t, GME_SelectLOD(0, 2.01f), 2, "select 2.01 → lod2");
    GT_CheckEqI64(t, GME_SelectLOD(0, 1000.0f), 2, "select 1000 → lod2 (burdo)");
    GT_Check(t, GME_GetStats()->lodSelectsTotal == 6, "6 selecciones contadas");

    /* ---- LoadGLB: sintético, re-basado, u32→u16, JSON con padding ---- */
    GME_Init();
    build_glb_2prim();
    GT_Check(t, g_glbLen > 0, "GLB sintético construido");
    GT_CheckEqI64(t, GME_MeshCreate("glbm"), 0, "malla para GLB");
    GT_CheckEqI64(t, GME_LoadGLB(0, 0, g_glb, g_glbLen), 0, "LoadGLB OK");
    const GMELodInfo* Ig = GME_GetLODInfo(0, 0);
    GT_Check(t, Ig != 0, "LOD GLB existe");
    if (Ig) {
        GT_CheckEqU64(t, Ig->fmt, GME_VF_POS | GME_VF_NORMAL | GME_VF_UV,
                      "fmt GLB = POS|NORMAL|UV");
        GT_CheckEqU64(t, Ig->vertCount, 6, "verts GLB = 4+2 (re-basados)");
        GT_CheckEqU64(t, Ig->indexCount, 9, "índices GLB = 6+3");
        GT_Check(t, Ig->sealed == 1, "LOD GLB sellado");
    }
    {
        const uint16_t* ip = GME_IndexPtr(0, 0);
        GT_Check(t, ip != 0, "IndexPtr GLB");
        if (ip) {
            uint16_t want[9] = {0, 1, 2, 2, 1, 3, 4, 5, 4};
            GT_CheckBytes(t, ip, want, 18,
                          "índices GLB: prim1 re-basado a 4,5,4 (u32 y u16)");
        }
        const uint8_t* vp = GME_VertexPtr(0, 0);
        GT_Check(t, vp != 0, "VertexPtr GLB");
        if (vp) {
            float x1, y1;
            memcpy(&x1, vp + 4 * 32, 4);
            memcpy(&y1, vp + 4 * 32 + 4, 4);
            GT_CheckEqF64(t, x1, 100.0f, 1e-5, "vert re-basado 0 x=100");
            GT_CheckEqF64(t, y1, 0.0f, 1e-5, "vert re-basado 0 y=0");
            float nx = 1.0f;
            memcpy(&nx, vp + 4 * 32 + 12, 4);
            GT_CheckEqF64(t, nx, 0.0f, 1e-5,
                          "prim1 sin NORMAL: atributo ausente = 0");
        }
    }
    GT_CheckEqI64(t, GME_GetStats()->glbLoadsTotal, 1, "1 carga GLB contada");

    /* ---- LoadGLB: errores y ATOMICIDAD (sobre lod1, aún vacío) ---- */
    {
        uint8_t bad[64];
        memcpy(bad, g_glb, sizeof bad);
        bad[0] = 'X';
        GT_CheckEqI64(t, GME_LoadGLB(0, 1, bad, g_glbLen), GME_ERR_FMT,
                      "magic malo");
        memcpy(bad, g_glb, sizeof bad);
        pu32(bad + 4, 3u);
        GT_CheckEqI64(t, GME_LoadGLB(0, 1, bad, g_glbLen), GME_ERR_FMT,
                      "versión != 2");
        GT_CheckEqI64(t, GME_LoadGLB(0, 1, g_glb, 8), GME_ERR_FMT,
                      "GLB truncado");
        GT_CheckEqI64(t, GME_LoadGLB(0, 1, 0, 10), GME_ERR_FMT, "data NULL");
        /* índice u32 > 65535 → RANGE y LOD queda VACÍO (atómico) */
        build_bin_2prim(g_bin);
        pu32(g_bin + 128, 70000u);  /* primer índice u32 fuera de u16 */
        uint32_t badLen = build_glb(g_glb, sizeof(g_glb), GLB_JSON_2PRIM,
                                    g_bin, 182u);
        GT_CheckEqI64(t, GME_LoadGLB(0, 1, g_glb, badLen), GME_ERR_RANGE,
                      "índice u32 > 65535 → RANGE");
        GT_Check(t, GME_GetLODInfo(0, 1) == 0, "atómico: LOD queda vacío");
        GT_CheckEqI64(t, GME_LODBegin(0, 1, GME_VF_POS, 3, 3), 0,
                      "pool reclamado: begin normal tras fallo");
        GT_CheckEqI64(t, GME_LODEnd(0, 1, 0) , GME_ERR_FMT, "end vacío FMT");
        GT_CheckEqI64(t, GME_LoadGLB(0, 0, g_glb, g_glbLen), GME_ERR_LOCKED,
                      "GLB sobre LOD sellado (lod0)");
        GME_MeshDestroy(0);
        GT_CheckEqI64(t, GME_MeshCreate("postfail"), 0, "malla tras fallo");
        GME_VertexData d7 = vdata(1, 1, 1, 0, 0, 0, 0, 0);
        GT_CheckEqI64(t, GME_LODBegin(0, 0, GME_VF_POS, GME_MAX_VERTICES - 6, 3),
                      0, "reclaim GLB abortado: libres exactos = 65530 (65536 - 6 del GLB)");
        GT_CheckEqI64(t, GME_Vertex(0, 0, &d7), 0, "vert");
        GT_CheckEqI64(t, GME_Tri(0, 0, 0, 0, 0), 0, "tri");
        GT_CheckEqI64(t, GME_LODEnd(0, 0, 0.5f), 0, "end (usados = 7)");
        GT_CheckEqI64(t, GME_LODBegin(0, 1, GME_VF_POS, GME_MAX_VERTICES - 7, 3),
                      0, "65529 libres exactos (contabilidad exacta)");
        GT_CheckEqI64(t, GME_Vertex(0, 1, &d7), 0, "vert");
        GT_CheckEqI64(t, GME_Tri(0, 1, 0, 0, 0), 0, "tri");
        GT_CheckEqI64(t, GME_LODEnd(0, 1, 0.5f), 0, "end (usados = 8)");
        GT_CheckEqI64(t, GME_LODBegin(0, 2, GME_VF_POS, GME_MAX_VERTICES - 7, 3),
                      GME_ERR_FULL, "65529 ya NO caben: sin fugas ni sobre-conteo");
    }

    /* ---- golden byte a byte: escena fija serializada ---- */
    GME_Init();
    {
        static uint8_t gd[16384];
        size_t gn = 0;
        build_glb_2prim();
        GT_CheckEqI64(t, GME_MeshCreate("tri"), 0, "malla golden tri");
        GT_CheckEqI64(t, build_quad(0, 0, 0.5f), 0, "golden lod0");
        GT_CheckEqI64(t, GME_MeshCreate("glb"), 1, "malla golden glb");
        GT_CheckEqI64(t, GME_LoadGLB(1, 0, g_glb, g_glbLen), 0, "golden GLB");
        for (int m = 0; m < 2; m++) {
            const char* nm = GME_MeshName(m);
            size_t nl = strlen(nm);
            memcpy(gd + gn, nm, nl); gn += nl;
            gd[gn++] = 0;
            for (int l = 0; l < GME_MAX_LODS; l++) {
                const GMELodInfo* I = GME_GetLODInfo(m, l);
                uint32_t zero[9] = {0};
                if (!I) {
                    memcpy(gd + gn, zero, 36);
                    gn += 36;
                    continue;
                }
                uint32_t hdr[9] = {I->fmt, I->vertFirst, I->vertCount,
                                   I->indexFirst, I->indexCount, I->stride,
                                   0, 0, (uint32_t)I->sealed};
                memcpy(&hdr[6], &I->errPx, 4);
                memcpy(gd + gn, hdr, 36);
                gn += 36;
                const uint8_t* vp = GME_VertexPtr(m, l);
                memcpy(gd + gn, vp, (size_t)I->vertCount * I->stride);
                gn += (size_t)I->vertCount * I->stride;
                const uint16_t* ip = GME_IndexPtr(m, l);
                memcpy(gd + gn, ip, (size_t)I->indexCount * 2);
                gn += (size_t)I->indexCount * 2;
            }
        }
        GT_Golden(t, "../../test/gmesh/golden/mesh_v1.bin", gd, gn);
    }

    /* ---- presupuestos (GT_Budget, método de la casa) ---- */
    {
        /* build 1024 verts + 3060 índices, 200 repeticiones */
        GME_Init();
        GME_MeshCreate("bench");
        GME_VertexData d = vdata(1, 2, 3, 0, 1, 0, 0, 0);
        double t0 = GT_NowMs();
        for (int rep = 0; rep < 200; rep++) {
            GME_Init();
            GME_MeshCreate("bench");
            GME_LODBegin(0, 0, GME_VF_POS, 1024, 3060);
            for (int i = 0; i < 1024; i++) GME_Vertex(0, 0, &d);
            for (int k = 0; k < 3060; k++) GME_Index(0, 0, (uint16_t)(k % 1024));
            GME_LODEnd(0, 0, 0.5f);
        }
        double buildMs = (GT_NowMs() - t0) / 200.0;
        printf("presupuesto build 1024v+3060i: %.6f ms <= 0.50\n", buildMs);
        GT_Budget(t, "build 1024v+3060i", buildMs, 0.50);

        /* SelectLOD 20000 llamadas */
        GME_Init();
        GME_MeshCreate("sel");
        for (int l = 0; l < 3; l++) {
            GME_LODBegin(0, l, GME_VF_POS, 3, 3);
            GME_Vertex(0, l, &d);
            GME_Tri(0, l, 0, 0, 0);
            float errs[3] = {0.5f, 2.0f, 8.0f};
            GME_LODEnd(0, l, errs[l]);
        }
        t0 = GT_NowMs();
        float acc = 0;
        for (int i = 0; i < 20000; i++)
            acc += (float)GME_SelectLOD(0, (float)(i % 10) * 0.5f);
        double selMs = (GT_NowMs() - t0) / 20000.0;
        printf("presupuesto SelectLOD: %.6f ms <= 0.0005\n", selMs);
        GT_Budget(t, "SelectLOD", selMs, 0.0005);
        GT_Check(t, acc > 0, "acumulador vivo");

        /* LoadGLB 512 verts ×2 primitives, 100 repeticiones */
        uint32_t bigLen;
        build_glb_big(g_glb, sizeof(g_glb), &bigLen);
        GT_Check(t, bigLen > 0, "GLB grande construido");
        t0 = GT_NowMs();
        for (int rep = 0; rep < 100; rep++) {
            GME_Init();
            GME_MeshCreate("glbbig");
            if (GME_LoadGLB(0, 0, g_glb, bigLen) != GME_OK) break;
        }
        double glbMs = (GT_NowMs() - t0) / 100.0;
        printf("presupuesto LoadGLB 512v: %.6f ms <= 1.00\n", glbMs);
        GT_Budget(t, "LoadGLB 512v", glbMs, 1.00);
        const GMELodInfo* Ib = GME_GetLODInfo(0, 0);
        GT_Check(t, Ib != 0 && Ib->vertCount == 512 && Ib->indexCount == 510,
                 "GLB grande cargado 512v/510i");
    }

    /* ---- kit procedural code-first: caja biselada, octaedro y merge ---- */
    GME_Init();
    {
        float center[3] = { 1.0f, 2.0f, 3.0f };
        float center2[3] = { 10.0f, 2.0f, 3.0f };
        float half[3] = { 2.0f, 3.0f, 4.0f };
        uint8_t color[4] = { 100, 150, 200, 255 };
        int box = GME_KitBox("kitbox", center, half, 0.25f, 0.10f, color, 123);
        GT_Check(t, box >= 0, "KitBox devuelve id");
        const GMELodInfo *bi = GME_GetLODInfo(box, 0);
        GT_Check(t, bi != 0, "KitBox LOD0 existe");
        GT_CheckEqU64(t, bi->vertCount, 96, "caja biselada: 96 vértices");
        GT_CheckEqU64(t, bi->indexCount, 132, "caja biselada: 132 índices");
        GT_CheckEqU64(t, bi->fmt, GME_VF_POS | GME_VF_NORMAL | GME_VF_COLOR,
                      "kit fmt POS|NORMAL|COLOR");
        const uint8_t *bv = (const uint8_t *)GME_VertexPtr(box, 0);
        const uint16_t *bidx = GME_IndexPtr(box, 0);
        int bounds = 1, alpha = 1, indices = 1;
        for (uint32_t i = 0; i < bi->vertCount; i++) {
            const uint8_t *v = bv + (size_t)i * bi->stride;
            float p[3];
            memcpy(p, v, 12);
            for (int a = 0; a < 3; a++) {
                float lo = center[a] - half[a] - 1e-4f;
                float hi = center[a] + half[a] + 1e-4f;
                if (p[a] < lo || p[a] > hi) bounds = 0;
            }
            if (v[24 + 3] != color[3]) alpha = 0;
        }
        for (uint32_t i = 0; i < bi->indexCount; i++)
            if (bidx[i] >= bi->vertCount) indices = 0;
        GT_Check(t, bounds, "KitBox respeta bounding box");
        GT_Check(t, alpha, "KitBox conserva alpha");
        GT_Check(t, indices, "KitBox índices dentro de rango");

        int box2 = GME_KitBox("kitbox2", center2, half, 0.25f, 0.10f, color, 123);
        GT_Check(t, box2 >= 0, "KitBox segunda caja");
        int same = GME_KitBox("kitbox_same", center, half, 0.25f, 0.10f, color, 123);
        const GMELodInfo *si = GME_GetLODInfo(same, 0);
        GT_Check(t, memcmp(GME_VertexPtr(box, 0), GME_VertexPtr(same, 0),
                           (size_t)bi->vertCount * bi->stride) == 0,
                 "mismo seed = vértices idénticos");
        GT_Check(t, memcmp(GME_IndexPtr(box, 0), GME_IndexPtr(same, 0),
                           (size_t)bi->indexCount * 2) == 0,
                 "mismo seed = índices idénticos");
        (void)si;

        int octa = GME_KitOcta("kit_octa", center, 2.0f, 0.10f, color, 99);
        const GMELodInfo *oi = GME_GetLODInfo(octa, 0);
        GT_Check(t, octa >= 0 && oi != 0, "KitOcta devuelve malla");
        GT_CheckEqU64(t, oi->vertCount, 24, "octaedro: 24 vértices flat");
        GT_CheckEqU64(t, oi->indexCount, 24, "octaedro: 8 triángulos");

        int sources[2] = { box, box2 };
        int before = GME_MeshCount();
        GT_CheckEqI64(t, GME_KitMerge("bad_merge", NULL, 2, 0.0f), GME_ERR_ARG,
                      "merge NULL = ARG");
        GT_CheckEqI64(t, GME_MeshCount(), before, "error de merge no crea malla");
        int merged = GME_KitMerge("kit_merged", sources, 2, 1.0f);
        GT_Check(t, merged >= 0, "KitMerge devuelve id");
        const GMELodInfo *mi = GME_GetLODInfo(merged, 0);
        GT_CheckEqU64(t, mi->vertCount, 192, "merge: suma de vértices");
        GT_CheckEqU64(t, mi->indexCount, 264, "merge: suma de índices");
        const uint16_t *midx = GME_IndexPtr(merged, 0);
        const uint16_t *s2idx = GME_IndexPtr(box2, 0);
        int rebase = 1;
        for (uint32_t k = 0; k < 132; k++)
            if (midx[132 + k] != (uint16_t)(s2idx[k] + 96)) rebase = 0;
        GT_Check(t, rebase, "merge re-basea índices de la segunda fuente");
        GT_Check(t, memcmp(GME_VertexPtr(merged, 0), GME_VertexPtr(box, 0),
                           (size_t)bi->vertCount * bi->stride) == 0,
                 "merge conserva primera fuente byte a byte");

        static uint8_t kitGolden[192 * 28 + 264 * 2];
        size_t kn = 0;
        memcpy(kitGolden + kn, GME_VertexPtr(merged, 0), (size_t)mi->vertCount * mi->stride);
        kn += (size_t)mi->vertCount * mi->stride;
        memcpy(kitGolden + kn, midx, (size_t)mi->indexCount * 2);
        kn += (size_t)mi->indexCount * 2;
        GT_Golden(t, "../../test/gmesh/golden/kit_v1.bin", kitGolden, kn);

        GT_CheckEqI64(t, GME_KitBox(NULL, center, half, 0.0f, 0.0f, color, 1),
                      GME_ERR_ARG, "KitBox name NULL = ARG");
        GT_CheckEqI64(t, GME_KitOcta("bad_octa", center, 0.0f, 0.0f, color, 1),
                      GME_ERR_ARG, "KitOcta radius 0 = ARG");
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
