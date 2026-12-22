/* gassets — ProtoLab módulo 28: Pipeline de recursos (P-02 v0.1)
 *
 * El estado puro del pipeline: ids estables internados por nombre,
 * versiones por publish, manifiesto EXPLÍCITO de dependencias con
 * propagación sucia transitiva (en orden de índice, determinista) y
 * máquina de recarga con consumo en orden determinista. El HOST detecta
 * el cambio (mtime, GPK, red) y llama publish: aquí solo estado.
 * C99 puro, cero malloc tras Init, cero reloj del sistema.
 * Diseño: docs/ENGINE.md.
 */
#ifndef GASSETS_H
#define GASSETS_H

#include <stdbool.h>
#include <stdint.h>

#define GASSETS_VERSION "gassets v0.3.0"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GAResult {
    GA_OK = 0,
    GA_ERR_ARG = -1,       /* argumento inválido (nombre vacío, etc.) */
    GA_ERR_FULL = -2,      /* techo de assets o de aristas agotado */
    GA_ERR_NOT_FOUND = -3, /* id inexistente */
    GA_ERR_STALE = -4      /* F0: handle de otra generación/versión */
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
    uint32_t  handlesLive;   /* F0: refs vivas ahora */
    uint32_t  pendingNow;    /* F0: peticiones pendientes ahora */
    uint64_t  acquires;      /* F0: acumulados */
    uint64_t  releases;
    uint64_t  requests;
    uint64_t  fulfills;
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

/* Deps de un asset (aristas donde es dependiente): llena out y devuelve
 * cuántas hay (o las que caben). F0, para inspección y bundles. */
int GA_Deps(int id, int *out, uint32_t max);

/* ---------------- F0: handles con referencia contada --------------------- */

/* {id(20b) | versión(24b) | generación(20b)}; 0 = inválido. El refcount
 * es CONTRATO DE USO, no gestor de memoria: la arena no libera por
 * asset. Stale = la versión/generación del handle no es la vigente. */
typedef uint64_t GA_Handle;

GA_Handle   GA_Acquire(int id);                    /* 0 si id inexistente */
int         GA_Release(GA_Handle h);               /* refs restantes (clamp 0) */
const void *GA_HandleBytes(GA_Handle h, uint32_t *sizeOut); /* NULL + STALE si caducó */
uint32_t    GA_Refs(int id);                       /* 0 = sin interesados */

/* Código del último error (GA_OK/.../GA_ERR_STALE); complementa el
 * texto de GA_GetError para funciones que devuelven puntero. */
int GA_GetErrorCode(void);

/* ---------------- F0: bundles serializables (GAB1) ----------------------- */

/* Vuelca los assets pedidos (orden CANÓNICO id ASC, dedupe) a un buffer
 * plano: "GAB1" + versión + n + por asset {id, nombre, versión, size,
 * bytes, deps por nombre}. Devuelve bytes escritos o 0 si no cabe. */
uint32_t GA_BundleSerialize(const int *ids, uint32_t n, uint8_t *buf,
                            uint32_t cap);

/* Registra y publica TODOS los assets del bundle (ATÓMICO: si algo
 * falla no aplica nada). Deps: si la causa no está en el bundle ni
 * registrada, la arista se omite (política tolerante). Devuelve el
 * número de assets cargados o GA_ERR_*. */
int GA_BundleLoad(const uint8_t *buf, uint32_t len);

/* ---------------- F0: carga asíncrona SIN HILOS -------------------------- */

/* El núcleo no lanza hilos: el host conecta Request/Fulfill con gjob.
 * Determinista: mismo orden de Fulfill = mismas versiones. */
int  GA_Request(int id);        /* encola PENDING (FIFO de petición) */
bool GA_Pending(int id);
int  GA_Fulfill(int id, const void *bytes, uint32_t size); /* publica y desencola */
int  GA_Cancel(int id);         /* desencola sin publicar */

const GAStats *GA_Stats(void);
const char *GA_GetError(void);

#ifdef __cplusplus
}
#endif

#endif /* GASSETS_H */
