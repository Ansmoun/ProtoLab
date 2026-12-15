/* ganim — lector .VRM/.VRMA (contenedor GLB de glTF 2.0 + JSON).
 *
 * Un .VRM y un .VRMA son GLB: cabecera de 12 bytes, chunk JSON, chunk BIN.
 * Esta capa traduce el fichero a la API pública del núcleo: huesos desde
 * los nodos (nombres humanoid de VRM -> rol), rest desde el TRS del nodo,
 * animaciones -> clips con keyframes. Nada más: sin escena, sin mallas.
 */
#ifndef GANIM_GLB_H
#define GANIM_GLB_H

#include "ganim.h"

typedef struct {
    int bones;               /* huesos definidos por la carga */
    int clips;               /* animaciones cargadas como clips */
    char clipNames[16][GAN_MAX_NAME + 1]; /* nombres (para GAN_ClipId) */
} GANLoadResult;

/* Carga un .vrm/.vrma/.glb y define huesos + clips en la sesión viva.
 * Devuelve GAN_OK o un error honesto (fichero, magic, JSON, presupuesto). */
GANResult GAN_LoadGLB(const char* path, GANLoadResult* out);

#endif
