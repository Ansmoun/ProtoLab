/* goctree_core.c — octree estático puntero-compacto (F0).
 * Ver docs/DISENO.md. Claves:
 *   - split por el eje mayor del extents, punto medio EXACTO (min+max)/2
 *   - hijo = bits (x>medio, y>medio, z>medio) → 0..7; el punto EN el
 *     plano medio va al bit menor (regla cerrada)
 *   - extents del hijo = extents de SUS puntos (árbol apretado)
 *   - hoja ≤ GOT_LEAF_MAX puntos o profundidad GOT_MAX_DEPTH
 *   - query: recursión hijos 0→7 con poda, test fino en hoja,
 *     resultados ASC por id (inserción en el buffer del llamador)
 */
#include "goctree.h"

#include <string.h>

#ifndef GOT_DISABLED

static bool aabb_toca(const GOTAabb* a, const GOTAabb* b)
{
    return a->minx <= b->maxx && a->maxx >= b->minx &&
           a->miny <= b->maxy && a->maxy >= b->miny &&
           a->minz <= b->maxz && a->maxz >= b->minz;
}

int GOT_Init(GOTree* t)
{
    if (!t) return -1;
    memset(t, 0, sizeof *t);
    return 0;
}

void GOT_Clear(GOTree* t)
{
    if (!t) return;
    uint32_t nNodes = t->nNodes, nPts = t->nPts;
    memset(t, 0, sizeof *t);
    (void)nNodes; (void)nPts;
}

uint32_t GOT_NodeCount(GOTree* t) { return t ? t->nNodes : 0; }
uint32_t GOT_PointCount(GOTree* t) { return t ? t->nPts : 0; }

uint32_t GOT_LeafCount(GOTree* t)
{
    if (!t) return 0;
    uint32_t n = 0;
    for (uint32_t i = 0; i < t->nNodes; i++) {
        bool hoja = true;
        for (int h = 0; h < 8; h++)
            if (t->nodes[i].child[h] >= 0) hoja = false;
        if (hoja) n++;
    }
    return n;
}

void GOT_Extents(GOTree* t, GOTAabb* out)
{
    if (!out) return;
    if (!t || !t->nPts) {
        memset(out, 0, sizeof *out);
        return;
    }
    *out = t->rootExtents;
}

/* extents de un rango de puntos */
static void extents_de(const GOTPoint* p, uint32_t n, GOTAabb* out)
{
    out->minx = out->maxx = p[0].x;
    out->miny = out->maxy = p[0].y;
    out->minz = out->maxz = p[0].z;
    for (uint32_t i = 1; i < n; i++) {
        if (p[i].x < out->minx) out->minx = p[i].x;
        if (p[i].x > out->maxx) out->maxx = p[i].x;
        if (p[i].y < out->miny) out->miny = p[i].y;
        if (p[i].y > out->maxy) out->maxy = p[i].y;
        if (p[i].z < out->minz) out->minz = p[i].z;
        if (p[i].z > out->maxz) out->maxz = p[i].z;
    }
}

/* build recursivo: parte el rango [first, first+count) */
static int construir(GOTree* t, uint32_t first, uint32_t count, int depth)
{
    if (t->nNodes >= GOT_MAX_NODES) return -1;
    GOTNode* nodo = t->nodes + t->nNodes;
    memset(nodo, 0, sizeof *nodo);
    for (int h = 0; h < 8; h++) nodo->child[h] = -1;
    nodo->first = first;
    nodo->count = count;
    extents_de(t->pts + first, count, &nodo->extents);
    t->nNodes++; /* el nodo queda reservado ANTES de crear hijos */

    if (count <= GOT_LEAF_MAX || depth >= GOT_MAX_DEPTH) return 0;

    /* eje mayor del extents */
    float ex = nodo->extents.maxx - nodo->extents.minx;
    float ey = nodo->extents.maxy - nodo->extents.miny;
    float ez = nodo->extents.maxz - nodo->extents.minz;
    int eje = ex >= ey && ex >= ez ? 0 : (ey >= ez ? 1 : 2);
    float minv = eje == 0 ? nodo->extents.minx
               : (eje == 1 ? nodo->extents.miny : nodo->extents.minz);
    float maxv = eje == 0 ? nodo->extents.maxx
               : (eje == 1 ? nodo->extents.maxy : nodo->extents.maxz);
    float medio = (minv + maxv) * 0.5f;
    if (!(medio > minv) && !(medio < maxv)) return 0; /* plano degenerado:
                                                         todos iguales en
                                                         el eje → hoja */

    /* partición ESTABLE sin memoria dinámica: buffer estático del
     * módulo (una sola hebra dueña), dos cursores recorriendo i ASC */
    GOTPoint* base = t->pts + first;
    uint32_t nMay = 0;
    for (uint32_t i = 0; i < count; i++) {
        float v = eje == 0 ? base[i].x : (eje == 1 ? base[i].y : base[i].z);
        if (v > medio) nMay++;
    }
    uint32_t nMen = count - nMay;
    if (nMen == 0 || nMay == 0) return 0; /* no separa: hoja */
    static GOTPoint buf[GOT_MAX_POINTS]; /* una hebra dueña (T7) */
    uint32_t wMen = 0, wMay = nMen;
    for (uint32_t i = 0; i < count; i++) {
        float v = eje == 0 ? base[i].x : (eje == 1 ? base[i].y : base[i].z);
        if (v > medio)
            buf[wMay++] = base[i];
        else
            buf[wMen++] = base[i];
    }
    memcpy(base, buf, count * sizeof(GOTPoint));

    /* hijos: el split del eje dominante ocupa 2 de los 8 octantes
     * (eje x → hijos 0 y 4; eje y → 0 y 2; eje z → 0 y 1), los demás
     * quedan -1 (sin octante vacío jamás, extents apretados) */
    int hMen, hMay;
    if (eje == 0)      { hMen = 0; hMay = 4; }
    else if (eje == 1) { hMen = 0; hMay = 2; }
    else               { hMen = 0; hMay = 1; }
    uint32_t idxMen = t->nNodes; /* raíz del subárbol ≤ */
    int rMen = construir(t, first, nMen, depth + 1);
    if (rMen != 0) return rMen;
    uint32_t idxMay = t->nNodes; /* raíz del subárbol >: el nodo que
                                    crear la 2ª recursión, NO el último */
    int rMay = construir(t, first + nMen, nMay, depth + 1);
    if (rMay != 0) return rMay;
    nodo->child[hMen] = (int32_t)idxMen;
    nodo->child[hMay] = (int32_t)idxMay;
    return 0;
}

int GOT_Build(GOTree* t, const GOTPoint* pts, uint32_t n)
{
    if (!t || !pts) return -1;
    if (n > GOT_MAX_POINTS) return -1;
    t->nPts = n;
    memcpy(t->pts, pts, n * sizeof(GOTPoint));
    t->nNodes = 0;
    if (n == 0) {
        memset(&t->rootExtents, 0, sizeof t->rootExtents);
        return 0;
    }
    extents_de(t->pts, n, &t->rootExtents);
    return construir(t, 0, n, 0);
}

/* recogida con orden ASC por id (inserción en el buffer del llamador) */
static int recoger(int32_t* ids, uint32_t* n, uint32_t cap, int32_t id)
{
    if (*n >= cap) return -1;
    uint32_t i = *n;
    while (i > 0 && ids[i - 1] > id) {
        ids[i] = ids[i - 1];
        i--;
    }
    ids[i] = id;
    (*n)++;
    return 0;
}

static int query_rec(const GOTree* t, uint32_t idxNodo, const GOTAabb* caja,
                     bool esfera, float cx, float cy, float cz, float r2,
                     int32_t* ids, uint32_t* n, uint32_t cap)
{
    const GOTNode* nodo = t->nodes + idxNodo;
    if (!aabb_toca(&nodo->extents, caja)) return 0;
    bool hoja = true;
    for (int h = 0; h < 8; h++)
        if (nodo->child[h] >= 0) { hoja = false; break; }
    if (!hoja) {
        for (int h = 0; h < 8; h++) {
            if (nodo->child[h] < 0) continue;
            int rc = query_rec(t, (uint32_t)nodo->child[h], caja, esfera,
                               cx, cy, cz, r2, ids, n, cap);
            if (rc != 0) return rc;
        }
        return 0;
    }
    for (uint32_t i = nodo->first; i < nodo->first + nodo->count; i++) {
        const GOTPoint* p = t->pts + i;
        bool ok;
        if (esfera) {
            float dx = p->x - cx, dy = p->y - cy, dz = p->z - cz;
            ok = dx * dx + dy * dy + dz * dz <= r2;
        } else {
            ok = p->x >= caja->minx && p->x <= caja->maxx &&
                 p->y >= caja->miny && p->y <= caja->maxy &&
                 p->z >= caja->minz && p->z <= caja->maxz;
        }
        if (ok && recoger(ids, n, cap, p->id) != 0) return -1;
    }
    return 0;
}

int GOT_QueryPoint(GOTree* t, float x, float y, float z, float radio,
                   int32_t* idsOut, uint32_t cap)
{
    if (!t || !idsOut || !(radio >= 0.f) || t->nPts == 0) return -1;
    GOTAabb caja;
    caja.minx = x - radio; caja.miny = y - radio; caja.minz = z - radio;
    caja.maxx = x + radio; caja.maxy = y + radio; caja.maxz = z + radio;
    uint32_t n = 0;
    if (query_rec(t, 0, &caja, true, x, y, z, radio * radio, idsOut, &n,
                  cap) != 0)
        return -1;
    return (int)n;
}

int GOT_QueryAabb(GOTree* t, const GOTAabb* caja, int32_t* idsOut,
                  uint32_t cap)
{
    if (!t || !caja || !idsOut || t->nPts == 0) return -1;
    uint32_t n = 0;
    if (query_rec(t, 0, caja, false, 0, 0, 0, 0, idsOut, &n, cap) != 0)
        return -1;
    return (int)n;
}

/* slab method (determinista, sin normalizar dir) */
int GOT_RayAabb(GOTree* t, const float orig[3], const float dir[3],
                float maxDist, const GOTAabb* caja)
{
    if (!t || !orig || !dir || !caja) return -1;
    float tmin = 0.f, tmax = maxDist;
    const float o[3] = {orig[0], orig[1], orig[2]};
    const float d[3] = {dir[0], dir[1], dir[2]};
    const float mn[3] = {caja->minx, caja->miny, caja->minz};
    const float mx[3] = {caja->maxx, caja->maxy, caja->maxz};
    for (int i = 0; i < 3; i++) {
        if (d[i] == 0.f) {
            if (o[i] < mn[i] || o[i] > mx[i]) return 0;
            continue;
        }
        float t1 = (mn[i] - o[i]) / d[i];
        float t2 = (mx[i] - o[i]) / d[i];
        if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        if (tmin > tmax) return 0;
    }
    return 1;
}

#else /* GOT_DISABLED: stubs de la casa */

int GOT_Init(GOTree* t) { (void)t; return -1; }
void GOT_Clear(GOTree* t) { (void)t; }
int GOT_Build(GOTree* t, const GOTPoint* p, uint32_t n)
{ (void)t; (void)p; (void)n; return -1; }
int GOT_QueryPoint(GOTree* t, float x, float y, float z, float r,
                   int32_t* out, uint32_t cap)
{ (void)t; (void)x; (void)y; (void)z; (void)r; (void)out; (void)cap; return -1; }
int GOT_QueryAabb(GOTree* t, const GOTAabb* c, int32_t* out, uint32_t cap)
{ (void)t; (void)c; (void)out; (void)cap; return -1; }
int GOT_RayAabb(GOTree* t, const float o[3], const float d[3], float m,
                const GOTAabb* c)
{ (void)t; (void)o; (void)d; (void)m; (void)c; return -1; }
uint32_t GOT_NodeCount(GOTree* t) { (void)t; return 0; }
uint32_t GOT_LeafCount(GOTree* t) { (void)t; return 0; }
uint32_t GOT_PointCount(GOTree* t) { (void)t; return 0; }
void GOT_Extents(GOTree* t, GOTAabb* out) { (void)t; if (out) memset(out, 0, sizeof *out); }

#endif /* GOT_DISABLED */
