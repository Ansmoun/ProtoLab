/* fuzz_gmesh.c — fuzz gtest 12k ops con MODELO ESPEJO del núcleo.
 * Cada iteración aplica una op al módulo Y al espejo; el espejo predice
 * el resultado (incluida la contabilidad de pools) y las invariantes se
 * verifican por iteración: slices, counts, stride, sealed y SelectLOD. */
#include "../../modulos/gmesh/src/gmesh.h"
#include "gtest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct FMLod {
    int      st;        /* 0 vacío, 1 en curso, 2 sellado */
    uint32_t fmt, stride;
    uint32_t vertFirst, vertCount, indexFirst, indexCount;
    uint32_t maxVerts, maxIndices;
    float    errPx;
} FMLod;

typedef struct FMesh { int live; FMLod lods[3]; } FMesh;

typedef struct FCtx {
    uint8_t  glb[16384];
    uint32_t glbLen;
    FMesh    M[GME_MAX_MESHES];
    uint32_t vv, vb, iu;
    int      openM, openL;
} FCtx;

static const uint32_t F_FMTS[5] = {
    GME_VF_POS,
    GME_VF_POS | GME_VF_NORMAL,
    GME_VF_POS | GME_VF_UV,
    GME_VF_POS | GME_VF_NORMAL | GME_VF_UV,
    GME_VF_POS | GME_VF_NORMAL | GME_VF_UV | GME_VF_COLOR
};

static uint32_t f_stride(uint32_t fmt) {
    uint32_t s = 12u;
    if (fmt & GME_VF_NORMAL)  s += 12u;
    if (fmt & GME_VF_UV)      s += 8u;
    if (fmt & GME_VF_TANGENT) s += 16u;
    if (fmt & GME_VF_COLOR)   s += 4u;
    return s;
}

static int f_mesh_ok(FCtx* c, int m) {
    return m >= 0 && m < GME_MAX_MESHES && c->M[m].live;
}

/* predice y aplica en el espejo; devuelve lo que el módulo DEBE dar */
static int f_begin(FCtx* c, int mesh, int lod, uint32_t fmt,
                   uint32_t maxV, uint32_t maxI) {
    if (c->openM >= 0) return GME_ERR_LOCKED;
    if (!f_mesh_ok(c, mesh) || lod < 0 || lod >= GME_MAX_LODS) return GME_ERR_ARG;
    FMLod* L = &c->M[mesh].lods[lod];
    uint32_t st = f_stride(fmt);
    if (st == 0) return GME_ERR_FMT;
    if (maxV == 0u || maxV > GME_MAX_VERTICES ||
        maxI == 0u || maxI > GME_MAX_INDICES) return GME_ERR_ARG;
    if (L->st != 0) return GME_ERR_LOCKED;
    if ((uint64_t)c->vv + maxV > GME_MAX_VERTICES ||
        (uint64_t)c->vb + (uint64_t)maxV * st > 65536u * 52u ||
        (uint64_t)c->iu + maxI > GME_MAX_INDICES) return GME_ERR_FULL;
    L->st = 1;
    L->fmt = fmt;
    L->stride = st;
    L->vertFirst = c->vb;
    L->vertCount = 0;
    L->indexFirst = c->iu;
    L->indexCount = 0;
    L->maxVerts = maxV;
    L->maxIndices = maxI;
    L->errPx = 0.0f;
    c->openM = mesh;
    c->openL = lod;
    return GME_OK;
}

static int f_vertex(FCtx* c, int mesh, int lod) {
    if (c->openM != mesh || c->openL != lod) return GME_ERR_LOCKED;
    FMLod* L = &c->M[mesh].lods[lod];
    if (L->st != 1) return GME_ERR_LOCKED;
    if (L->vertCount >= L->maxVerts) return GME_ERR_FULL;
    L->vertCount++;
    c->vv++;
    c->vb = L->vertFirst + (uint64_t)L->vertCount * L->stride;
    return GME_OK;
}

static int f_index(FCtx* c, int mesh, int lod, uint32_t i) {
    if (c->openM != mesh || c->openL != lod) return GME_ERR_LOCKED;
    FMLod* L = &c->M[mesh].lods[lod];
    if (L->st != 1) return GME_ERR_LOCKED;
    if (L->indexCount >= L->maxIndices) return GME_ERR_FULL;
    if (i >= L->vertCount) return GME_ERR_RANGE;
    L->indexCount++;
    c->iu = L->indexFirst + L->indexCount;
    return GME_OK;
}

static int f_end(FCtx* c, int mesh, int lod, float errPx) {
    if (c->openM != mesh || c->openL != lod) return GME_ERR_LOCKED;
    FMLod* L = &c->M[mesh].lods[lod];
    if (L->vertCount < 1u || L->indexCount < 3u || (L->indexCount % 3u) != 0u)
        return GME_ERR_FMT;
    c->vb = L->vertFirst + (uint64_t)L->vertCount * L->stride;
    c->iu = L->indexFirst + L->indexCount;
    L->errPx = errPx;
    L->st = 2;
    c->openM = -1;
    c->openL = -1;
    return GME_OK;
}

static int f_glb(FCtx* c, int mesh, int lod, int ok) {
    if (!f_mesh_ok(c, mesh) || lod < 0 || lod >= GME_MAX_LODS) return GME_ERR_ARG;
    if (c->openM >= 0) return GME_ERR_LOCKED;
    if (c->M[mesh].lods[lod].st != 0) return GME_ERR_LOCKED;
    if (!ok) return GME_ERR_FMT;
    if (c->vv + 6u > GME_MAX_VERTICES ||
        (uint64_t)c->vb + 6u * 32u > 65536u * 52u ||
        c->iu + 9u > GME_MAX_INDICES) return GME_ERR_FULL;
    FMLod* L = &c->M[mesh].lods[lod];
    L->st = 2;
    L->fmt = GME_VF_POS | GME_VF_NORMAL | GME_VF_UV;
    L->stride = 32u;
    L->vertFirst = c->vb;
    L->vertCount = 6u;
    L->indexFirst = c->iu;
    L->indexCount = 9u;
    L->errPx = 0.0f;
    L->maxVerts = 6u;
    L->maxIndices = 9u;
    c->vv += 6u;
    c->vb = L->vertFirst + 6u * 32u;
    c->iu = L->indexFirst + 9u;
    return GME_OK;
}

static int f_select(FCtx* c, int mesh, float e) {
    if (!f_mesh_ok(c, mesh)) return -1;
    int last = -1;
    for (int l = 0; l < 3; l++) {
        FMLod* L = &c->M[mesh].lods[l];
        if (L->st != 2) continue;
        if (L->errPx >= e) return l;
        last = l;
    }
    return last;
}

static int f_invariantes(FCtx* c, uint32_t caso) {
    int live = 0;
    for (int m = 0; m < GME_MAX_MESHES; m++) {
        if (c->M[m].live) live++;
        for (int l = 0; l < 3; l++) {
            FMLod* L = &c->M[m].lods[l];
            const GMELodInfo* I = GME_GetLODInfo(m, l);
            if (L->st == 0) {
                if (I != 0) return 10;
                continue;
            }
            if (I == 0) return 11;
            if (I->fmt != L->fmt || I->vertFirst != L->vertFirst ||
                I->vertCount != L->vertCount ||
                I->indexFirst != L->indexFirst ||
                I->indexCount != L->indexCount ||
                I->stride != L->stride) return 12;
            if ((I->sealed != 0) != (L->st == 2)) return 13;
            if (L->st == 2 && I->errPx != L->errPx) return 14;
            if (I->vertCount > L->maxVerts || I->indexCount > L->maxIndices)
                return 15;
            if (L->stride != f_stride(L->fmt)) return 16;
        }
    }
    if (GME_MeshCount() != live) return 17;
    /* SelectLOD monotónico: error mayor jamás elige LOD más detallado */
    for (int m = 0; m < GME_MAX_MESHES; m++) {
        if (!c->M[m].live) continue;
        int r1 = GME_SelectLOD(m, 0.25f);
        int r2 = GME_SelectLOD(m, 64.0f);
        if (r1 != f_select(c, m, 0.25f)) return 18;
        if (r2 != f_select(c, m, 64.0f)) return 19;
        if (r1 >= 0 && r2 >= 0 && r2 < r1) return 20;
    }
    (void)caso;
    return 0;
}

static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud) {
    FCtx* c = (FCtx*)ud;
    uint32_t op = a % 10;
    int mesh = (int)(b % GME_MAX_MESHES);
    int lod  = (int)((b >> 5) % 3);
    int r = 0, want = 0;

    switch (op) {
        case 0: {
            char nombre[8];
            nombre[0] = 'f';
            nombre[1] = (char)('0' + (b % 10));
            nombre[2] = 0;
            int id = GME_MeshCreate(nombre);
            int slot = -1;
            for (int i = 0; i < GME_MAX_MESHES; i++)
                if (!c->M[i].live) { slot = i; break; }
            want = slot;
            if (id != want) return 1;
            if (slot >= 0) {
                memset(&c->M[slot], 0, sizeof(FMesh));
                c->M[slot].live = 1;
            }
            break;
        }
        case 1:
            r = GME_MeshDestroy(mesh);
            want = f_mesh_ok(c, mesh) ? GME_OK : GME_ERR_ARG;
            if (r != want) return 2;
            if (want == GME_OK) {
                if (c->openM == mesh) { c->openM = -1; c->openL = -1; }
                c->M[mesh].live = 0;
            }
            break;
        case 2: {
            uint32_t fmt = F_FMTS[(b >> 7) % 5];
            uint32_t maxV = 1u + ((b >> 10) % 64);
            uint32_t maxI = 1u + ((b >> 16) % 192);
            r = GME_LODBegin(mesh, lod, fmt, maxV, maxI);
            want = f_begin(c, mesh, lod, fmt, maxV, maxI);
            if (r != want) return 3;
            break;
        }
        case 3: {
            GME_VertexData d;
            memset(&d, 0, sizeof d);
            d.pos[0] = (float)(b % 97);
            d.pos[1] = (float)((b >> 7) % 89);
            d.pos[2] = (float)((b >> 14) % 83);
            r = GME_Vertex(mesh, lod, &d);
            want = f_vertex(c, mesh, lod);
            if (r != want) return 4;
            break;
        }
        case 4: {
            uint16_t i = (uint16_t)((b >> 8) % 700);
            r = GME_Index(mesh, lod, i);
            want = f_index(c, mesh, lod, i);
            if (r != want) return 5;
            break;
        }
        case 5: {
            uint16_t x = (uint16_t)(b % 128), y = (uint16_t)((b >> 8) % 128),
                     z = (uint16_t)((b >> 16) % 128);
            r = GME_Tri(mesh, lod, x, y, z);
            want = f_index(c, mesh, lod, x);
            if (want == GME_OK) want = f_index(c, mesh, lod, y);
            if (want == GME_OK) want = f_index(c, mesh, lod, z);
            if (r != want) return 6;
            break;
        }
        case 6: {
            float e = (float)(b % 16) * 0.25f;
            r = GME_LODEnd(mesh, lod, e);
            want = f_end(c, mesh, lod, e);
            if (r != want) return 7;
            break;
        }
        case 7: {
            float e = (float)((b >> 4) % 20) * 0.5f;
            r = GME_SelectLOD(mesh, e);
            want = f_select(c, mesh, e);
            if (r != want) return 8;
            break;
        }
        case 8: {
            int ok = ((b >> 9) % 4) != 0;
            char m0 = c->glb[0];
            if (!ok) c->glb[0] = 'X';  /* magic corrupto → FMT */
            r = GME_LoadGLB(mesh, lod, c->glb, c->glbLen);
            c->glb[0] = m0;
            want = f_glb(c, mesh, lod, ok);
            if (r != want) return 9;
            break;
        }
        default: break;
    }
    return f_invariantes(c, caso);
}

int main(void) {
    GTTester* t = GT_New("gmesh-fuzz");
    static FCtx c;
    memset(&c, 0, sizeof c);

    GME_Init();

    /* GLB sintético reutilizado por la op 8 (el mismo builder del
     * oráculo: 2 primitives, 6 verts, 9 índices re-basados) */
    {
        /* reconstruido aquí para no depender del binario del test */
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
        static uint8_t bin[512];
        uint32_t jl = (uint32_t)strlen(J);
        uint32_t jp = (jl + 3u) & ~3u;
        uint32_t bl = 182u, bp = (bl + 3u) & ~3u;
        float pos0[12] = {0,0,0, 1,0,0, 0,1,0, 1,1,0};
        float nrm0[12] = {0,0,1, 0,0,1, 0,0,1, 0,0,1};
        float uv0[8]   = {0,0, 1,0, 0,1, 1,1};
        uint32_t i0[6] = {0,1,2, 2,1,3};
        float pos1[6]  = {100,0,0, 0,100,0};
        uint16_t i1[3] = {0,1,0};
        for (int i = 0; i < 4; i++) {
            uint32_t w;
            memcpy(&w, &pos0[i], 4);
            bin[i * 12] = (uint8_t)w; bin[i * 12 + 1] = (uint8_t)(w >> 8);
            bin[i * 12 + 2] = (uint8_t)(w >> 16); bin[i * 12 + 3] = (uint8_t)(w >> 24);
            memcpy(&w, &nrm0[i], 4);
            bin[48 + i * 12] = (uint8_t)w; bin[49 + i * 12] = (uint8_t)(w >> 8);
            bin[50 + i * 12] = (uint8_t)(w >> 16); bin[51 + i * 12] = (uint8_t)(w >> 24);
        }
        for (int i = 0; i < 4; i++) {
            uint32_t w;
            memcpy(&w, &uv0[i], 4);
            bin[96 + i * 8] = (uint8_t)w; bin[97 + i * 8] = (uint8_t)(w >> 8);
            bin[98 + i * 8] = (uint8_t)(w >> 16); bin[99 + i * 8] = (uint8_t)(w >> 24);
        }
        for (int i = 0; i < 6; i++) {
            bin[128 + i * 4] = (uint8_t)i0[i];
            bin[129 + i * 4] = (uint8_t)(i0[i] >> 8);
            bin[130 + i * 4] = (uint8_t)(i0[i] >> 16);
            bin[131 + i * 4] = (uint8_t)(i0[i] >> 24);
        }
        for (int i = 0; i < 2; i++) {
            uint32_t w;
            memcpy(&w, &pos1[i], 4);
            bin[152 + i * 12] = (uint8_t)w; bin[153 + i * 12] = (uint8_t)(w >> 8);
            bin[154 + i * 12] = (uint8_t)(w >> 16); bin[155 + i * 12] = (uint8_t)(w >> 24);
        }
        for (int i = 0; i < 3; i++) {
            bin[176 + i * 2] = (uint8_t)i1[i];
            bin[177 + i * 2] = (uint8_t)(i1[i] >> 8);
        }
        uint32_t total = 12u + 8u + jp + 8u + bp;
        uint8_t* g = c.glb;
        g[0] = 0x67; g[1] = 0x6C; g[2] = 0x54; g[3] = 0x46;
        g[4] = 2; g[5] = 0; g[6] = 0; g[7] = 0;
        g[8] = (uint8_t)total; g[9] = (uint8_t)(total >> 8);
        g[10] = (uint8_t)(total >> 16); g[11] = (uint8_t)(total >> 24);
        g[12] = (uint8_t)jp; g[13] = (uint8_t)(jp >> 8);
        g[14] = (uint8_t)(jp >> 16); g[15] = (uint8_t)(jp >> 24);
        g[16] = 0x4A; g[17] = 0x53; g[18] = 0x4F; g[19] = 0x4E;
        memcpy(g + 20, J, jl);
        for (uint32_t i = jl; i < jp; i++) g[20 + i] = ' ';
        uint8_t* bc = g + 20 + jp;
        bc[0] = (uint8_t)bp; bc[1] = (uint8_t)(bp >> 8);
        bc[2] = (uint8_t)(bp >> 16); bc[3] = (uint8_t)(bp >> 24);
        bc[4] = 0x42; bc[5] = 0x49; bc[6] = 0x4E; bc[7] = 0;
        memcpy(bc + 8, bin, bl);
        for (uint32_t i = bl; i < bp; i++) bc[8 + i] = 0;
        c.glbLen = total;
        if (GME_LoadGLB(GME_MeshCreate("sanidad"), 0, c.glb, c.glbLen) != GME_OK)
            return 1;  /* el GLB del fuzz debe ser válido */
        GME_Init();
        memset(&c.M, 0, sizeof c.M);
        c.vv = c.vb = c.iu = 0;
        c.openM = c.openL = -1;
    }

    GT_Fuzz(t, "gmesh 12k ops con espejo", 0x674D4553u, 12000, fuzz_op, &c);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
