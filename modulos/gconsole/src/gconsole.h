/* gconsole.h — ProtoLab módulo nuevo F2 #9 (catálogo §6.10): consola.
 *
 * Consola de desarrollador: buffer de entrada con presupuesto fijo,
 * drenaje línea a línea POR FRAME (T7) y DESPACHADOR ÚNICO en orden
 * fijo (id Tech T1): comando registrado → cvar de gconf → desconocido
 * contado. gconf es la AUTORIDAD de cvars: gconsole despacha y nunca
 * duplica estado. 8 comandos base integrados (echo/help/list/get/set/
 * reset/clear/stats). C99 puro, cero malloc tras Init, determinista
 * byte a byte (transcripción función pura de la entrada). Diseño:
 * docs/DISENO.md. Techo (otra unidad): autocompletado, historial.
 */
#ifndef GCONSOLE_H
#define GCONSOLE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GCON_VERSION "gconsole v0.1.0"

#define GCON_BUF      8192  /* bytes del buffer de entrada (fijo) */
#define GCON_SALIDA  16384  /* bytes del buffer de salida (fijo, anillo) */
#define GCON_MAX_ARGS    8  /* tokens por línea (comando + 7) */
#define GCON_MAX_CMD    32  /* comandos registrados (8 base + 24 juego) */
#define GCON_LINEA      512 /* longitud máx de línea ejecutable */
#define GCON_TOK        64  /* longitud máx de token (con NUL) */

typedef enum GCONResult {
    GCON_OK = 0,
    GCON_ERR_ARG     = -1, /* argumento inválido (NULL, vacío, largo) */
    GCON_ERR_STATE   = -2, /* sin Init / Ejecuta anidada / Init doble */
    GCON_ERR_FULL    = -3, /* entrada o salida sin sitio (lo demás queda) */
    GCON_ERR_UNKNOWN = -4  /* línea: ni comando ni cvar (la línea CONTINÚA) */
} GCONResult;

typedef void (*GCONCmdFn)(int argc, char *argv[]); /* argv[0] = comando */

/* Vida del módulo */
int  GCON_Init(void);                 /* 0 ok; doble = ERR_STATE */
void GCON_Shutdown(void);

/* ENTRADA: encola texto (con o sin '\n'; una línea incompleta espera
 * el resto). Presupuesto POR FRAME: lo que no cabe NO se descarta
 * silenciosamente — queda fuera y se cuenta en stats.descartados. */
int  GCON_Escribe(const char *texto);

/* DRENA: ejecuta cada línea completa contra el despachador. Devuelve
 * líneas ejecutadas (>= 0) o error (< 0). Una línea desconocida se
 * cuenta y CONTINÚA (el drenaje jamás aborta por contenido). */
int  GCON_Ejecuta(void);

/* Registro de comandos del juego (los 8 base viven integrados).
 * Duplicado = ERR_ARG (nunca se pisa). */
int  GCON_Comando(const char *nombre, const char *desc, GCONCmdFn fn);

/* SALIDA: anillo fijo con lo escrito por echo/help/errores. Vuelca y
 * VACÍA (consumidor único por frame: gui/editor/oráculo). */
int  GCON_Salida(char *dst, int cap); /* bytes copiados (>=0) */

const char *GCON_UltimaError(void);   /* motivo del último rechazo */

typedef struct GCONStats {  /* frame: reset en Init; línea: acumulan */
    uint32_t lineasEjecutadas;
    uint32_t comandos;      /* despachadas a callback registrado */
    uint32_t cvars;         /* despachadas a gconf (set/get/reset) */
    uint32_t desconocidas;  /* ni comando ni cvar */
    uint32_t erroresArg;    /* línea mal formada / argc mal */
    uint32_t descartados;   /* entradas/bytes perdidos por FULL */
    uint64_t lineasTotal;   /* acumulado de vida (FUERA de goldens, H2) */
} GCONStats;
const GCONStats *GCON_Stats(void);

#ifdef __cplusplus
}
#endif

#endif /* GCONSOLE_H */
