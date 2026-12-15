/* gui — ProtoLab módulo 4: Motor de UI (fuentes incluidas)
 *
 * Jerarquía de widgets con layout resoluble en una pasada (anclas + pivote
 * + offset relativo al padre), entrada inyectable y hit-testing puro,
 * 9-slice y atlas como matemática de rects, layout de texto con métricas
 * inyectables (medir/parte/alinea; cargar TTF es capa raylib), easing
 * barato con tweens, transiciones entre planos (camino PS2), pila de
 * recortes, canvas 3D proyectable y localización por tablas. C99 puro,
 * presupuestos fijos, cero malloc tras Init. Diseño: docs/MOTOR.md.
 */
#ifndef GUI_H
#define GUI_H

#include <stdbool.h>
#include <stdint.h>

#define GUI_VERSION "gui v0.1.0"
#define GUI_MAX_KEY 31   /* claves de widgets y de localización */

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GUIResult {
    GUI_OK = 0,
    GUI_ERR_ARG = -1,      /* argumento inválido, duplicado o padre ajeno */
    GUI_ERR_FULL = -2,     /* presupuesto agotado */
    GUI_ERR_NOT_FOUND = -3 /* widget/tween/clave inexistente */
} GUIResult;

typedef struct GUIConfig {
    uint32_t maxWidgets;  /* 0 = 256 */
    uint32_t maxTweens;   /* 0 = 64 */
    uint32_t maxClipDepth;/* 0 = 16 */
    uint32_t maxLocEntries; /* entradas de localización; 0 = 256 */
    uint32_t locArenaKB;    /* arena de cadenas de localización; 0 = 16 KB */
} GUIConfig;

typedef struct GUIRect { float x, y, w, h; } GUIRect;

typedef struct GUIVec3 { float x, y, z; } GUIVec3;

/* ------------------------------------------------------------------ */
/* Ciclo de vida                                                       */
/* ------------------------------------------------------------------ */

GUIResult GUI_Init(const GUIConfig* cfg);
void GUI_Shutdown(void);

/* ------------------------------------------------------------------ */
/* Jerarquía: anclas + offset + pivote (los padres se declaran antes)  */
/* ------------------------------------------------------------------ */

typedef struct GUIDef {
    const char* nombre;   /* única; ≤ 31 chars */
    int32_t parent;       /* id del padre o -1 = raíz (relativa al viewport) */
    float ax0, ay0;       /* ancla del borde sup-izq (fracción del padre) */
    float ax1, ay1;       /* ancla del borde inf-der */
    float ox0, oy0;       /* offset en px del borde sup-izq */
    float ox1, oy1;       /* offset en px del borde inf-der */
    float pivotX, pivotY; /* punto de referencia (0..1), para futuras capas */
} GUIDef;

int GUI_Define(const GUIDef* def);            /* id o -1 (GUI_GetError) */
int GUI_DefineAll(const GUIDef* defs, int n); /* primer id o -1 */
int GUI_Id(const char* nombre);               /* -1 si no declarado */
const char* GUI_Name(int id);
int GUI_Parent(int id);
int GUI_Count(void);
GUIRect GUI_Rect(int id);                     /* rect resuelto; {0} si mal id */
GUIResult GUI_SetVisible(int id, bool visible);
bool GUI_Visible(int id);

/* UNA pasada de padres a hijos. Raíces relativas al viewport (pantalla). */
void GUI_Resolve(float viewportW, float viewportH);

/* ------------------------------------------------------------------ */
/* Entrada inyectable + hit-testing puro (estilo inmediato por encima) */
/* ------------------------------------------------------------------ */

void GUI_Pointer(float x, float y, bool pressed);
void GUI_Tick(float dt);          /* tweens + estado de hover/click */
bool GUI_Hover(const char* nombre);   /* el puntero está encima (visible) */
bool GUI_Down(const char* nombre);    /* hover + botón apretado */
bool GUI_Clicked(const char* nombre); /* hover + click de este frame */

/* ------------------------------------------------------------------ */
/* 9-slice y atlas: pura matemática de rects                           */
/* ------------------------------------------------------------------ */

/* 9 rects destino: esquinas fijas, bordes estirados, centro estirado.
 * out debe caber 9; devuelve 9 o 0 si border inválido. */
int GUI_NineSlice(GUIRect r, float border, GUIRect out[9]);

/* UV normalizado del índice i en una rejilla cols×rows del atlas. */
GUIRect GUI_AtlasRect(int cols, int rows, int i);

/* ------------------------------------------------------------------ */
/* Fuentes: métricas inyectables (la carga real es capa raylib)        */
/* ------------------------------------------------------------------ */

typedef struct GUIFont {
    float lineHeight;   /* alto de línea en px */
    float baseline;     /* desde el top de línea */
    uint32_t first;     /* primer codepoint de la tabla (ej. 32) */
    uint32_t count;     /* glifos tabulados */
    const float* widths;/* ancho px por codepoint (first..first+count-1) */
    float defaultWidth; /* glifo sin tabla (fallback) */
} GUIFont;

void GUI_SetFont(const GUIFont* f); /* NULL = fuente por defecto monospace */

float GUI_MeasureText(const char* s, float* outHeight); /* ancho en px */

typedef struct GUILine {
    const char* start; /* puntero al inicio de la línea */
    uint32_t len;      /* longitud de la línea (sin el salto) */
    float width;       /* ancho medido */
} GUILine;

/* Parte por palabras respetando '\n' y maxW. outLines puede ser NULL para
 * solo contar. Devuelve el número de líneas (o -1 si no hay fuente). */
int GUI_WrapText(const char* s, float maxW, GUILine* outLines, int cap);

/* ------------------------------------------------------------------ */
/* Easing y tweens (barato: polinómicos y exponencial, la era no pagaba */
/* splines por botón)                                                   */
/* ------------------------------------------------------------------ */

typedef enum GUIEase {
    GUI_EASE_LINEAR = 0,
    GUI_EASE_QUAD_IN = 1,
    GUI_EASE_QUAD_OUT = 2,
    GUI_EASE_CUBIC_OUT = 3,
    GUI_EASE_EXPO_OUT = 4,
    GUI_EASE_ELASTIC_LITE = 5
} GUIEase;

float GUI_Ease(GUIEase e, float t); /* t 0..1 -> 0..1 */

int GUI_Tween(float from, float to, float durSec, GUIEase e); /* id o -1 */
float GUI_TweenValue(int tweenId);   /* valor interpolado (avanza en Tick) */
bool GUI_TweenDone(int tweenId);
GUIResult GUI_TweenKill(int tweenId);

/* ------------------------------------------------------------------ */
/* Transición entre planos (camino PS2): capas deslizándose            */
/* ------------------------------------------------------------------ */

/* Plan apilado index: durante una transición t (0..1), la capa `index`
 * (0 = delante) se desplaza y escala con perspectiva falsa. */
void GUI_PlaneTransform(int index, float t, float* outOffsetX,
                        float* outScale);

/* ------------------------------------------------------------------ */
/* Recortes: pila de rects con intersección (la capa raylib la traduce  */
/* a scissor)                                                           */
/* ------------------------------------------------------------------ */

GUIResult GUI_PushClip(GUIRect r);  /* intersecta con el clip actual */
GUIResult GUI_PopClip(void);
GUIRect GUI_ClipRect(void);         /* clip vigente (viewport si vacía) */

/* ------------------------------------------------------------------ */
/* Canvas 3D (world-space): UI sobre un objeto, sin renderizar nada     */
/* ------------------------------------------------------------------ */

typedef struct GUICanvas3D {
    GUIVec3 origin;  /* esquina sup-izq del canvas en mundo */
    GUIVec3 right;   /* vector que recorre u=1 */
    GUIVec3 up;      /* vector que recorre v=1 */
    float w, h;      /* tamaño lógico del canvas en px */
} GUICanvas3D;

GUIVec3 GUI_Canvas3DProject(const GUICanvas3D* c, float px, float py);
bool GUI_Canvas3DUnproject(const GUICanvas3D* c, GUIVec3 world, float* outPx,
                           float* outPy);

/* ------------------------------------------------------------------ */
/* Localización: tablas clave→cadena, cambio de locale en caliente      */
/* ------------------------------------------------------------------ */

GUIResult GUI_LocAdd(const char* locale, const char* clave, const char* texto);
GUIResult GUI_LocSet(const char* locale);       /* NULL = defecto */
const char* GUI_Loc(const char* clave);         /* fallback al defecto */
uint32_t GUI_LocMissing(void);                  /* faltantes en el último tick
                                                   de consulta */

GUIResult GUI_GetError(void);

typedef struct GUIStats {
    uint32_t widgets;
    uint32_t tweens;
    uint32_t resolves;
    uint32_t locales;
    uint32_t entries;
} GUIStats;
const GUIStats* GUI_GetStats(void);

#ifdef __cplusplus
}
#endif

#endif /* GUI_H */
