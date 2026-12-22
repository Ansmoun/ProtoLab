/* demo_gmesh.c — demo headless de gmesh (puerta 7).
 * El sandbox no tiene raylib/X11 (precedente ginput/gstream): la demo
 * MUESTRA el sistema construyendo una escena real, cargando un GLB
 * sintético, seleccionando LODs y validando cada fase con números
 * exactos. H2 ×2: la escena se reconstruye dos veces y ambas corridas
 * deben ser byte a byte idénticas. --auto corre todas las fases. */
#include "../../modules/gmesh/src/gmesh.h"

#include <stdio.h>
#include <string.h>

static int phases_ok = 0;
static int phases_total = 0;

static void phase(int n, const char* name, int ok) {
    phases_total++;
    if (ok) phases_ok++;
    printf("FASE %d %s: %s\n", n, name, ok ? "OK" : "FALLO");
}

static void pu32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

static void pf32(uint8_t* p, float f) {
    uint32_t b;
    memcpy(&b, &f, 4);
    pu32(p, b);
}

/* GLB sintético: 2 primitives (4+2 verts re-basados), u32→u16 */
static uint32_t build_glb(uint8_t* glb, uint32_t cap) {
    static uint8_t bin[512];
    static const char* J =
        "{\"meshes\":[{\"primitives\":["
        "{\"attributes\":{\"POSITION\":0,\"NORMAL\":1,\"TEXCOORD_0\":2},"
        "\"indices\":3},{\"attributes\":{\"POSITION\":4},\"indices\":5}]}],"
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
    float pos0[12] = {0,0,0, 1,0,0, 0,1,0, 1,1,0};
    float nrm0[12] = {0,0,1, 0,0,1, 0,0,1, 0,0,1};
    float uv0[8]   = {0,0, 1,0, 0,1, 1,1};
    uint32_t i0[6] = {0,1,2, 2,1,3};
    float pos1[6]  = {100,0,0, 0,100,0};
    uint16_t i1[3] = {0,1,0};
    for (int i = 0; i < 4; i++) {
        pf32(bin + i * 12, pos0[i]);
        pf32(bin + 48 + i * 12, nrm0[i]);
        pf32(bin + 96 + i * 8, uv0[i]);
    }
    for (int i = 0; i < 6; i++) pu32(bin + 128 + i * 4, i0[i]);
    pf32(bin + 152, pos1[0]);
    pf32(bin + 156, pos1[1]);
    pf32(bin + 160, pos1[2]);
    pf32(bin + 164, pos1[3]);
    pf32(bin + 168, pos1[4]);
    pf32(bin + 172, pos1[5]);
    for (int i = 0; i < 3; i++) {
        bin[176 + i * 2] = (uint8_t)i1[i];
        bin[177 + i * 2] = (uint8_t)(i1[i] >> 8);
    }
    uint32_t jl = 0;
    while (J[jl]) jl++;
    uint32_t jp = (jl + 3u) & ~3u;
    uint32_t bl = 182u, bp = (bl + 3u) & ~3u;
    uint32_t total = 12u + 8u + jp + 8u + bp;
    if (total > cap) return 0;
    pu32(glb, 0x46546C67u);
    pu32(glb + 4, 2u);
    pu32(glb + 8, total);
    pu32(glb + 12, jp);
    pu32(glb + 16, 0x4E4F534Au);
    memcpy(glb + 20, J, jl);
    for (uint32_t i = jl; i < jp; i++) glb[20 + i] = ' ';
    uint8_t* bc = glb + 20 + jp;
    pu32(bc, bp);
    pu32(bc + 4, 0x004E4942u);
    memcpy(bc + 8, bin, bl);
    for (uint32_t i = bl; i < bp; i++) bc[8 + i] = 0;
    return total;
}

/* serializa el estado completo de las 2 mallas de la escena */
static size_t serializa(uint8_t* out, uint32_t cap) {
    size_t n = 0;
    for (int m = 0; m < 2; m++) {
        const char* nm = GME_MeshName(m);
        while (*nm && n < cap) out[n++] = (uint8_t)*nm++;
        out[n++] = 0;
        for (int l = 0; l < GME_MAX_LODS; l++) {
            const GMELodInfo* I = GME_GetLODInfo(m, l);
            uint32_t hdr[8] = {0, 0, 0, 0, 0, 0, 0, 0};
            const void* vp = 0;
            const uint16_t* ip = 0;
            uint32_t vb = 0, ib = 0;
            if (I) {
                hdr[0] = I->fmt; hdr[1] = I->vertFirst;
                hdr[2] = I->vertCount; hdr[3] = I->indexFirst;
                hdr[4] = I->indexCount; hdr[5] = I->stride;
                hdr[6] = (uint32_t)I->sealed;
                vp = GME_VertexPtr(m, l);
                ip = GME_IndexPtr(m, l);
                vb = I->vertCount * I->stride;
                ib = I->indexCount * 2u;
            }
            if (n + sizeof(hdr) + vb + ib > cap) return 0;
            memcpy(out + n, hdr, sizeof(hdr));
            n += sizeof(hdr);
            if (vp) { memcpy(out + n, vp, vb); n += vb; }
            if (ip) { memcpy(out + n, ip, ib); n += ib; }
        }
    }
    return n;
}

/* construye la escena fija: mesh 0 construido a mano (3 LODs),
 * mesh 1 cargado del GLB */
static int construye_scene(const uint8_t* glb, uint32_t glbLen) {
    GME_Init();
    if (GME_MeshCreate("quad") != 0) return 0;
    if (GME_MeshCreate("glb") != 1) return 0;
    if (GME_LODBegin(0, 0, GME_VF_POS | GME_VF_NORMAL | GME_VF_UV, 4, 6))
        return 0;
    for (int i = 0; i < 4; i++) {
        GME_VertexData d;
        memset(&d, 0, sizeof d);
        d.pos[0] = (float)(i % 2);
        d.pos[1] = (float)(i / 2);
        d.nrm[1] = 1.0f;
        d.uv[0] = (float)(i % 2);
        d.uv[1] = (float)(i / 2);
        if (GME_Vertex(0, 0, &d)) return 0;
    }
    if (GME_Tri(0, 0, 0, 1, 2) || GME_Tri(0, 0, 2, 1, 3)) return 0;
    if (GME_LODEnd(0, 0, 0.5f)) return 0;
    if (GME_LODBegin(0, 1, GME_VF_POS, 3, 3)) return 0;
    for (int i = 0; i < 3; i++) {
        GME_VertexData d;
        memset(&d, 0, sizeof d);
        d.pos[0] = (float)i;
        if (GME_Vertex(0, 1, &d)) return 0;
    }
    if (GME_Tri(0, 1, 0, 1, 2) || GME_LODEnd(0, 1, 2.0f)) return 0;
    if (GME_LODBegin(0, 2, GME_VF_POS, 3, 3)) return 0;
    {
        GME_VertexData d;
        memset(&d, 0, sizeof d);
        d.pos[0] = 9.0f;
        if (GME_Vertex(0, 2, &d) || GME_Tri(0, 2, 0, 0, 0)) return 0;
    }
    if (GME_LODEnd(0, 2, 8.0f)) return 0;
    if (GME_LoadGLB(1, 0, glb, glbLen)) return 0;
    return 1;
}

int main(int argc, char** argv) {
    int auto_mode = 0;
    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--auto")) auto_mode = 1;
    if (!auto_mode) {
        printf("uso: demo_gmesh --auto\n");
        return 2;
    }

    static uint8_t glb[16384];
    uint32_t glbLen = build_glb(glb, sizeof glb);

    /* FASE 1: escena construida (builder + 3 LODs sellados) */
    phase(1, "escena construida (3 LODs + GLB)", construye_scene(glb, glbLen));

    /* FASE 2: slices y datos exactos */
    const GMELodInfo* I0 = GME_GetLODInfo(0, 0);
    const GMELodInfo* I1 = GME_GetLODInfo(1, 0);
    phase(2, "slices exactos (4v/6i stride 32; GLB 6v/9i re-basado)",
         I0 && I0->vertCount == 4 && I0->indexCount == 6 &&
         I0->stride == 32 && I0->sealed == 1 &&
         I1 && I1->vertCount == 6 && I1->indexCount == 9 &&
         I1->fmt == (GME_VF_POS | GME_VF_NORMAL | GME_VF_UV));

    /* FASE 3: índices del GLB re-basados (u32 y u16 → 4,5,4) */
    const uint16_t* ip = GME_IndexPtr(1, 0);
    int reb = ip && ip[6] == 4 && ip[7] == 5 && ip[8] == 4;
    phase(3, "GLB primitives re-basados y u32→u16", reb);

    /* FASE 4: SelectLOD exacto sobre la escena */
    int sel = GME_SelectLOD(0, 0.5f) == 0 && GME_SelectLOD(0, 0.51f) == 1 &&
              GME_SelectLOD(0, 8.0f) == 2 && GME_SelectLOD(0, 100.0f) == 2;
    phase(4, "SelectLOD determinista (0.5→0, 0.51→1, 8→2, 100→2)", sel);

    /* FASE 5: errores como valores (contratos) */
    int errs = GME_LODBegin(0, 0, GME_VF_POS, 3, 3) == GME_ERR_LOCKED &&
               GME_Index(1, 0, 99) == GME_ERR_LOCKED &&
               GME_LoadGLB(0, 3, glb, glbLen) == GME_ERR_ARG &&
               GME_GetError() != 0;
    phase(5, "errores como valores (LOCKED/ARG sin corromper)", errs);

    /* FASE 6: stats del sistema */
    const GMEStats* S = GME_GetStats();
    phase(6, "stats (2 mallas, 14 verts, 21 índices, 1 GLB)",
         S->meshesLive == 2 && S->vertsServed == 14 &&
         S->indicesServed == 21 && S->glbLoadsTotal == 1);

    /* FASE 7: H2 ×2 — reconstrucción byte a byte idéntica */
    static uint8_t s1[8192], s2[8192];
    size_t n1 = serializa(s1, sizeof s1);
    int h2 = construye_scene(glb, glbLen);
    size_t n2 = serializa(s2, sizeof s2);
    h2 = h2 && n1 == n2 && memcmp(s1, s2, n1) == 0;
    phase(7, "H2 ×2: dos corridas byte a byte idénticas", h2);

    /* FASE 8: reset post-Init (lección OMEGA) y escena reconstruida */
    GME_Init();
    int reset = GME_MeshCount() == 0 && GME_GetLODInfo(0, 0) == 0 &&
                construye_scene(glb, glbLen);
    phase(8, "reset post-Init + reconstrucción desde cero", reset);

    printf("gmesh demo: %d/%d fases OK\n", phases_ok, phases_total);
    printf("GME_Stats: mallas=%u verts=%u indices=%u glb=%u\n",
           (unsigned)GME_GetStats()->meshesLive,
           (unsigned)GME_GetStats()->vertsServed,
           (unsigned)GME_GetStats()->indicesServed,
           (unsigned)GME_GetStats()->glbLoadsTotal);
    return phases_ok == phases_total ? 0 : 1;
}
