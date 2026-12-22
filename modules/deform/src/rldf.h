/* rldf.h — Deformacion de mallas y materiales (19): nucleo puro.
 * Headless, determinista, sin malloc. La capa raylib (rldf_raylib.h)
 * solo SUBE los vertices deformados y dibuja.
 *
 * Compile-out:  -DRLDF_DISABLED  (stubs vacios, cero coste).
 *
 * Modelo (ver docs/ENGINE.md):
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

/* ---- viento (fuerza ambiental continua) ------------------------------ */
/* Epoca: banderas y hierba de los juegos de los 90 (fuerza senoidal
 * barata por frame). Moderno: la rafaga es una onda de Ammann et al
 * simplificada — strength modulada por 0.7+0.3*sin(t*gustFreq), sin
 * ruido caro. Fusion: empuje continuo al buffer elastico: el material
 * con recovery alto forma equilibrio visible (sag), y al cortar el
 * viento VUELVE solo. Determinista: la fase viene del tiempo acumulado
 * por Tick (misma secuencia de dt = mismo viento).
 * dir se normaliza; strength = unidades/segundo; dir NULL o strength
 * 0 = calma. */
void     RLDF_SetWind(const float dir[3], float strength, float gustFreq);


/* ---- entrada de deformacion ---------------------------------------- */
/* Impacto: punto de contacto, fuerza (unidades arbitrarias), radio de
 * falloff. Los vertices a distancia d <= radius se hunden a lo largo de
 * dir con kernel 1-(d/radius)^2, escalado por stiffness. */
void     RLDF_Impact(int meshId, const float point[3], const float dir[3],
                     float strength, float radius);

/* Deformacion estilizada (sin impacto): aplastar a lo largo de axis
 * factor<1 estira los otros dos ejes (volumen aprox constante). */
void     RLDF_Squash(int meshId, int axis, float factor);

/* ---- operadores estilizados (doblar / torcer / colmear) ------------- */
/* Epoca (demoscene, warp de espacio en tiempo real): bend/twist/wave
 * son FUNCIONES del espacio, baratas y estables, aplicadas sobre el
 * vertice. Moderno (deformers de DCC como Maya bend/twist): la misma
 * matematica, parametrizada y apilable sobre el material. Fusion: el
 * operador RE-COCHE pos desde base (es una transform de autor, se pone
 * ANTES de golpear); amp = 0 SIEMPRE deja la malla identidad.
 *   BEND : curvatura circular alrededor del eje (amp = rad/unidad,
 *          radio = 1/amp; amp->0 = recto), en el plano (a+1)%3.
 *   TWIST: giro proporcional a la coordenada del eje (rad/unidad).
 *   WAVE : onda viajera: desplaza el eje (a+1)%3 con
 *          amp*sin(coord*freq + phase) — bandera/vegetacion.
 * Consumidor: para onda animada, re-llama con phase nueva por frame
 * (4096 verts = ~0.1 ms). Los impactos posteriores trabajan sobre la
 * forma ya doblada. NULL = quitar el operador. */
typedef enum {
    RLDF_OP_NONE = 0, RLDF_OP_BEND, RLDF_OP_TWIST, RLDF_OP_WAVE
} RLDF_Op;

typedef struct RLDF_OpCfg {
    RLDF_Op op;
    int     axis;     /* 0=X 1=Y 2=Z (eje principal del operador) */
    float   amp;      /* rad/unidad (bend/twist) o unidades (wave) */
    float   freq;     /* rad/unidad (solo wave)                   */
    float   phase;    /* rad (solo wave)                          */
} RLDF_OpCfg;

void     RLDF_SetOperator(int meshId, const RLDF_OpCfg *cfg);

/* ---- morph targets --------------------------------------------------- */
/* Mezclar dos buffers declarados: pos = base + (target-base)*w.
 * Epoca: los morph targets de los FPS de los 90 (Quake: alias frames).
 * Moderno: el peso por mesh con re-cooking determinista (misma filosofia
 * que los operadores: transform de autor sobre base, se pone ANTES de
 * golpear; los impactos posteriores componen encima). w=0 = base
 * exacta, w=1 = target exacto. weight fuera de [0,1] se recorta.
 * NULL = quitar el target (vuelve la base). */
int      RLDF_SetMorph(int meshId, const float *target, int count);
void     RLDF_MorphWeight(int meshId, float w);

/* ---- solver PBD suave (v0.5) ------------------------------------------ */
/* Proyeccion de restricciones de distancia sobre los vecinos-K (4) de
 * cada vertice EN EL REPOSO (la topologia se construye UNA vez al
 * activar, O(n^2) de configuracion, sin malloc). Epoca: Jakobsen 2001
 * (Hitman): Verlet + relajacion Gauss-Seidel de restricciones, pocas
 * iteraciones. Moderno: PBD/XPBD (Muller 2007, Macklin 2016) — la
 * correccion de cada restriccion se reparte a mitades y se escala por
 * stiffness, orden fijo = determinista. Aqui NO integra: es una capa de
 * cohesion sobre la forma deformada (impactos/viento/operadores/morph
 * componen antes, PBD suaviza despues en el Tick). Cada Tick aplica
 * `iterations` pasadas; stiffness en [0,1] = fraccion de correccion por
 * pasada. Llamar de nuevo re-construye (y stiffness<=0 o iterations<=0
 * apaga y libera). Devuelve 0 ok, -1 id invalido.
 * RLDF_PBDConstraints devuelve el numero de restricciones vivas (-1 si
 * el id es invalido o PBD esta apagado). */
int      RLDF_SetPBD(int meshId, float stiffness, int iterations);
int      RLDF_PBDConstraints(int meshId);

/* ---- tick ---------------------------------------------------------- */
void     RLDF_Tick(float dt);      /* recuperacion elastica + damping */

/* ---- consulta ------------------------------------------------------ */
/* Buffer vivo de posiciones deformadas (count x float[3]). */
const float *RLDF_GetVertices(int meshId, int *count);
/* Desplazamiento maximo absoluto (para oracle y HUD). */
float    RLDF_MaxDisplacement(int meshId);
int      RLDF_MeshVertexCount(int meshId);

#ifdef __cplusplus
}
#endif
#endif /* RLDF_H */
