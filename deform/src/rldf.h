/* rldf.h — Deformacion de mallas y materiales (19): nucleo puro.
 * Headless, determinista, sin malloc. La capa raylib (rldf_raylib.h)
 * solo SUBE los vertices deformados y dibuja.
 *
 * Compile-out:  -DRLDF_DISABLED  (stubs vacios, cero coste).
 *
 * Modelo (ver docs/MOTOR.md):
 *   - El material SE DECLARA con parametros: stiffness, recovery,
 *     plasticity, damping (surface type, no codigo por caso).
 *   - El impacto llega como DATO (punto, fuerza, radio); sin Fisicas.
 *   - Cada vertice lleva desplazamiento total = plastico (queda) +
 *     elastico (vuelve con recovery/damping por Tick).
 */
#ifndef RLDF_H
#define RLDF_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RLDF_MAX_MESHES
#define RLDF_MAX_MESHES 8
#endif
#ifndef RLDF_MAX_VERTS
#define RLDF_MAX_VERTS 4096
#endif

typedef struct RLDF_Material {
    float stiffness;    /* hundimiento por unidad de fuerza (0..)      */
    float recovery;     /* fraccion elastica que vuelve por segundo    */
    float plasticity;   /* fraccion del hundimiento que queda (0..1)   */
    float damping;      /* amortiguacion de la vuelta (0..1)           */
} RLDF_Material;

/* Material predefinido: chapa metalica (se abolla y queda abollada) */
RLDF_Material RLDF_Metal(void);
/* Material predefinido: goma (se hunde y vuelve)                    */
RLDF_Material RLDF_Rubber(void);
/* Material predefinido: plastilina (todo queda)                     */
RLDF_Material RLDF_Clay(void);

/* ---- ciclo de vida ------------------------------------------------ */
int      RLDF_Init(uint32_t seed);                 /* 0 = ok */
void     RLDF_Shutdown(void);

/* Malla = buffer de posiciones (count float[3]). Copia interna estatica.
 * Devuelve id >= 0, -1 si no cabe. */
int      RLDF_AddMesh(const float *vertices, int count,
                      const RLDF_Material *mat);

/* ---- configuracion ------------------------------------------------- */
void     RLDF_SetMaterial(int meshId, const RLDF_Material *mat);
void     RLDF_SetQuality(int q);   /* 0..3: escalones de coste */

/* ---- entrada de deformacion ---------------------------------------- */
/* Impacto: punto de contacto, fuerza (unidades arbitrarias), radio de
 * falloff. Los vertices a distancia d <= radius se hunden a lo largo de
 * dir con kernel 1-(d/radius)^2, escalado por stiffness. */
void     RLDF_Impact(int meshId, const float point[3], const float dir[3],
                     float strength, float radius);

/* Deformacion estilizada (sin impacto): aplastar a lo largo de axis
 * factor<1 estira los otros dos ejes (volumen aprox constante). */
void     RLDF_Squash(int meshId, int axis, float factor);

/* ---- tick ---------------------------------------------------------- */
void     RLDF_Tick(float dt);      /* recuperacion elastica + damping */

/* ---- consulta ------------------------------------------------------ */
/* Buffer vivo de posiciones deformadas (count x float[3]). */
const float *RLDF_GetVertices(int meshId, int *count);
/* Desplazamiento maximo absoluto (para oraculo y HUD). */
float    RLDF_MaxDisplacement(int meshId);
int      RLDF_MeshVertexCount(int meshId);

#ifdef __cplusplus
}
#endif
#endif /* RLDF_H */
