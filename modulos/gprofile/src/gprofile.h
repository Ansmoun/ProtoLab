/* gprofile.h v0.1.0 — profiler de zonas jerárquicas (ficha catálogo §6.10 #7)
 * Mínimo: zonas jerárquicas con presupuesto, top-10, overlay.
 * Contrato completo: docs/DISENO.md (leer ANTES de usar).
 * C99, cero malloc, un hilo, errores como valores. */
#ifndef GPROFILE_H
#define GPROFILE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GFP_MAX_ZONAS      64
#define GFP_MAX_PROFUNDA   32
#define GFP_NOMBRE_MAX     32

typedef struct GFPZoneStats {
    const char* nombre;            /* nombre internado (válido hasta Reset) */
    unsigned    llamadas;
    unsigned long long total_ns;   /* inclusivo acumulado del frame */
    unsigned long long self_ns;    /* total - hijos directos */
    unsigned long long max_ns;     /* peor inclusivo de una llamada */
} GFPZoneStats;

/* Códigos de error (errores como valores: jamás UB ni abort) */
#define GFP_OK          0
#define GFP_ERR_INIT   (-1)   /* sin Init (o doble Init) */
#define GFP_ERR_NULL   (-2)   /* argumento NULL */
#define GFP_ERR_LLENO  (-3)   /* tabla de zonas o pila llena */
#define GFP_ERR_VACIA  (-4)   /* pila vacía (End sin Begin, FrameEnd con zona abierta) */
#define GFP_ERR_FRAME  (-5)   /* Begin fuera de frame / FrameBegin con pila no vacía */

int  GFP_Init(void);
int  GFP_Begin(const char* nombre);   /* abre zona; LIFO con GFP_End */
int  GFP_End(void);                   /* cierra la zona más reciente */
int  GFP_FrameBegin(void);            /* exige pila vacía */
int  GFP_FrameEnd(void);              /* calcula self, avanza contador de frames */
int  GFP_ZonaId(const char* nombre);  /* id estable del nombre internado; <0 si no existe */
const GFPZoneStats* GFP_ZoneStats(int id); /* NULL si id inválido o sin datos del frame */
int  GFP_Top(GFPZoneStats* out, int max);  /* DESC por self_ns, ASC por nombre en empate; devuelve n */
long GFP_Report(char* buf, size_t cap);    /* overlay determinista; >=0 escritos, -1 si cap insuficiente */
void GFP_Reset(void);                      /* borra zonas, pila, frames y reloj custom */
void GFP_SetClock(unsigned long long (*fn)(void*), void* ud); /* NULL = reloj de plataforma */
int  GFP_Profundo(void);                   /* profundidad actual de la pila */
unsigned GFP_Frames(void);                 /* frames cerrados desde Init/Reset */

#ifdef __cplusplus
}
#endif
#endif /* GPROFILE_H */
