/* glight.h — ProtoLab módulo nuevo F1 #6 (catálogo §6.10): forward 8 luces.
 *
 * Almacén estático de 8 luces concurrentes (directional/point/spot) con
 * semántica fotométrica (filament F2): direccional en lux sin
 * atenuación, point/spot en candelas con inversa del cuadrado,
 * epsilon de distancia y VENTANADO al radio (a r la contribución es
 * exactamente 0). C99 puro, cero malloc tras Init, determinista:
 * GLT_Eval es función pura del estado. Diseño: docs/DESIGN.md.
 */
#ifndef GLIGHT_H
#define GLIGHT_H

#include <stdbool.h>
#include <stdint.h>

#define GLIGHT_VERSION "glight v0.1.0"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GLTResult {
    GLT_OK = 0,
    GLT_ERR_ARG = -1,     /* argumento inválido (validación honesta) */
    GLT_ERR_FULL = -2     /* las 8 luces ocupadas */
} GLTResult;

typedef enum GLLightType {
    GLT_DIRECTIONAL = 0,  /* sol: lux, sin atenuación por distancia */
    GLT_POINT = 1,        /* candela + inversa del cuadrado + ventanado */
    GLT_SPOT = 2          /* point + cono inner/outer con falloff */
} GLLightType;

#define GLT_MAX_LIGHTS 8

typedef struct GLLight {
    int   type;               /* GLLightType */
    float x, y, z;            /* posición (point/spot) */
    float dx, dy, dz;         /* dirección unitaria (directional/spot);
                                 el módulo normaliza al validar */
    float lux;                /* iluminancia (directional), >= 0 */
    float candela;            /* intensidad (point/spot), >= 0 */
    float radius;             /* radio de influencia (point/spot), > 0 */
    float cosInner, cosOuter; /* cono spot: cosInner >= cosOuter */
    float r, g, b;            /* color (no entra en GLT_Eval: escalar) */
} GLLight;

typedef struct GLTStats {
    uint32_t live;            /* luces activas ahora */
    uint64_t addedTotal;
    uint64_t removedTotal;
    uint64_t evalsTotal;
} GLTStats;

/* Vida del módulo */
int  GLT_Init(void);                       /* 0 ok */
void GLT_Shutdown(void);

/* Almacén (ids = índices; Remove es swap-with-last y los reasigna) */
int  GLT_Add(const GLLight *l);            /* índice 0..7; -1 lleno/ARG */
int  GLT_Count(void);
const GLLight *GLT_Get(int id);            /* NULL si id malo */
int  GLT_Set(int id, const GLLight *l);    /* edición en vivo validada */
void GLT_Remove(int id);

/* Contribución pura: irradiancia (lux) de la luz id en el punto.
 * 0 si el id es malo (documentado) o el punto está fuera del radio. */
float GLT_Eval(int id, float x, float y, float z);

/* Contribución de TODAS las luces activas en orden de índice.
 * Escribe min(count, cap) y devuelve cuántas escribió. */
int  GLT_EvalAll(float x, float y, float z, float *out, int cap);

const GLTStats *GLT_Stats(void);
const char *GLT_GetError(void);

#ifdef __cplusplus
}
#endif

#endif /* GLIGHT_H */
