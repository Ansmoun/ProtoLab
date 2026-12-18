/* gdraw — primitivas de debug (F2 #8, catálogo §6.10).
 * Cola de líneas/AABB/OBB/esferas wireframe/texto flotante con canales
 * instantáneo y persistente, flag de profundidad como dato y presupuesto
 * de segmentos por frame. Sin raylib, sin malloc, determinista. El
 * backend consume la lista congelada (dibuja, proyecta, depth-test).
 */
#ifndef GDRAW_H
#define GDRAW_H

#include <stddef.h>
#include <stdint.h>

#define GDR_MAX_SEGS     8192  /* segmentos de línea del frame congelado */
#define GDR_MAX_TEXTOS    128  /* entradas de texto del frame */
#define GDR_MAX_PERSIST  1024  /* primitivas persistentes (pool propio) */
#define GDR_PRESUP_DEF   4096  /* techo de segmentos por frame */
#define GDR_TEXTO_MAX      64  /* bytes de cadena (truncado honesto a 63) */

typedef struct { float r, g, b, a; } GDR_Color;

typedef enum { GDR_INSTANTANEO = 0, GDR_PERSISTENTE = 1 } GDR_Canal;

typedef struct {
    float a[3], b[3];
    GDR_Color c;
    int profundidad;         /* 0 = depth-test, 1 = a través (X-ray) */
} GDR_Segmento;

typedef struct {
    float pos[3];            /* ancla 3D; la proyecta el backend */
    GDR_Color c;
    int profundidad;
    char texto[GDR_TEXTO_MAX];
} GDR_Texto;

typedef enum {
    GDR_OK = 0,
    GDR_ERR_ARGS,
    GDR_ERR_LLENO,
    GDR_ERR_ESTADO
} GDR_Result;

const char* GDR_ResultStr(GDR_Result r);

void GDR_Begin(void);
void GDR_Presupuesto(uint32_t max_segs);   /* default GDR_PRESUP_DEF */

GDR_Result GDR_Linea(const float a[3], const float b[3],
                     GDR_Color c, int profundidad, GDR_Canal canal);
GDR_Result GDR_AABB(const float min[3], const float max[3],
                    GDR_Color c, int profundidad, GDR_Canal canal);
GDR_Result GDR_OBB(const float centro[3], const float mitad[3],
                   const float ejes[9],    /* filas = ejes locales */
                   GDR_Color c, int profundidad, GDR_Canal canal);
GDR_Result GDR_Esfera(const float centro[3], float radio,
                      GDR_Color c, int profundidad, GDR_Canal canal);
GDR_Result GDR_TextoFlotante(const float pos[3], const char* txt,
                     GDR_Color c, int profundidad, GDR_Canal canal);

GDR_Result GDR_ClearPersistente(void);
GDR_Result GDR_End(void);    /* congela el frame (persistente+instantáneo) */

/* consultas del frame congelado, hasta el próximo Begin */
uint32_t   GDR_SegmentosCount(void);
GDR_Result GDR_SegmentoAt(uint32_t i, GDR_Segmento* out);
uint32_t   GDR_TextosCount(void);
GDR_Result GDR_TextoAt(uint32_t i, GDR_Texto* out);
uint32_t   GDR_Descartes(void);   /* primitivas rechazadas por presupuesto */
uint32_t   GDR_SegsUsados(void);

void GDR_Init(void);
void GDR_Shutdown(void);

#endif /* GDRAW_H */
