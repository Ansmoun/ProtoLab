/* gassets — ProtoLab módulo 28: Pipeline de recursos (P-02 v0.1)
 *
 * El estado puro del pipeline: ids estables internados por nombre,
 * versiones por publish, manifiesto EXPLÍCITO de dependencias con
 * propagación sucia transitiva (en orden de índice, determinista) y
 * máquina de recarga con consumo en orden determinista. El HOST detecta
 * el cambio (mtime, GPK, red) y llama publish: aquí solo estado.
 * C99 puro, cero malloc tras Init, cero reloj del sistema.
 * Diseño: docs/MOTOR.md.
 */
#ifndef GASSETS_H
#define GASSETS_H

#include <stdbool.h>
#include <stdint.h>

#define GASSETS_VERSION "gassets v0.1.0"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GAResult {
    GA_OK = 0,
    GA_ERR_ARG = -1,       /* argumento inválido (nombre vacío, etc.) */
    GA_ERR_FULL = -2,      /* techo de assets o de aristas agotado */
    GA_ERR_NOT_FOUND = -3  /* id inexistente */
} GAResult;

typedef struct GAConfig {
    uint32_t maxAssets;    /* 0 = 1024 */
    uint32_t maxDeps;      /* 0 = 4096 aristas de dependencia */
} GAConfig;

typedef struct GAStats {
    uint32_t  assets;        /* registrados ahora */
    uint64_t  publishes;     /* publicaciones totales */
    uint64_t  reloadedTotal; /* consumos de recarga totales */
    uint32_t  dirtyNow;      /* sucios pendientes de consumir ahora */
    uint32_t  depEdges;      /* aristas de dependencia ahora */
} GAStats;

typedef void (*GAReloadFn)(int id, uint32_t newVersion, void *user);

/* Vida */
int  GA_Init(const GAConfig *cfg);
void GA_Shutdown(void);

/* Registro e ids estables (FNV-1a del nombre → id corto; el nombre vive en tabla plana) */
int         GA_Id(const char *name);       /* registra si no existe; id >= 0 */
int         GA_Find(const char *name);     /* -1 si no existe (NO registra) */
const char *GA_Name(int id);

/* Contenido: el HOST publica bytes nuevos (copia interna en arena); sube versión. */
int         GA_Publish(int id, const void *bytes, uint32_t size); /* size 0 = vacío */
const void *GA_Bytes(int id, uint32_t *sizeOut);
uint32_t    GA_Version(int id);

/* Manifiesto: dependiente depende de causa. Ciclos = GA_ERR_ARG (check O(prof)). */
int GA_Depend(int dependiente, int causa);

/* Recarga: suciedad transitiva y consumo en ORDEN DE ID (determinista). */
int  GA_IsDirty(int id);
int  GA_DrainReloads(GAReloadFn fn, void *user); /* consume todos los sucios en orden */
uint32_t GA_Reloads(int id);                     /* recargas consumidas del asset */

const GAStats *GA_Stats(void);
const char *GA_GetError(void);

#ifdef __cplusplus
}
#endif

#endif /* GASSETS_H */
