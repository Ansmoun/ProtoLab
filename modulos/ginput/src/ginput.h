/* ginput — ProtoLab módulo 12: Motor de Input
 *
 * Capa de señales entre el hardware y el juego: señales crudas (entregadas
 * por adaptadores: raylib, stub de tests, red) -> acciones con nombre con
 * valor 0..1 (binario y analógico unificados), dead zone escalada, curvas,
 * remapeo en datos y snapshot único por frame (época: espejo de pad de SNES).
 *
 * C99 puro, sin dependencias. Diseño y fusión de los dos mundos:
 * docs/MOTOR.md. Referencia: docs/API.md.
 */
#ifndef GINPUT_H
#define GINPUT_H

#include <stdbool.h>
#include <stdint.h>

#define GINPUT_VERSION "ginput v0.1.0"
#define GIN_MAX_NAME 31 /* bytes, sin NUL */

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GIResult {
    GIN_OK = 0,
    GIN_ERR_ARG = -1,      /* argumento inválido (nombre, índice, rango) */
    GIN_ERR_FULL = -2,     /* presupuesto agotado (acciones/bindings/fuentes) */
    GIN_ERR_NOT_FOUND = -3,/* acción o fuente inexistente */
    GIN_ERR_DATA = -4,     /* buffer de bindings inválido */
    GIN_ERR_STATE = -5     /* no inicializado */
} GIResult;

typedef enum GICurve {
    GI_CURVE_LINEAR = 0,  /* x (defecto) */
    GI_CURVE_EXPO = 1,    /* x·|x|: control fino cerca del centro (volante) */
    GI_CURVE_BINARY = 2   /* analógico a digital de la era: x >= 0.5 -> 1 */
} GICurve;

typedef struct GIConfig {
    uint32_t maxActions;   /* 0 = 64 */
    uint32_t maxBindings;  /* 0 = 128 */
    uint32_t maxSources;   /* 0 = 8 */
} GIConfig;

typedef struct GIStats {
    uint32_t actions;
    uint32_t bindings;
    uint32_t sources;
    uint32_t updates;
} GIStats;

/* ------------------------------------------------------------------ */
/* Ciclo de vida                                                       */
/* ------------------------------------------------------------------ */

GIResult GI_Init(const GIConfig* cfg);
void GI_Shutdown(void);
/* UNA vez por frame: evalúa todas las acciones y congela el snapshot.
 * Consultas O(1) las veces que haga falta hasta el siguiente Update. */
void GI_Update(void);

/* ------------------------------------------------------------------ */
/* Fuentes: señales crudas (las entrega el ADAPTADOR)                  */
/* ------------------------------------------------------------------ */

int GI_AddSource(const char* nombre, uint32_t botones, uint32_t ejes);
int GI_FindSource(const char* nombre);
void GI_SetButton(int fuente, uint32_t boton, bool down);
void GI_SetAxis(int fuente, uint32_t eje, float valor); /* crudo -1..1 */
/* Dead zone ESCALADA por eje de fuente (estilo SDL): fuera de la zona el
 * valor reaparece suave. 0..0.9, defecto 0.12. */
GIResult GI_SetDeadZone(int fuente, uint32_t eje, float dz);

/* ------------------------------------------------------------------ */
/* Acciones y remapeo                                                  */
/* ------------------------------------------------------------------ */

int GI_AddAction(const char* nombre);
int GI_FindAction(const char* nombre);
/* control = índice de botón o de eje según esEje. Varios bindings por
 * acción = OR (el procesado gana el valor máximo). */
GIResult GI_Bind(int accion, int fuente, uint32_t control, bool esEje);
void GI_UnbindAll(int accion);

GIResult GI_SetCurve(int accion, GICurve curva);
GIResult GI_SetSensitivity(int accion, float s);  /* defecto 1.0 */
GIResult GI_SetInvert(int accion, bool invertir); /* ejes: valor = 1 - x */
GIResult GI_SetThreshold(int accion, float t);    /* defecto 0.5 */

/* ------------------------------------------------------------------ */
/* Consultas por nombre (cómodo) y por id (hot-path, sin búsqueda)     */
/* ------------------------------------------------------------------ */

bool GI_Down(const char* accion);
bool GI_Pressed(const char* accion);
bool GI_Released(const char* accion);
float GI_Value(const char* accion);   /* 0..1 procesado */
float GI_RawValue(const char* accion);/* antes de curva/sensibilidad */

bool GI_DownId(int accion, bool* out);
void GI_ValueId(int accion, float* out);
bool GI_PressedId(int accion, bool* out);
bool GI_ReleasedId(int accion, bool* out);

/* ------------------------------------------------------------------ */
/* Perfiles: bindings como datos (serializables, persistibles)         */
/* ------------------------------------------------------------------ */

/* Volta TODOS los bindings; devuelve bytes escritos (0 = no cabe). */
uint32_t GI_SerializeBindings(uint8_t* buf, uint32_t cap);
/* Limpia los bindings actuales y aplica los del buffer. Acción o fuente
 * ausente se salta (no aborta). */
GIResult GI_LoadBindings(const uint8_t* buf, uint32_t len);

const GIStats* GI_GetStats(void);

#ifdef __cplusplus
}
#endif

#endif /* GINPUT_H */
