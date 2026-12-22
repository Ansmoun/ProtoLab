/* gassets — HOST de ficheros por mtime (v0.3): el vigía del hot-reload.
 *
 * Vigila ficheros en disco; en cada Tick consulta su mtime y, si cambió,
 * lee el contenido y lo publica en el pipeline (GA_Publish: versión++,
 * suciedad transitiva). SOLO publica si el contenido difiere del vigente
 * (un "touch" sin cambios no genera churn). El reloj y la lectura son
 * INYECTABLES (GA_HOST_SetStatFn / GA_HOST_SetReadFn): determinismo total
 * en tests y demos; por defecto usa stat()/fread() POSIX. C99, cero malloc
 * tras Init.
 */
#ifndef GASSETS_HOST_H
#define GASSETS_HOST_H

#include "gassets.h"

#define GASSETS_HOST_VERSION "gassets v0.3.0 (host)"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct GA_HOST_Config {
    uint32_t maxWatched;   /* 0 = 256 ficheros vigilados */
    uint32_t readBufCap;   /* 0 = 64 KB por lectura */
} GA_HOST_Config;

/* stat inyectado: 0 = ok (mtime en *mtimeOut), -1 = fichero ausente/indetectable */
typedef int (*GA_HOST_StatFn)(const char *path, uint64_t *mtimeOut);
/* lectura inyectada: 0 = ok (*sizeOut bytes leídos a buf), -1 = error */
typedef int (*GA_HOST_ReadFn)(const char *path, void *buf, uint32_t cap,
                              uint32_t *sizeOut);

int      GA_HOST_Init(const GA_HOST_Config *cfg);
void     GA_HOST_Shutdown(void);
void     GA_HOST_SetStatFn(GA_HOST_StatFn fn);   /* NULL = stat POSIX real */
void     GA_HOST_SetReadFn(GA_HOST_ReadFn fn);   /* NULL = fread POSIX real */

/* Registra un fichero vigilado (nombre de asset = path, id estable GA_Id).
 * NO publica: el primer Tick que lo ve presente carga la v1. */
int      GA_HOST_Watch(const char *path);

/* Un frame del vigía: por cada vigilado (en orden de registro), stat; si el
 * mtime cambió o es la primera vez, lee; publica SOLO si el contenido difiere
 * del vigente. *publishedOut (si no NULL) = publicaciones de este tick.
 * Devuelve GA_OK o GA_ERR_ARG (no iniciado) / GA_ERR_FULL (sin hueco). */
int      GA_HOST_Tick(uint32_t *publishedOut);

uint32_t GA_HOST_Watched(void);      /* vigilados registrados ahora   */
uint32_t GA_HOST_Errors(void);       /* errores de stat/lectura acumulados */

const char *GA_HOST_GetError(void);

#ifdef __cplusplus
}
#endif

#endif /* GASSETS_HOST_H */
