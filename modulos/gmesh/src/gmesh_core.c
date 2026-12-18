/* gmesh — núcleo (contenedor de mallas; sin raylib, sin malloc, determinista) */
#include "gmesh.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t attrs;
    GMESH_IndexType indexType;
    uint32_t vcount, icount, stride;
    size_t voff, ioff;
    GMESH_MeshId lod[GMESH_MAX_LODS];
    float lodDists[2];
    int hasDists;
    uint32_t gen;            /* 0 = slot libre */
} Mesh;

static int   g_arrancado;

static Mesh  g_m[GMESH_MAX_MESHES + 1];      /* slots 1..MAX */
static int   g_free[GMESH_MAX_MESHES];
static int   g_nfree;
static uint32_t g_siguienteGen = 1;

#define GMESH_VSTRIDE_MAX 64   /* 12+12+8+16+16 */
static uint8_t g_vpool[GMESH_MAX_VERTS * GMESH_VSTRIDE_MAX];
static uint8_t g_ipool[GMESH_MAX_IDX * 4];
static size_t  g_vused, g_iused;

/* staging para la carga glb (memcpy desde el BIN, sin desalinear) */
static uint8_t g_vstage[GMESH_MAX_VERTS * GMESH_VSTRIDE_MAX];
static uint8_t g_istage[GMESH_MAX_IDX * 4];
static uint8_t g_glbfile[GMESH_GLB_SCRATCH];

static const uint32_t ATTR_SIZE[5] = { 12u, 12u, 8u, 16u, 16u };

const char* GMESH_ResultStr(GMESH_Result r)
{
    switch (r) {
    case GMESH_OK:              return "OK";
    case GMESH_ERR_ARGS:        return "ARGS";
    case GMESH_ERR_LLENO:       return "LLENO";
    case GMESH_ERR_FORMATO:     return "FORMATO";
    case GMESH_ERR_GENERACION:  return "GENERACION";
    case GMESH_ERR_INDICES:     return "INDICES";
    case GMESH_ERR_TECHO:       return "TECHO";
    case GMESH_ERR_GLB_MAGIC:   return "GLB_MAGIC";
    case GMESH_ERR_GLB_JSON:    return "GLB_JSON";
    case GMESH_ERR_GLB_CHUNK:   return "GLB_CHUNK";
    case GMESH_ERR_GLB_ACCESOR: return "GLB_ACCESOR";
    case GMESH_ERR_GLB_SIN_POS: return "GLB_SIN_POS";
    case GMESH_ERR_IO:          return "IO";
    }
    return "?";
}

void GMESH_Init(void)
{
    g_arrancado = 1;
    memset(g_m, 0, sizeof g_m);
    g_nfree = 0;
    for (int i = GMESH_MAX_MESHES; i >= 1; --i) g_free[g_nfree++] = i;
    g_siguienteGen = 1;
    g_vused = g_iused = 0;
}

void GMESH_Shutdown(void) { GMESH_Init(); }

int GMESH_AttrPresent(uint32_t attrs, uint32_t bit) { return (attrs & bit) != 0; }

int GMESH_Stride(uint32_t attrs)
{
    int s = 0;
    for (int i = 0; i < 5; ++i)
        if (attrs & (1u << i)) s += (int)ATTR_SIZE[i];
    return s;
}

void GMESH_Offsets(uint32_t attrs, uint32_t off[5])
{
    uint32_t acc = 0;
    for (int i = 0; i < 5; ++i) {
        if (attrs & (1u << i)) { off[i] = acc; acc += ATTR_SIZE[i]; }
        else                   off[i] = 0;
    }
}

static Mesh* mesh_vivo(GMESH_MeshId id)
{
    if (id.idx == 0 || id.idx > GMESH_MAX_MESHES || id.gen == 0) return 0;
    Mesh* m = &g_m[id.idx];
    return (m->gen == id.gen) ? m : 0;
}

/* ciclo aciclo: desde 'lod', siguiendo TODOS sus enlaces a profundidad <= 3,
 * jamás se alcanza 'm' (capa acotada a 9 slots, sin recursión) */
static int crea_ciclo(GMESH_MeshId m, GMESH_MeshId lod)
{
    GMESH_MeshId capa[GMESH_MAX_LODS];
    int n = 1;
    capa[0] = lod;
    for (int prof = 0; prof < 3 && n > 0; ++prof) {
        GMESH_MeshId sig[GMESH_MAX_LODS * GMESH_MAX_LODS];
        int ns = 0;
        for (int i = 0; i < n; ++i) {
            Mesh* mm = mesh_vivo(capa[i]);
            if (!mm) continue;
            for (int l = 0; l < GMESH_MAX_LODS; ++l) {
                if (mm->lod[l].idx == 0) continue;
                if (mm->lod[l].idx == m.idx && mm->lod[l].gen == m.gen) return 1;
                if (ns < GMESH_MAX_LODS * GMESH_MAX_LODS) sig[ns++] = mm->lod[l];
            }
        }
        memcpy(capa, sig, sizeof(GMESH_MeshId) * (size_t)ns);
        n = ns;
    }
    return 0;
}

GMESH_Result GMESH_Create(const GMESH_Desc* d, GMESH_MeshId* out)
{
    if (!g_arrancado) GMESH_Init(); /* arranque perezoso: usable sin Init */
    if (out) *out = GMESH_ID_NULO;
    if (!d || !out || !d->vertices || !d->indices) return GMESH_ERR_ARGS;
    if (d->attrs == 0 ||
        (d->attrs & ~(GMESH_P3 | GMESH_N3 | GMESH_UV2 | GMESH_T4 | GMESH_C4)) != 0)
        return GMESH_ERR_FORMATO;
    if (d->vertexCount == 0 || d->vertexCount > GMESH_MAX_VERTS) return GMESH_ERR_TECHO;
    if (d->indexType != GMESH_IDX16 && d->indexType != GMESH_IDX32) return GMESH_ERR_ARGS;
    if (d->indexCount == 0 || (d->indexCount % 3) != 0 || d->indexCount > GMESH_MAX_IDX)
        return GMESH_ERR_TECHO;
    if (d->indexType == GMESH_IDX16 && d->vertexCount > 65536u) return GMESH_ERR_TECHO;

    uint32_t stride = (uint32_t)GMESH_Stride(d->attrs);
    size_t needV = (size_t)d->vertexCount * stride;
    size_t needI = (size_t)d->indexCount * (d->indexType == GMESH_IDX16 ? 2u : 4u);
    if (needV + g_vused > sizeof g_vpool || needI + g_iused > sizeof g_ipool)
        return GMESH_ERR_LLENO;

    /* índices dentro de rango (I3) ANTES de copiar */
    if (d->indexType == GMESH_IDX16) {
        const uint16_t* ix = (const uint16_t*)d->indices;
        for (uint32_t i = 0; i < d->indexCount; ++i)
            if (ix[i] >= d->vertexCount) return GMESH_ERR_INDICES;
    } else {
        const uint32_t* ix = (const uint32_t*)d->indices;
        for (uint32_t i = 0; i < d->indexCount; ++i)
            if (ix[i] >= d->vertexCount) return GMESH_ERR_INDICES;
    }

    if (g_nfree == 0) return GMESH_ERR_LLENO;
    int slot = g_free[--g_nfree];
    Mesh* m = &g_m[slot];

    memcpy(g_vpool + g_vused, d->vertices, needV);
    memcpy(g_ipool + g_iused, d->indices, needI);

    memset(m, 0, sizeof *m);
    m->attrs = d->attrs;
    m->indexType = d->indexType;
    m->vcount = d->vertexCount;
    m->icount = d->indexCount;
    m->stride = stride;
    m->voff = g_vused;
    m->ioff = g_iused;
    m->gen = g_siguienteGen++;
    if (g_siguienteGen == 0) g_siguienteGen = 1;
    g_vused += needV;
    g_iused += needI;

    out->idx = (uint32_t)slot;
    out->gen = m->gen;
    return GMESH_OK;
}

GMESH_Result GMESH_Destroy(GMESH_MeshId id)
{
    Mesh* m = mesh_vivo(id);
    if (!m) return GMESH_ERR_GENERACION;
    m->gen = 0;
    g_free[g_nfree++] = (int)id.idx;
    return GMESH_OK;
}

GMESH_Result GMESH_SetLOD(GMESH_MeshId m, int nivel, GMESH_MeshId lod)
{
    Mesh* mm = mesh_vivo(m);
    if (!mm) return GMESH_ERR_GENERACION;
    if (nivel < 0 || nivel >= GMESH_MAX_LODS) return GMESH_ERR_ARGS;
    if (lod.idx != 0) {
        if (!mesh_vivo(lod)) return GMESH_ERR_GENERACION;
        if (lod.idx == m.idx && lod.gen == m.gen) return GMESH_ERR_ARGS;
        if (crea_ciclo(m, lod)) return GMESH_ERR_ARGS;
        if (nivel > 0 && mm->lod[nivel - 1].idx == 0)
            return GMESH_ERR_ARGS; /* enlaces contiguos desde 0 */
    }
    mm->lod[nivel] = lod;
    return GMESH_OK;
}

GMESH_Result GMESH_SetLODDists(GMESH_MeshId m, const float dists[2])
{
    Mesh* mm = mesh_vivo(m);
    if (!mm) return GMESH_ERR_GENERACION;
    if (!dists) return GMESH_ERR_ARGS;
    if (!(dists[0] < dists[1]) || dists[0] < 0.0f) return GMESH_ERR_ARGS;
    mm->lodDists[0] = dists[0];
    mm->lodDists[1] = dists[1];
    mm->hasDists = 1;
    return GMESH_OK;
}

int GMESH_SelectLOD(GMESH_MeshId m, float distancia)
{
    Mesh* mm = mesh_vivo(m);
    if (!mm) return -1;
    if (!mm->hasDists) return 0;
    int lvl = (distancia < mm->lodDists[0]) ? 0
            : (distancia < mm->lodDists[1]) ? 1 : 2;
    while (lvl > 0 && mm->lod[lvl].idx == 0) --lvl; /* enlace vacío: baja */
    return lvl;
}

GMESH_Result GMESH_LODOf(GMESH_MeshId m, int nivel, GMESH_MeshId* out)
{
    Mesh* mm = mesh_vivo(m);
    if (!mm || !out) return mm ? GMESH_ERR_ARGS : GMESH_ERR_GENERACION;
    if (nivel < 0 || nivel >= GMESH_MAX_LODS) return GMESH_ERR_ARGS;
    *out = mm->lod[nivel];
    return GMESH_OK;
}

GMESH_Result GMESH_Alive(GMESH_MeshId m)
{
    return mesh_vivo(m) ? GMESH_OK : GMESH_ERR_GENERACION;
}

GMESH_Result GMESH_VertexCount(GMESH_MeshId m, uint32_t* out)
{
    Mesh* mm = mesh_vivo(m);
    if (!mm || !out) return mm ? GMESH_ERR_ARGS : GMESH_ERR_GENERACION;
    *out = mm->vcount;
    return GMESH_OK;
}

GMESH_Result GMESH_IndexCount(GMESH_MeshId m, uint32_t* out)
{
    Mesh* mm = mesh_vivo(m);
    if (!mm || !out) return mm ? GMESH_ERR_ARGS : GMESH_ERR_GENERACION;
    *out = mm->icount;
    return GMESH_OK;
}

GMESH_Result GMESH_Format(GMESH_MeshId m, uint32_t* attrs, GMESH_IndexType* t)
{
    Mesh* mm = mesh_vivo(m);
    if (!mm || !attrs || !t) return mm ? GMESH_ERR_ARGS : GMESH_ERR_GENERACION;
    *attrs = mm->attrs;
    *t = mm->indexType;
    return GMESH_OK;
}

GMESH_Result GMESH_Bounds(GMESH_MeshId m, float minv[3], float maxv[3])
{
    Mesh* mm = mesh_vivo(m);
    if (!mm) return GMESH_ERR_GENERACION;
    if (!minv || !maxv) return GMESH_ERR_ARGS;
    if (!(mm->attrs & GMESH_P3)) return GMESH_ERR_FORMATO;
    const uint8_t* v = g_vpool + mm->voff; /* P3 siempre en offset 0 */
    const float* p = (const float*)v;
    float mn[3] = { p[0], p[1], p[2] }, mx[3] = { p[0], p[1], p[2] };
    for (uint32_t i = 1; i < mm->vcount; ++i) {
        const float* q = (const float*)(v + (size_t)i * mm->stride);
        for (int k = 0; k < 3; ++k) {
            if (q[k] < mn[k]) mn[k] = q[k];
            if (q[k] > mx[k]) mx[k] = q[k];
        }
    }
    memcpy(minv, mn, sizeof mn);
    memcpy(maxv, mx, sizeof mx);
    return GMESH_OK;
}

GMESH_Result GMESH_Vertices(GMESH_MeshId m, const void** out, uint32_t* stride)
{
    Mesh* mm = mesh_vivo(m);
    if (!mm || !out || !stride) return mm ? GMESH_ERR_ARGS : GMESH_ERR_GENERACION;
    *out = g_vpool + mm->voff;
    *stride = mm->stride;
    return GMESH_OK;
}

GMESH_Result GMESH_Indices(GMESH_MeshId m, const void** out)
{
    Mesh* mm = mesh_vivo(m);
    if (!mm || !out) return mm ? GMESH_ERR_ARGS : GMESH_ERR_GENERACION;
    *out = g_ipool + mm->ioff;
    return GMESH_OK;
}

/* ================= glb (glTF 2.0 binario) ================= */

typedef struct { const char* p; const char* end; } J;

static void jws(J* j)
{
    while (j->p < j->end && (*j->p == ' ' || *j->p == '\t' ||
                             *j->p == '\n' || *j->p == '\r')) ++j->p;
}

static int jpeek(J* j) { return j->p < j->end ? (unsigned char)*j->p : -1; }

static int jskip(J* j, int prof)
{
    if (prof > 64) return 0;
    jws(j);
    int c = jpeek(j);
    if (c == '[') {
        ++j->p;
        for (;;) {
            jws(j);
            if (j->p >= j->end) return 0;
            if (*j->p == ']') { ++j->p; return 1; }
            if (*j->p == ',') { ++j->p; continue; }
            if (!jskip(j, prof + 1)) return 0;
        }
    }
    if (c == '{') {
        ++j->p;
        for (;;) {
            jws(j);
            if (j->p >= j->end) return 0;
            if (*j->p == '}') { ++j->p; return 1; }
            if (*j->p == ',') { ++j->p; continue; }
            if (*j->p != '"') return 0;
            if (!jskip(j, prof + 1)) return 0;      /* clave */
            jws(j);
            if (j->p >= j->end || *j->p != ':') return 0;
            ++j->p;
            if (!jskip(j, prof + 1)) return 0;      /* valor */
        }
    }
    if (c == '"') {
        ++j->p;
        while (j->p < j->end && *j->p != '"') {
            if (*j->p == '\\' && j->p + 1 < j->end) ++j->p;
            ++j->p;
        }
        if (j->p >= j->end) return 0;
        ++j->p;
        return 1;
    }
    while (j->p < j->end && *j->p != ',' && *j->p != '}' && *j->p != ']')
        ++j->p;
    return j->p < j->end;
}

/* j apunta a '{'; busca "key": valor; deja out en el valor.
 * NO muta j: cada búsqueda parte del inicio del objeto (orden libre). */
static int jobj_get(const J* jin, const char* key, J* out)
{
    J j = *jin;
    jws(&j);
    if (jpeek(&j) != '{') return 0;
    ++j.p;
    size_t klen = strlen(key);
    for (;;) {
        jws(&j);
        if (j.p >= j.end) return 0;
        if (*j.p == '}') return 0;
        if (*j.p == ',') { ++j.p; continue; }
        if (*j.p != '"') return 0;
        const char* kraw = j.p + 1;
        J k = j;
        if (!jskip(&k, 0)) return 0;
        size_t n = (size_t)(k.p - 1 - kraw);
        j.p = k.p;
        jws(&j);
        if (j.p >= j.end || *j.p != ':') return 0;
        ++j.p;
        jws(&j);
        if (n == klen && memcmp(kraw, key, klen) == 0) {
            out->p = j.p;
            out->end = j.end;
            return 1;
        }
        if (!jskip(&j, 0)) return 0;
    }
}

static int jarr_len(const J* jin)
{
    J t = *jin;
    jws(&t);
    if (jpeek(&t) != '[') return -1;
    ++t.p;
    int n = 0;
    for (;;) {
        jws(&t);
        if (t.p >= t.end) return -1;
        if (*t.p == ']') return n;
        if (*t.p == ',') { ++t.p; continue; }
        J e = t;
        if (!jskip(&e, 0)) return -1;
        t.p = e.p;
        ++n;
    }
}

static int jarr_at(const J* jin, int i, J* out)
{
    J j = *jin;
    jws(&j);
    if (jpeek(&j) != '[') return 0;
    ++j.p;
    int n = 0;
    for (;;) {
        jws(&j);
        if (j.p >= j.end) return 0;
        if (*j.p == ']') return 0;
        if (*j.p == ',') { ++j.p; continue; }
        if (n == i) {
            out->p = j.p;
            out->end = j.end;
            return 1;
        }
        if (!jskip(&j, 0)) return 0;
        ++n;
    }
}

static int jstr_is(J* j, const char* lit)
{
    jws(j);
    size_t n = strlen(lit);
    if (jpeek(j) != '"') return 0;
    if ((size_t)(j->end - j->p) < n + 2) return 0;
    if (memcmp(j->p + 1, lit, n) != 0 || j->p[1 + n] != '"') return 0;
    j->p += n + 2;
    return 1;
}

static int jnum_scan(J* j, double* out)
{
    jws(j);
    const char* a = j->p;
    if (a < j->end && (*a == '-' || *a == '+')) ++a;
    const char* q = a;
    while (q < j->end && ((*q >= '0' && *q <= '9') || *q == '.' ||
                          *q == 'e' || *q == 'E' || *q == '-' || *q == '+'))
        ++q;
    if (q == a) return 0;
    char buf[64];
    size_t n = (size_t)(q - a);
    if (n >= sizeof buf) return 0;
    memcpy(buf, a, n);
    buf[n] = 0;
    char* fin = 0;
    double v = strtod(buf, &fin);
    if (fin == buf) return 0;
    *out = v;
    j->p = q;
    return 1;
}

typedef struct {
    const uint8_t* bin;
    size_t binLen;
    J accs, views;   /* copias mutables: los recorridos avanzan p */
} Glb;

typedef struct {
    const uint8_t* datos;   /* dentro del BIN */
    int compSize;           /* bytes por componente */
    int compCount;          /* 1..4 según tipo VEC */
    uint32_t count;         /* nº de elementos */
} Acc;

static int acc_cargar(Glb* g, double idx, Acc* out)
{
    J a, t;
    memset(out, 0, sizeof *out);
    if (idx < 0 || !jarr_at(&g->accs, (int)idx, &a)) return 0;
    if (!jobj_get(&a, "componentType", &t) || !jnum_scan(&t, &idx)) return 0;
    double ct = idx;
    switch ((int)ct) {
    case 5121: out->compSize = 1; break;
    case 5123: out->compSize = 2; break;
    case 5125: out->compSize = 4; break;
    case 5126: out->compSize = 4; break;
    default: return 0;
    }
    if (!jobj_get(&a, "type", &t)) return 0;
    if      (jstr_is(&t, "SCALAR")) out->compCount = 1;
    else if (jstr_is(&t, "VEC2"))   out->compCount = 2;
    else if (jstr_is(&t, "VEC3"))   out->compCount = 3;
    else if (jstr_is(&t, "VEC4"))   out->compCount = 4;
    else return 0;
    if (!jobj_get(&a, "count", &t) || !jnum_scan(&t, &idx) || idx < 0) return 0;
    out->count = (uint32_t)idx;

    /* bufferView + byteOffset (el accessor sin bufferView no se soporta) */
    if (!jobj_get(&a, "bufferView", &t) || !jnum_scan(&t, &idx) || idx < 0) return 0;
    J view;
    if (!jarr_at(&g->views, (int)idx, &view)) return 0;
    double off = 0, len = -1;
    J vo;
    if (jobj_get(&view, "byteOffset", &vo) && !jnum_scan(&vo, &off)) return 0;
    if (!jobj_get(&view, "byteLength", &vo) || !jnum_scan(&vo, &len)) return 0;
    if (off < 0 || len < 0) return 0;
    double need = (double)out->count * out->compCount * out->compSize;
    if (need > len) return 0;
    if ((size_t)off + (size_t)len > g->binLen) return 0;
    out->datos = g->bin + (size_t)off;
    return 1;
}

static int leer_f32(const Acc* a, uint32_t i, int comp, float* o)
{
    if (a->compSize != 4 || i >= a->count || comp >= a->compCount) return 0;
    memcpy(o, a->datos + ((size_t)i * a->compCount + comp) * 4u, 4);
    return 1;
}

static uint32_t leer_idx(const Acc* a, uint32_t i, int* es32)
{
    *es32 = (a->compSize == 4);
    uint32_t v = 0;
    const uint8_t* d = a->datos + (size_t)i * a->compSize;
    if (a->compSize == 1) v = d[0];
    else if (a->compSize == 2) memcpy(&v, d, 2), v &= 0xFFFFu;
    else memcpy(&v, d, 4);
    return v;
}

GMESH_Result GMESH_LoadGLBMem(const void* datos, size_t n,
                              GMESH_MeshId outs[GMESH_GLB_MAX], int* cargados)
{
    if (cargados) *cargados = 0;
    if (outs) for (int i = 0; i < GMESH_GLB_MAX; ++i) outs[i] = GMESH_ID_NULO;
    if (!datos || !outs || !cargados) return GMESH_ERR_ARGS;
    if (n < 20) return GMESH_ERR_GLB_MAGIC;

    const uint8_t* b = (const uint8_t*)datos;
    uint32_t magic, version, total;
    memcpy(&magic, b, 4);
    memcpy(&version, b + 4, 4);
    memcpy(&total, b + 8, 4);
    if (magic != 0x46546C67u || version != 2 || (size_t)total != n)
        return GMESH_ERR_GLB_MAGIC;

    uint32_t jLen, jType;
    memcpy(&jLen, b + 12, 4);
    memcpy(&jType, b + 16, 4);
    if (jType != 0x4E4F534Au || 20u + (uint64_t)jLen > n) return GMESH_ERR_GLB_CHUNK;

    const uint8_t* bin = 0;
    size_t binLen = 0;
    size_t pos = 20u + (size_t)jLen; /* tras el chunk JSON: 12+8+jLen */
    /* el JSON chunk ocupa 8 + jLen desde 12; el BIN va alineado a 4 */
    {
        uint32_t bLen = 0, bType = 0;
        if (pos + 8u > n) return GMESH_ERR_GLB_CHUNK;
        memcpy(&bLen, b + pos, 4);
        memcpy(&bType, b + pos + 4, 4);
        if (bType != 0x004E4942u) return GMESH_ERR_GLB_CHUNK;
        pos += 8u;
        if (pos + (uint64_t)bLen > n) return GMESH_ERR_GLB_CHUNK;
        bin = b + pos;
        binLen = bLen;
    }

    Glb g;
    g.bin = bin;
    g.binLen = binLen;
    J root;
    root.p = (const char*)b + 20;
    root.end = root.p + jLen;

    J raiz = root; /* copia: la búsqueda no muta */
    if (!jobj_get(&raiz, "accessors", &g.accs)) return GMESH_ERR_GLB_JSON;
    if (!jobj_get(&raiz, "bufferViews", &g.views)) return GMESH_ERR_GLB_JSON;
    if (!jobj_get(&raiz, "meshes", &raiz)) return GMESH_ERR_GLB_JSON;

    int nm = jarr_len(&raiz);
    if (nm < 0) return GMESH_ERR_GLB_JSON;

    GMESH_MeshId hechos[GMESH_GLB_MAX];
    int nhechos = 0;
    GMESH_Result rc = GMESH_OK;

    for (int mi = 0; mi < nm && rc == GMESH_OK; ++mi) {
        J mesh;
        if (!jarr_at(&raiz, mi, &mesh)) { rc = GMESH_ERR_GLB_JSON; break; }
        J prims;
        if (!jobj_get(&mesh, "primitives", &prims)) { rc = GMESH_ERR_GLB_JSON; break; }
        int np = jarr_len(&prims);
        if (np < 0) { rc = GMESH_ERR_GLB_JSON; break; }
        for (int pi = 0; pi < np && rc == GMESH_OK; ++pi) {
            J prim;
            if (!jarr_at(&prims, pi, &prim)) { rc = GMESH_ERR_GLB_JSON; break; }
            J atrib;
            if (!jobj_get(&prim, "attributes", &atrib)) { rc = GMESH_ERR_GLB_JSON; break; }

            double aPos = -1, aNrm = -1, aUv = -1, aTan = -1, aCol = -1, aIdx = -1;
            J t;
            if (!jobj_get(&atrib, "POSITION", &t) || !jnum_scan(&t, &aPos))
                { rc = GMESH_ERR_GLB_SIN_POS; break; }
            if (jobj_get(&atrib, "NORMAL", &t) && !jnum_scan(&t, &aNrm)) rc = GMESH_ERR_GLB_JSON;
            if (rc == GMESH_OK && jobj_get(&atrib, "TEXCOORD_0", &t) && !jnum_scan(&t, &aUv))
                rc = GMESH_ERR_GLB_JSON;
            if (rc == GMESH_OK && jobj_get(&atrib, "TANGENT", &t) && !jnum_scan(&t, &aTan))
                rc = GMESH_ERR_GLB_JSON;
            if (rc == GMESH_OK && jobj_get(&atrib, "COLOR_0", &t) && !jnum_scan(&t, &aCol))
                rc = GMESH_ERR_GLB_JSON;
            if (rc == GMESH_OK && jobj_get(&prim, "indices", &t) && !jnum_scan(&t, &aIdx))
                rc = GMESH_ERR_GLB_JSON;
            if (rc != GMESH_OK) break;

            Acc pos, nrm, uv, tan, col, ind;
            if (!acc_cargar(&g, aPos, &pos) || pos.compSize != 4 ||
                pos.compCount != 3)
                { rc = GMESH_ERR_GLB_ACCESOR; break; }
            if (pos.count == 0 || pos.count > GMESH_MAX_VERTS)
                { rc = GMESH_ERR_TECHO; break; }

            uint32_t attrs = GMESH_P3;
            if (aNrm >= 0) {
                if (!acc_cargar(&g, aNrm, &nrm) || nrm.compSize != 4 ||
                    nrm.compCount != 3 || nrm.count != pos.count)
                    { rc = GMESH_ERR_GLB_ACCESOR; break; }
                attrs |= GMESH_N3;
            }
            if (aUv >= 0) {
                if (!acc_cargar(&g, aUv, &uv) || uv.compSize != 4 ||
                    uv.compCount != 2 || uv.count != pos.count)
                    { rc = GMESH_ERR_GLB_ACCESOR; break; }
                attrs |= GMESH_UV2;
            }
            if (aTan >= 0) {
                if (!acc_cargar(&g, aTan, &tan) || tan.compSize != 4 ||
                    tan.compCount != 4 || tan.count != pos.count)
                    { rc = GMESH_ERR_GLB_ACCESOR; break; }
                attrs |= GMESH_T4;
            }
            if (aCol >= 0) {
                if (!acc_cargar(&g, aCol, &col) || col.compSize != 4 ||
                    col.compCount != 4 || col.count != pos.count)
                    { rc = GMESH_ERR_GLB_ACCESOR; break; }
                attrs |= GMESH_C4;
            }
            if (aIdx < 0) { rc = GMESH_ERR_GLB_ACCESOR; break; }
            if (!acc_cargar(&g, aIdx, &ind) || ind.compCount != 1 ||
                ind.count == 0 || (ind.count % 3) != 0)
                { rc = GMESH_ERR_GLB_ACCESOR; break; }

            uint32_t stride = (uint32_t)GMESH_Stride(attrs);
            if ((size_t)pos.count * stride > sizeof g_vstage)
                { rc = GMESH_ERR_TECHO; break; }

            /* interleaving al staging (memcpy, sin alineación asumida) */
            uint32_t off[5];
            GMESH_Offsets(attrs, off);
            for (uint32_t v = 0; v < pos.count; ++v) {
                uint8_t* dst = g_vstage + (size_t)v * stride;
                for (int c = 0; c < 3; ++c)
                    if (!leer_f32(&pos, v, c, (float*)(dst + off[0] + 4u * c)))
                        { rc = GMESH_ERR_GLB_ACCESOR; break; }
                if (rc != GMESH_OK) break;
                if (attrs & GMESH_N3)
                    for (int c = 0; c < 3; ++c)
                        if (!leer_f32(&nrm, v, c, (float*)(dst + off[1] + 4u * c)))
                            { rc = GMESH_ERR_GLB_ACCESOR; break; }
                if (rc != GMESH_OK) break;
                if (attrs & GMESH_UV2)
                    for (int c = 0; c < 2; ++c)
                        if (!leer_f32(&uv, v, c, (float*)(dst + off[2] + 4u * c)))
                            { rc = GMESH_ERR_GLB_ACCESOR; break; }
                if (rc != GMESH_OK) break;
                if (attrs & GMESH_T4)
                    for (int c = 0; c < 4; ++c)
                        if (!leer_f32(&tan, v, c, (float*)(dst + off[3] + 4u * c)))
                            { rc = GMESH_ERR_GLB_ACCESOR; break; }
                if (rc != GMESH_OK) break;
                if (attrs & GMESH_C4)
                    for (int c = 0; c < 4; ++c)
                        if (!leer_f32(&col, v, c, (float*)(dst + off[4] + 4u * c)))
                            { rc = GMESH_ERR_GLB_ACCESOR; break; }
                if (rc != GMESH_OK) break;
            }
            if (rc != GMESH_OK) break;

            /* índices: ubyte/ushort -> IDX16; uint -> IDX32 (staging) */
            GMESH_IndexType tipo;
            uint32_t icount = ind.count;
            int es32 = 0;
            if (ind.compSize == 4) {
                tipo = GMESH_IDX32;
                if ((size_t)icount * 4u > sizeof g_istage) { rc = GMESH_ERR_TECHO; break; }
                uint32_t* di = (uint32_t*)g_istage;
                for (uint32_t i = 0; i < icount; ++i)
                    di[i] = leer_idx(&ind, i, &es32);
            } else {
                tipo = GMESH_IDX16;
                if ((size_t)icount * 2u > sizeof g_istage) { rc = GMESH_ERR_TECHO; break; }
                uint16_t* di = (uint16_t*)g_istage;
                for (uint32_t i = 0; i < icount; ++i) {
                    uint32_t v = leer_idx(&ind, i, &es32);
                    if (v > 0xFFFFu) { rc = GMESH_ERR_TECHO; break; }
                    di[i] = (uint16_t)v;
                }
                if (rc != GMESH_OK) break;
            }

            GMESH_Desc d;
            memset(&d, 0, sizeof d);
            d.attrs = attrs;
            d.vertexCount = pos.count;
            d.vertices = g_vstage;
            d.indexType = tipo;
            d.indexCount = icount;
            d.indices = g_istage;

            if (nhechos >= GMESH_GLB_MAX) { rc = GMESH_ERR_TECHO; break; }
            GMESH_MeshId id;
            GMESH_Result r2 = GMESH_Create(&d, &id);
            if (r2 != GMESH_OK) { rc = r2; break; }
            hechos[nhechos++] = id;
        }
    }

    if (rc != GMESH_OK) {
        for (int i = nhechos - 1; i >= 0; --i) GMESH_Destroy(hechos[i]);
        *cargados = 0;
        return rc;
    }
    for (int i = 0; i < nhechos; ++i) outs[i] = hechos[i];
    *cargados = nhechos;
    return GMESH_OK;
}

GMESH_Result GMESH_LoadGLB(const char* ruta,
                           GMESH_MeshId outs[GMESH_GLB_MAX], int* cargados)
{
    if (cargados) *cargados = 0;
    if (!ruta || !outs || !cargados) return GMESH_ERR_ARGS;
    FILE* f = fopen(ruta, "rb");
    if (!f) return GMESH_ERR_IO;
    size_t n = fread(g_glbfile, 1, sizeof g_glbfile, f);
    int over = fgetc(f) != EOF;
    fclose(f);
    if (over) return GMESH_ERR_TECHO;
    return GMESH_LoadGLBMem(g_glbfile, n, outs, cargados);
}
