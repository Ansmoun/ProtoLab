/* fps_collide3d_stub.h — STUB: espera gphys-3D (colisión AABB 3D + raycast 3D)
 *
 * Pedido de capacidad enviado por el buzón a ALFA/BRAVO (B-F1, 2026-12-16).
 * Mientras llega, el FPS usa este resolvedor AABB 3D local mínimo.
 * Stub ≠ solución: se sustituye por gphys cuando el módulo aterrice.
 */
#ifndef FPS_COLLIDE3D_STUB_H
#define FPS_COLLIDE3D_STUB_H

#include "../src/fps_core.h"

/* resuelve el AABB del jugador (radio r; altura h) contra el mapa,
 * eje por eje (X, Z, Y) con dt fijo. Devuelve grounded. */
bool fps_stub_resolve(FpsPlayer *p, const FpsMap *map, float dt);

/* STUB: espera gphys-3D (raycast 3D). Slab test contra AABBs del mapa y
 * de los blancos; devuelve el hit más cercano (0 si no hay). */
typedef struct FpsRayHit {
    bool  impact;
    float t;                /* distancia a lo largo del rayo */
    float point[3], normal[3];
    int   box_id;           /* índice en map, o -1 */
} FpsRayHit;

FpsRayHit fps_stub_raycast(const FpsMap *map, const float orig[3],
                           const float dir[3], float max_dist);

/* slab test unitario contra un AABB (lo usan el raycast y los blancos) */
bool fps_stub_ray_aabb(const float orig[3], const float dir[3],
                       const FpsBox *b, float max_dist, float *t_out,
                       float n_out[3]);

#endif
