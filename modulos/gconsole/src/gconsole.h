/* gconsole — consola de desarrollador (F2 #9, catálogo §6.10).
 * Buffer de entrada encolado que se drena línea a línea (T1),
 * despachador único: comando integrado → comando del host → cvar de
 * gconf (set/print). 8 comandos base, autocompletado strcmp asc,
 * historial y salida en anillo. Pools fijos, cero malloc, sin reloj
 * ni azar, determinista. El schema de gconf es la única fuente de
 * cvars (G5: el registro es la ley).
 */
#ifndef GCONSOLE_H
#define GCONSOLE_H

#include <stddef.h>
#include <stdint.h>

#define GCN_MAX_LINEA     128  /* bytes por línea encolada (recorte a 127) */
#define GCN_MAX_COLA       32  /* líneas encoladas pendientes */
#define GCN_MAX_SALIDA     64  /* líneas de salida (anillo) */
#define GCN_MAX_COMANDOS   32  /* comandos del host registrables */
#define GCN_MAX_HISTORIAL  16  /* anillo de historial */
#define GCN_MAX_COMPLETAR   8  /* tabla de autocompletado */
#define GCN_MAX_ARGC        8  /* tokens por línea */

typedef enum {
    GCN_OK = 0,
    GCN_ERR_ARGS,
    GCN_ERR_LLENO,
    GCN_ERR_ESTADO
} GCN_Result;

typedef void (*GCN_ComandoFn)(int argc, char* argv[], void* ud);

void GCN_Init(void);
void GCN_Shutdown(void);

/* entrada: encolar y drenar (T1: Cbuf_Execute) */
GCN_Result GCN_Enviar(const char* linea);
GCN_Result GCN_Ejecutar(void);

/* comandos del host (despachados DESPUÉS de los integrados) */
GCN_Result GCN_Registrar(const char* nombre, GCN_ComandoFn fn, void* ud);

/* salida anillo: índice 0 = la más antigua viva */
uint32_t    GCN_SalidaCount(void);
const char* GCN_SalidaAt(uint32_t i);
uint32_t    GCN_DescartesSalida(void);

/* historial anillo de líneas ejecutadas */
uint32_t    GCN_HistorialCount(void);
const char* GCN_HistorialAt(uint32_t i);

/* autocompletado: nombres con el prefijo, strcmp asc; devuelve el TOTAL
 * de matches (out recibe los primeros GCN_MAX_COMPLETAR) */
uint32_t    GCN_Autocompletar(const char* prefijo,
                              const char* out[GCN_MAX_COMPLETAR]);

/* métricas */
uint32_t GCN_Cambios(void);        /* sets de cvar exitosos */
uint32_t GCN_Desconocidos(void);   /* líneas sin comando ni cvar */
uint32_t GCN_Ejecutadas(void);     /* líneas ejecutadas totales */

const char* GCN_ResultStr(GCN_Result r);

#endif /* GCONSOLE_H */
