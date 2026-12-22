/* gnav — ProtoLab módulo 29: Navegación A* en grid (M3-3)
 *
 * Búsqueda de caminos determinista sobre grid 8-dir: A* con heap binario
 * en memoria del HOST (cero malloc), costes enteros (10 recto / 14
 * diagonal, sin cortar esquinas), presupuesto de nodos expandidos
 * (fail visible, sin congelarse) y desempates FIJOS (F, luego H, luego
 * índice) → la misma consulta devuelve SIEMPRE el mismo camino bit a
 * bit (contrato con gsave/gnet/replay). El mundo es un bitmap de
 * sólidos del host; la IA persigue replanificando con presupuesto.
 * C99 puro, sin relojes.
 *
 * Fusión de los dos mundos (docs/ENGINE.md):
 *   - moderno: A* con heap binario y heurística octil (reducible a Dijkstra
 *     si el host prohibe diagonales)
 *   - época: grid de navegación con presupuesto de nodos por replan (el
 *     juego de 1998 no expandía 100k nodos por frame: expandía 64 y
 *     caminaba hacia el mejor nodo abierto si no llegaba)
 */
#ifndef GNAV_H
#define GNAV_H

#include <stdbool.h>
#include <stdint.h>

#define GNAV_VERSION "gnav v0.1.0"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GNavResult {
    GNAV_OK = 0,
    GNAV_ERR_ARG = -1,      /* grid/punteros/coordenadas fuera de rango   */
    GNAV_ERR_NOROUTE = -2,  /* destino inalcanzable (expansión agotada)   */
    GNAV_ERR_CAP = -3       /* el camino no cabe en el buffer del host    */
} GNavResult;

typedef struct GNavStats {
    uint32_t expanded;      /* nodos expandidos en la última búsqueda     */
    uint32_t budget;        /* techo declarado                            */
    uint32_t waypoints;     /* waypoints del último camino (sin extremos) */
    bool     hit_budget;    /* true si la expansión agotó el presupuesto  */
} GNavStats;

/* El bitmap de sólidos es del HOST (w*h bytes, 1 = sólido) y vive más
 * que el grid. workspace: buffer del host para heap+costes, de tamaño
 * GNAV_WORK_BYTES(w,h). Todo determinista. */
#define GNAV_WORK_BYTES(w, h) \
    ((size_t)(w) * (h) * (sizeof(int32_t) * 2 + sizeof(uint8_t) + \
                          sizeof(uint16_t) * 2))

typedef struct {
    int    w, h;
    const unsigned char* solid;
    /* workspace (escrito por GNAV_Path, propiedad del host)          */
    int32_t* g;             /* coste desde el origen                      */
    int32_t* f;             /* g + heurística                             */
    uint8_t* closed;
    uint16_t* heap;         /* heap binario de índices de celda           */
    uint16_t* came_from;    /* padre para reconstruir                     */
    int      heap_n;
    uint32_t budget_host;   /* presupuesto fijado por el host (0 = default) */
    GNavStats stats;
} GNavGrid;

/* Costes enteros del octil (deterministas, sin floats). */
#define GNAV_COST_STRAIGHT 10
#define GNAV_COST_DIAG     14

void GNAV_Init(GNavGrid* g, int w, int h, const unsigned char* solid,
               void* workspace);

/* Presupuesto de nodos expandidos por búsqueda (época: la IA de 1998
 * no expandía el mapa entero por frame). Default: el grid completo.
 * 0 = vuelve al default. Fail visible si se agota (stats.hit_budget). */
void GNAV_SetBudget(GNavGrid* g, uint32_t max_expanded);

/* A* de (x0,y0) a (x1,y1). Escribe hasta max_out waypoints (x,y en
 * int16_t intercalados) SIN incluir origen; INCLUYE destino. allow_diag
 * = 0 reduce a 4-dir (época). Devuelve GNAV_OK y *out_n (pares), o
 * error; stats siempre actualizados. Desempate: F asc, luego H asc,
 * luego índice asc — determinista. */
GNavResult GNAV_Path(GNavGrid* g, int x0, int y0, int x1, int y1,
                     int allow_diag, int16_t* out, int max_out, int* out_n);

#ifdef __cplusplus
}
#endif
#endif /* GNAV_H */
