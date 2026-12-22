/* gconf — ProtoLab módulo 17: Motor de Configuración
 *
 * Ajustes con schema validado: nombre, tipo, default, límites. Tres capas
 * de autoridad (default ← override del usuario ← sesión), lectura O(1) por
 * id, validación en la frontera (clamp o strict, parametrizable), reload en
 * caliente explícito con callbacks de cambio, INI plano de la era para
 * humanos y overrides binarios compactos para gsave (13).
 *
 * C99 puro. La persistencia NO es de este módulo: gsave ya da atomicidad,
 * CRC y espejo (laboratorio: no se duplica). Diseño: docs/MOTOR.md.
 */
#ifndef GCONF_H
#define GCONF_H

#include <stdbool.h>
#include <stdint.h>

#define GCONF_VERSION "gconf v0.1.0"
#define GC_MAX_NAME 31
#define GC_MAX_STR 63 /* tope del valor string (presupuesto de la era) */

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GCResult {
    GC_OK = 0,
    GC_ERR_ARG = -1,
    GC_ERR_FULL = -2,     /* presupuesto de schema agotado */
    GC_ERR_NOT_FOUND = -3,/* ajuste no declarado (el schema es la ley) */
    GC_ERR_TYPE = -4,     /* tipo equivocado en Get */
    GC_ERR_REJECT = -5    /* modo strict: valor fuera de rango/tipo */
} GCResult;

typedef enum GCType {
    GC_INT = 0,
    GC_FLOAT = 1,
    GC_BOOL = 2,
    GC_STR = 3
} GCType;

typedef enum GCMode {
    GC_MODE_CLAMP = 0,  /* fuera de rango: satura al límite (defecto) */
    GC_MODE_STRICT = 1  /* fuera de rango: rechaza con GC_ERR_REJECT */
} GCMode;

typedef struct GCConfig {
    uint32_t maxEntries;  /* 0 = 64 ajustes */
    GCMode mode;          /* defecto GC_MODE_CLAMP */
} GCConfig;

typedef void (*GCChangeFn)(const char* nombre, void* userData);

/* ------------------------------------------------------------------ */

GCResult GC_Init(const GCConfig* cfg);
void GC_Shutdown(void);

/* Schema: declarar es CREAR. Sin declaración no hay lectura. */
GCResult GC_Define(const char* nombre, GCType tipo, double defNum,
                   const char* defStr, double min, double max);

int GC_Id(const char* nombre); /* -1 si no declarado */
const char* GC_Name(int id);
GCType GC_Type(int id);

/* Autoridad de sesión (valida; aplica mode). Str copia hasta GC_MAX_STR. */
GCResult GC_SetInt(int id, int64_t v);
GCResult GC_SetFloat(int id, double v);
GCResult GC_SetBool(int id, bool v);
GCResult GC_SetStr(int id, const char* v);

/* Lectura O(1) del valor VIGENTE (override si existe, si no default). */
int64_t GC_GetInt(int id, int64_t defecto);
double GC_GetFloat(int id, double defecto);
bool GC_GetBool(int id, bool defecto);
const char* GC_GetStr(int id, const char* defecto);

bool GC_IsOverridden(int id); /* ¿lo tocó el usuario/sesión? */
GCResult GC_Reset(int id);    /* vuelve al default del schema */
void GC_ResetAll(void);

/* Hot-reload: el juego decide CUÁNDO; los callbacks corren al aplicar. */
int GC_OnChange(const char* nombre, GCChangeFn fn, void* userData);
GCResult GC_OffChange(int id);

/* TOML (capa de adopción, 2026-12-15): parser base tomlc99 (MIT, vendor/).
 * Mapea claves de primer nivel y "[seccion]" -> "seccion.clave"; tipos
 * bool/int/double/string detectados automáticamente; toda validación pasa
 * por GC_Set* (la base ajena jamás toca estado). El INI de ReloadText queda
 * intacto: TOML es una capa AÑADIDA, no un reemplazo destructivo. */
GCResult GC_ReloadTomlFile(const char* ruta);

/* INI plano de la era: parser de una pasada, tolerante, con conteo.
 * Líneas: "clave = valor". Comentarios '#' y ';'. Valor inválido o ajuste
 * no declarado se SALTA con conteo (nunca aborta el archivo entero). */
GCResult GC_ReloadText(const char* texto);
uint32_t GC_DumpText(char* buf, uint32_t cap); /* 0 = no cabe */

/* Overrides binarios compactos (solo lo no-default) para gsave (13). */
uint32_t GC_DumpOverrides(uint8_t* buf, uint32_t cap);
GCResult GC_LoadOverrides(const uint8_t* buf, uint32_t len);

typedef struct GCStats {
    uint32_t entries;
    uint32_t overridden;
    uint32_t badLines;   /* líneas saltadas en el último ReloadText */
    uint32_t unknown;    /* claves no declaradas en el último ReloadText */
    uint32_t changes;    /* notificaciones de cambio emitidas */
    uint32_t reloads;
} GCStats;
const GCStats* GC_GetStats(void);

#ifdef __cplusplus
}
#endif

#endif /* GCONF_H */
