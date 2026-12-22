/* rld — DEBUG DRAW (extensión P-08 de telemetry, módulo 14).
 *
 * Lista de primitivas de depuración por frame: el núcleo decide QUÉ
 * existe y CUÁNTO dura (persistencia en frames con alpha Q8); la capa
 * raylib (siguiente unidad) solo DIBUJA lo que RLD_Get devuelve.
 *
 * Determinista: cero malloc, cero relojes (la vida es un contador de
 * frames), alpha en Q8. Presupuesto fijo: si se llena, la primitiva
 * NUEVA se descarta con contador (la lista viva nunca se reordena).
 *
 * Compile-out: -DRLD_DISABLED (modo fantasma).
 */
#ifndef RLD_H
#define RLD_H

#define RLD_VERSION "rld v0.1.0 (P08-debugdraw)"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

#ifndef RLD_DISABLED

#ifndef RLD_MAX_PRIMS
#define RLD_MAX_PRIMS 1024
#endif

/* tipos de primitiva (época barata: wireframe y líneas) */
enum {
    RLD_LINE2 = 0,
    RLD_CIRCLE2 = 1,
    RLD_BOX2 = 2,      /* wire AABB 2D */
    RLD_LINE3 = 3,
    RLD_BOX3 = 4,      /* wire AABB 3D (12 aristas) */
    RLD_TYPE_COUNT = 5
};

/* paleta de época (16 colores fijos; el índice se guarda, no el RGB) */
enum {
    RLD_C_WHITE = 0, RLD_C_RED, RLD_C_GREEN, RLD_C_BLUE,
    RLD_C_YELLOW, RLD_C_MAGENTA, RLD_C_CYAN, RLD_C_ORANGE,
    RLD_C_BLACK, RLD_C_GRAY, RLD_C_LTGRAY, RLD_C_DKGRAY,
    RLD_C_LTRED, RLD_C_LTGREEN, RLD_C_LTBLUE, RLD_C_PINK
};
int RLD_ColorRGB(int color_index); /* 0xRRGGBB o -1 si índice inválido */

typedef struct {
    unsigned char type;
    unsigned char color;
    unsigned char alpha_q8;   /* 255 = opaco; decae con la persistencia */
    unsigned char pad;
    float a[3];   /* line: p0 (2D: z=0) · circle: centro · box: min */
    float b[3];   /* line: p1 · circle: radio en b[0] · box: max */
    int life;     /* frames restantes (información; el decaimiento ya se aplicó) */
} RLD_Prim;

/* --- ciclo de vida -------------------------------------------------------- */
void RLD_Init(void);            /* paleta y contadores; lista vacía */
void RLD_BeginFrame(void);      /* decae la persistencia; purga muertas */

/* --- emisión (persist = frames de vida; 0 = solo este frame) --------------- */
bool RLD_Line2(float x0, float y0, float x1, float y1, int color, int persist);
bool RLD_Circle2(float cx, float cy, float r, int color, int persist);
bool RLD_Box2(float x0, float y0, float x1, float y1, int color, int persist);
bool RLD_Line3(const float p0[3], const float p1[3], int color, int persist);
bool RLD_Box3(const float mn[3], const float mx[3], int color, int persist);

/* --- lectura para el backend ----------------------------------------------- */
int  RLD_Count(void);
bool RLD_Get(int index, RLD_Prim* out);   /* orden de emisión, estable */

/* --- observables ------------------------------------------------------------ */
int  RLD_Added(void);   /* primitivas admitidas desde Init */
int  RLD_Dropped(void); /* primitivas descartadas por presupuesto */
int  RLD_ByType(int type); /* vivas por tipo, o -1 si tipo inválido */

#else /* RLD_DISABLED */

typedef int RLD_PrimGhost;
static inline void RLD_Init(void) {}
static inline void RLD_BeginFrame(void) {}
static inline bool RLD_Line2(float a,float b,float c,float d,int e,int f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return false;}
static inline bool RLD_Circle2(float a,float b,float c,int d,int e){(void)a;(void)b;(void)c;(void)d;(void)e;return false;}
static inline bool RLD_Box2(float a,float b,float c,float d,int e,int f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return false;}
static inline bool RLD_Line3(const float a[3],const float b[3],int c,int d){(void)a;(void)b;(void)c;(void)d;return false;}
static inline bool RLD_Box3(const float a[3],const float b[3],int c,int d){(void)a;(void)b;(void)c;(void)d;return false;}
static inline int RLD_Count(void) { return 0; }
static inline bool RLD_Get(int i, void* o) { (void)i;(void)o; return false; }
static inline int RLD_Added(void) { return 0; }
static inline int RLD_Dropped(void) { return 0; }
static inline int RLD_ByType(int t) { (void)t; return -1; }
static inline int RLD_ColorRGB(int c) { (void)c; return -1; }

#endif /* RLD_DISABLED */

#ifdef __cplusplus
}
#endif
#endif /* RLD_H */
