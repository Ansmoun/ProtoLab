/* demo_gmesh.c — demo headless de gmesh (F1 #4): fases EXIT 0.
 * Sin raylib: el contenedor se ejercita por API pura; cada fase imprime
 * un resultado verificable y el EXIT code decide.
 */
#include "../src/gmesh.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int fases_ok = 0, fases_total = 0;
#define FASE(cond, nombre) do { \
    ++fases_total; \
    if (cond) { ++fases_ok; printf("fase %d %-42s OK\n", fases_total, nombre); } \
    else      printf("fase %d %-42s FALLO\n", fases_total, nombre); \
} while (0)

static float verts[512 * 8];
static uint16_t idx16[384];
static uint32_t idx32[384];

static void llena(uint32_t attrs, uint32_t n, uint32_t sem)
{
    uint32_t off[5];
    GMESH_Offsets(attrs, off);
    uint32_t stride = (uint32_t)GMESH_Stride(attrs);
    for (uint32_t i = 0; i < n; ++i) {
        uint8_t* v = (uint8_t*)verts + (size_t)i * stride;
        float* p = (float*)(v + off[0]);
        for (int c = 0; c < 3; ++c)
            p[c] = (float)((sem + i * 7u + (uint32_t)c) % 9u) * 0.5f;
        if (attrs & GMESH_N3) {
            float* q = (float*)(v + off[1]); q[0] = 0; q[1] = 1; q[2] = 0;
        }
        if (attrs & GMESH_UV2) {
            float* q = (float*)(v + off[2]);
            q[0] = (float)(i % 4) / 4.0f; q[1] = (float)(i % 2) / 2.0f;
        }
    }
}

static uint8_t fxbin[8192]; static size_t n_fxbin; static char fxjson[4096];
static uint8_t fxglb[16384]; static size_t n_glb_fix;

static size_t badd(const void* d, size_t n)
{
    while (n_fxbin % 4u) fxbin[n_fxbin++] = 0;
    memcpy(fxbin + n_fxbin, d, n); size_t o = n_fxbin; n_fxbin += n;
    while (n_fxbin % 4u) fxbin[n_fxbin++] = 0; return o;
}

static void arma_glb(void)
{
    static const float pos[4][3] = {{0,0,0},{1,0,0},{0,1,0},{0,0,1}};
    static const float uv[4][2]  = {{0,0},{1,0},{0,1},{0,0}};
    static const uint16_t ix[6]  = {0,1,2,0,2,3};
    n_fxbin = 0;
    size_t oP = badd(pos, sizeof pos), oU = badd(uv, sizeof uv), oI = badd(ix, sizeof ix);
    snprintf(fxjson, sizeof fxjson,
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"buffers\":[{\"byteLength\":%u}],"
        "\"bufferViews\":["
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":48},"
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":32},"
        "{\"buffer\":0,\"byteOffset\":%u,\"byteLength\":12}],"
        "\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":4,\"type\":\"VEC3\"},"
        "{\"bufferView\":1,\"componentType\":5126,\"count\":4,\"type\":\"VEC2\"},"
        "{\"bufferView\":2,\"componentType\":5123,\"count\":6,\"type\":\"SCALAR\"}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,"
        "\"TEXCOORD_0\":1},\"indices\":2}]}]}",
        (unsigned)n_fxbin, (unsigned)oP, (unsigned)oU, (unsigned)oI);
    size_t jLen = strlen(fxjson);
    while (jLen % 4u) fxjson[jLen++] = ' ';
    uint8_t* p = fxglb;
    uint32_t m = 0x46546C67u, v = 2, t;
    memcpy(p, &m, 4); memcpy(p + 4, &v, 4);
    t = (uint32_t)(20 + jLen + 8 + n_fxbin); memcpy(p + 8, &t, 4);
    t = (uint32_t)jLen; memcpy(p + 12, &t, 4);
    t = 0x4E4F534Au; memcpy(p + 16, &t, 4);
    memcpy(p + 20, fxjson, jLen);
    p = fxglb + 20 + jLen;
    t = (uint32_t)n_fxbin; memcpy(p, &t, 4);
    t = 0x004E4942u; memcpy(p + 4, &t, 4);
    memcpy(p + 8, fxbin, n_fxbin);
    n_glb_fix = 20 + jLen + 8 + n_fxbin;
}

int main(void)
{
    GMESH_Init();

    /* fases 1-2: formato declarativo y creacion */
    FASE(GMESH_Stride(GMESH_P3 | GMESH_N3 | GMESH_UV2) == 32, "formato P3+N3+UV2 = 32");
    GMESH_Desc d;
    memset(&d, 0, sizeof d);
    d.attrs = GMESH_P3 | GMESH_N3 | GMESH_UV2;
    d.vertexCount = 36;
    llena(d.attrs, 36, 1);
    d.vertices = verts;
    d.indexType = GMESH_IDX16;
    d.indexCount = 36;
    for (uint32_t i = 0; i < 36; ++i) idx16[i] = (uint16_t)(i % 36);
    d.indices = idx16;
    GMESH_MeshId hi;
    FASE(GMESH_Create(&d, &hi) == GMESH_OK, "create 36 verts idx16");

    /* fase 3: bounds exactos */
    float mn[3], mx[3];
    FASE(GMESH_Bounds(hi, mn, mx) == GMESH_OK && mn[0] == 0.0f && mx[0] == 4.0f,
         "bounds 0..4 en X");

    /* fases 4-6: LODs con umbrales */
    GMESH_Desc dl = d;
    dl.vertexCount = 12;
    llena(dl.attrs, 12, 2);
    dl.indexCount = 12;
    for (uint32_t i = 0; i < 12; ++i) idx16[i] = (uint16_t)(i % 12);
    GMESH_MeshId md;
    dl.indexType = GMESH_IDX32;
    dl.indexCount = 12;
    for (uint32_t i = 0; i < 12; ++i) idx32[i] = i % 12;
    dl.indices = idx32;
    GMESH_MeshId lo;
    FASE(GMESH_Create(&dl, &md) == GMESH_OK, "lod1 creado (idx32)");
    dl.vertexCount = 3; dl.indexCount = 3;
    llena(dl.attrs, 3, 3);
    for (uint32_t i = 0; i < 3; ++i) idx32[i] = i;
    FASE(GMESH_Create(&dl, &lo) == GMESH_OK, "lod2 creado");
    float dists[2] = { 10.0f, 25.0f };
    FASE(GMESH_SetLOD(hi, 0, md) == GMESH_OK && GMESH_SetLOD(hi, 1, lo) == GMESH_OK &&
         GMESH_SetLODDists(hi, dists) == GMESH_OK, "cadena LOD 0<-1 y dists");
    FASE(GMESH_SelectLOD(hi, 5.0f) == 0 && GMESH_SelectLOD(hi, 15.0f) == 1 &&
         GMESH_SelectLOD(hi, 90.0f) == 1 &&
         GMESH_SelectLOD(hi, 25.0f) == 1, "seleccion 5/15/90/empate");

    /* fases 7-8: glb en memoria + fichero */
    arma_glb();
    GMESH_MeshId ids[GMESH_GLB_MAX];
    int nc = 0;
    FASE(GMESH_LoadGLBMem(fxglb, n_glb_fix, ids, &nc) == GMESH_OK && nc == 1,
         "glb en memoria: 1 mesh");
    uint32_t nv = 0;
    GMESH_VertexCount(ids[0], &nv);
    FASE(nv == 4, "glb mesh: 4 verts");
    FILE* f = fopen("/tmp/gmesh_demo.glb", "wb");
    if (f) { fwrite(fxglb, 1, n_glb_fix, f); fclose(f); }
    int nc2 = 0;
    FASE(GMESH_LoadGLB("/tmp/gmesh_demo.glb", ids, &nc2) == GMESH_OK && nc2 == 1,
         "glb por ruta");

    /* fase 9: generacion honesta */
    GMESH_MeshId muerto = { hi.idx, hi.gen + 7u };
    GMESH_Destroy(hi);
    FASE(GMESH_Alive(muerto) == GMESH_ERR_GENERACION, "handle viejo rechazado");

    /* fase 10: techos */
    dl.vertexCount = 70000;
    FASE(GMESH_Create(&dl, &hi) == GMESH_ERR_TECHO, "70000 verts = TECHO");

    GMESH_Shutdown();
    printf("== gmesh demo: %d/%d fases EXIT %d ==\n", fases_ok, fases_total,
           fases_ok == fases_total ? 0 : 1);
    return fases_ok == fases_total ? 0 : 1;
}
