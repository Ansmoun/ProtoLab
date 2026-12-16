/* fps_glb_stub.h — STUB: espera gassets-GLB (carga de modelos por id/ruta)
 *
 * Pedido de capacidad enviado por el buzón (B-F5, 2026-12-16): gassets debe
 * exponer carga de GLB (hoy solo empaquetado GPK; cgltf está vendrado en
 * modulos/gassets/vendor sin API pública de mallas). Mientras llega, la demo
 * carga el viewmodel con el loader glTF del propio raylib en esta capa.
 * Stub ≠ solución: se sustituye cuando gassets aterrice.
 */
#ifndef FPS_GLB_STUB_H
#define FPS_GLB_STUB_H

#include "raylib.h"

/* carga un .glb; Model con meshCount=0 si falla o no existe */
Model fps_stub_cargar_glb(const char *ruta);

#endif
