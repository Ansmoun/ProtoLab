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

#endif
