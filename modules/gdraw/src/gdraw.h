/* gdraw.h — ProtoLab módulo nuevo F2 #8 (catálogo §6.10): debug draw.
 *
 * Cola de primitivas de depuración por frame con presupuesto de la
 * casa (§5/F2: 0.3 ms): líneas, AABB, OBB, esferas wireframe y texto
 * flotante como PRIMITIVAS CANÓNICAS (la expansión a segmentos es del
 * consumidor: una esfera = 1 prim, no 192 líneas). Presupuesto POR
 * FRAME (T7): BeginFrame limpia las instantáneas y las stats de frame;
 * las PERSISTENTES (techo de la ficha) sobreviven con id estable hasta
 * GDR_Borra. C99 puro, cero malloc tras Init, determinista. Diseño:
 * docs/DESIGN.md.
 */
#ifndef GDRAW_H
#define GDRAW_H

#include <stdint.h>

#define GDRAW_VERSION "gdraw v0.1.0"

#ifdef __cplusplus
extern "C" {
#endif

#define GDR_MAX_PRIMS 4096  /* techo fijo del pool (inst + persistentes) */
#define GDR_MAX_TEXT  32    /* chars del string inline (con NUL) */
#define GDR_MAX_SIDES 64    /* segmentos máx. por círculo de esfera */

typedef enum GDRResult {
    GDR_OK = 0,
    GDR_ERR_ARG  = -1,  /* argumento inválido (validación honesta) */
    GDR_ERR_FULL = -2   /* pool de prims lleno */
} GDRResult;

typedef enum GDRType {
    GDR_T_LINE = 0,
    GDR_T_AABB  = 1,
    GDR_T_OBB   = 2,
    GDR_T_SPHERE = 3,
    GDR_T_TEXT = 4
} GDRType;

typedef struct GDRPrim {
    int      type;         /* GDRType */
    uint8_t  persistent;  /* techo: 1 sobrevive a BeginFrame */
    uint8_t  depthTest;    /* documento para el consumidor; 0 por defecto */
    uint8_t  r, g, b;      /* color 0..255 */
    uint8_t  resv;         /* reservado, 0 */
    float    a[3];         /* línea: extremo A; AABB: min; OBB/ESFERA/TEXTO: posición */
    float    b2[3];        /* línea: extremo B; AABB: max; OBB: half extents;
                            ESFERA: (radio,0,0) */
    float    axes[9];      /* OBB: 3 ejes unitarios fila-major; resto 0 */
    float    radius;        /* esfera */
    int      segments;    /* esfera: lados por círculo (3..GDR_MAX_LADOS) */
    char     texto[GDR_MAX_TEXT]; /* TEXTO: string NUL-terminado; resto 0 */
    uint32_t id;           /* persistente: id estable para GDR_Borra;
                            instantánea: 0 */
} GDRPrim;

typedef struct GDRStats {  /* frame: BeginFrame reinicia; totales NO (H2) */
    uint32_t transient; /* prims instantáneas vivas ahora */
    uint32_t persistent; /* prims persistentes vivas ahora */
    uint32_t lines;       /* líneas añadidas este frame */
    uint32_t boxes;        /* AABB + OBB añadidas este frame */
    uint32_t spheres;      /* esferas añadidas este frame */
    uint32_t texts;       /* textos añadidos este frame */
    uint32_t dropped;      /* rechazadas por pool lleno (frame) */
    uint64_t addedTotal;   /* acumulado de vida del módulo (fuera de goldens) */
    uint64_t droppedTotal; /* acumulado de vida del módulo (fuera de goldens) */
} GDRStats;

/* Vida del módulo */
int  GDR_Init(void);                       /* 0 ok */
void GDR_Shutdown(void);

/* Frame (contrato T7): limpia instantáneas y stats de frame */
int  GDR_BeginFrame(void);                 /* 0 ok */

/* Encolado instantáneo (muere en BeginFrame): id de prim o error */
int  GDR_Line(float ax, float ay, float az, float bx, float by, float bz,
               int r, int g, int b);
int  GDR_AABB(float minx, float miny, float minz,
              float maxx, float maxy, float maxz, int r, int g, int b);
int  GDR_OBB(float x, float y, float z, float hx, float hy, float hz,
             const float axes[9], int r, int g, int b);
int  GDR_Sphere(float x, float y, float z, float radius, int segments,
                int r, int g, int b);
int  GDR_Text(float x, float y, float z, const char *txt, int r, int g, int b);

/* Techo: persistente vs instantáneo — mismas formas, sobreviven al
 * BeginFrame; devuelven id estable (> 0) para GDR_Borra */
int  GDR_LineP(float ax, float ay, float az, float bx, float by, float bz,
                int r, int g, int b);
int  GDR_AABBP(float minx, float miny, float minz,
               float maxx, float maxy, float maxz, int r, int g, int b);
int  GDR_OBBP(float x, float y, float z, float hx, float hy, float hz,
              const float axes[9], int r, int g, int b);
int  GDR_SphereP(float x, float y, float z, float radius, int segments,
                 int r, int g, int b);
int  GDR_TextP(float x, float y, float z, const char *txt, int r, int g, int b);

int  GDR_Remove(uint32_t id);    /* 0 ok; -1 ARG si id no existe */
int  GDR_Count(void);           /* prims vivas: persistentes + instantáneas */
int  GDR_GetPrim(int i, GDRPrim *out); /* persistentes primero (orden de
                                          alta), luego instantáneas;
                                          0 ok; -1 ARG */
const GDRStats *GDR_Stats(void);
const char *GDR_GetError(void);

#ifdef __cplusplus
}
#endif

#endif /* GDRAW_H */
