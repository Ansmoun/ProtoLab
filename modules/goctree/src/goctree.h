/* goctree — ProtoLab módulo NUEVO (F0 #10, catálogo §6.10): aceleración
 * espacial.
 *
 * Octree ESTÁTICO puntero-compacto: Build una vez por mundo, queries
 * const (punto-esfera y AABB, resultados ASC por id), ray-vs-AABB slab.
 * C99 headless: sin malloc tras Init, sin hilos, sin SIMD.
 *
 * Contratos (docs/DISENO.md):
 *   - mismo conjunto de puntos = mismo árbol byte a byte (split por eje
 *     mayor del extents, punto medio exacto, hijo por bits x/y/z)
 *   - resultados SIEMPRE ASC por id (orden de recorrido 0→7 + inserción)
 *   - query con resultados que no caben en cap = -1 (sin recortar)
 *   - compile-out: -DGOT_DISABLED (stubs, ghost test)
 */
#ifndef GOCTREE_H
#define GOCTREE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef GOT_MAX_POINTS
#define GOT_MAX_POINTS 4096
#endif
#ifndef GOT_MAX_NODES
#define GOT_MAX_NODES (2 * GOT_MAX_POINTS)
#endif
#ifndef GOT_MAX_DEPTH
#define GOT_MAX_DEPTH 8
#endif
#define GOT_LEAF_MAX 2 /* puntos por hoja antes de partir */

typedef struct {
    int32_t id;
    float   x, y, z;
} GOTPoint;

typedef struct {
    float minx, miny, minz;
    float maxx, maxy, maxz;
} GOTAabb;

typedef struct {
    GOTAabb extents;
    uint32_t first, count;  /* rango en el array de puntos ordenado */
    int32_t  child[8];      /* -1 = sin hijo (hoja) */
} GOTNode;

typedef struct {
    GOTNode  nodes[GOT_MAX_NODES];
    uint32_t nNodes;
    GOTPoint pts[GOT_MAX_POINTS]; /* copia interna reordenada por Build */
    uint32_t nPts;
    GOTAabb  rootExtents;
} GOTree;

/* vida: 0 = ok | -1 = t NULL */
int GOT_Init(GOTree* t);
void GOT_Clear(GOTree* t);

/* construcción: 0 = ok | -1 = args malos / sin espacio */
int GOT_Build(GOTree* t, const GOTPoint* pts, uint32_t n);

/* queries: n resultados (ASC por id) | -1 = args malos o no cabe */
int GOT_QueryPoint(GOTree* t, float x, float y, float z, float radio,
                   int32_t* idsOut, uint32_t cap);
int GOT_QueryAabb(GOTree* t, const GOTAabb* caja, int32_t* idsOut,
                  uint32_t cap);
/* ray-vs-AABB slab: 1 = cruza dentro de maxDist | 0 = no (dir sin
 * normalizar: maxDist en unidades del parámetro t) */
int GOT_RayAabb(GOTree* t, const float orig[3], const float dir[3],
                float maxDist, const GOTAabb* caja);

/* estructura (del último Build) */
uint32_t GOT_NodeCount(GOTree* t);
uint32_t GOT_LeafCount(GOTree* t);
uint32_t GOT_PointCount(GOTree* t);
void GOT_Extents(GOTree* t, GOTAabb* out); /* out limpio si t NULL */

#ifdef __cplusplus
}
#endif
#endif /* GOCTREE_H */
