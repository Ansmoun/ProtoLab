/* gphys_box2d.h — gphys (módulo 8) carril Box2D: adopción DENTRO del
 * módulo (F1). El vendor (Box2D 3.1.0, MIT) vive en vendor/box2d/ y
 * NUNCA se expone crudo: esta fachada es la única vía. Contrato
 * congelado v0.1.0. El host crea/destruye; el módulo no hace malloc
 * por frame (solo en Create y en los cuerpos creados). C11 en el
 * carril (requisito del vendor: stdatomic); el núcleo propio sigue C99.
 */
#ifndef GPHYS_BOX2D_H
#define GPHYS_BOX2D_H

#include <stdbool.h>

#define GPHY_B2_VERSION "gphys-box2d v0.1.0 (Box2D 3.1.0 vendored, MIT)"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct GPB_World GPB_World;

/* Mundo con gravedad (0, gravityY). NULL si gravityY no es finita. */
GPB_World* GPB_Create(float gravityY);

/* Caja DINÁMICA (centro x,y, semi-ancho/alto hx,hy, densidad>0).
 * Devuelve handle >= 0 o -1 si el argumento es inválido o no hay sitio. */
int GPB_Box(GPB_World* w, float x, float y, float hx, float hy, float density);

/* Plano estático horizontal con SUPERFICIE superior exactamente en y
 * (media caja enterrada 0.5, semiancho 1000). Handle >= 0 o -1. */
int GPB_Plane(GPB_World* w, float y);

/* Paso fijo: dt del host, substeps internos fijos (determinista). */
void GPB_Step(GPB_World* w, float dt);

/* Lecturas: false si el handle es inválido. angle en radianes. */
bool GPB_GetTransform(const GPB_World* w, int body,
                      float* x, float* y, float* angle);
bool GPB_GetVelocity(const GPB_World* w, int body, float* vx, float* vy);

/* Techo de cuerpos por mundo (contrato). */
#define GPB_MAX_BODIES 512

void GPB_Destroy(GPB_World* w);

#ifdef __cplusplus
}
#endif
#endif /* GPHYS_BOX2D_H */
