/* gsave — ProtoLab módulo 13: Guardado de datos
 *
 * Contenedor con garantías: atómico (tmp+fsync+rename), integro (CRC32 de
 * archivo completo + espejo .bak estilo memory card PSX), versionado (cadena
 * de migraciones declarativa). Un contenedor, dos usos: clave-valor tipado
 * (config y datos globales) y bloques binarios opacos con versión (partidas,
 * economía, campeonatos).
 *
 * C99 puro, sin raylib ni dependencias. Presupuestos fijos (pool de entradas
 * + arena bump), cero asignaciones ocultas por clave. Fusion de mundos y
 * decisiones: docs/ENGINE.md. Referencia: docs/API.md.
 */
#ifndef GSAVE_H
#define GSAVE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GSAVE_VERSION "gsave v0.1.0"
#define GSV_MAX_NAME 31  /* bytes, sin NUL */

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------ */
/* Resultados                                                          */
/* ------------------------------------------------------------------ */

typedef enum GSvResult {
    GSV_OK = 0,
    GSV_ERR_IO = -1,         /* el disco falló (abrir/escribir/reemplazar) */
    GSV_ERR_CORRUPT = -2,    /* magic, CRC o límites inválidos */
    GSV_ERR_FULL = -3,       /* presupuesto: maxBlocks o maxBytes agotados */
    GSV_ERR_NOT_FOUND = -4,  /* clave/bloque inexistente */
    GSV_ERR_NO_ARCHIVE = -5, /* primera partida: el archivo aún no existe */
    GSV_ERR_ARG = -6,        /* argumento inválido */
    GSV_ERR_RANGE = -7       /* lectura fuera de límites (migradores) */
} GSvResult;

typedef enum GSvCompress {
    GSV_COMPRESS_NONE = 0,   /* tal cual: bytes vivos a disco */
    GSV_COMPRESS_RLE = 1     /* RLE adaptativo por entrada: solo si gana bytes
                              * (la era comprimía así sus saves: barato y
                              * predecible, O(bytes), sin bufetes de memoria) */
} GSvCompress;

typedef enum GSvIntegrity {
    GSV_INTEGRITY_NONE = 0,  /* sin CRC: velocidad máxima, sin garantías */
    GSV_INTEGRITY_CRC32 = 1, /* CRC32 de archivo completo en la cabecera */
    GSV_INTEGRITY_MIRROR = 2 /* CRC32 + copia .bak + recuperación automática */
} GSvIntegrity;

typedef enum GSvKind {
    GSV_KIND_NONE = 0,
    GSV_KIND_BLOCK = 1,
    GSV_KIND_BOOL = 2,
    GSV_KIND_I64 = 3,
    GSV_KIND_F64 = 4,
    GSV_KIND_STR = 5,
    GSV_KIND_BYTES = 6
} GSvKind;

/* ------------------------------------------------------------------ */
/* Ciclo de vida                                                       */
/* ------------------------------------------------------------------ */

typedef struct GSvConfig {
    const char* path;        /* NULL = "gsave.bin" */
    GSvIntegrity integrity;  /* defecto GSV_INTEGRITY_MIRROR */
    uint32_t maxBlocks;      /* 0 = 64 */
    uint32_t maxBytes;       /* 0 = 256 KB de arena de datos */
    uint32_t autosaveMs;     /* 0 = autosave desactivado */
    uint32_t syncWrites;     /* 0 = fsync en cada commit (defecto, durabilidad
                              * máxima); 1 = sin fsync (rápido, la ventana de
                              * caché del disco queda expuesta al corte) */
    uint32_t compress;       /* GSvCompress: 0 = NONE (defecto); 1 = RLE
                              * adaptativo por entrada, solo si gana bytes */
} GSvConfig;

GSvResult GSv_Init(const GSvConfig* cfg);
void GSv_Shutdown(void);

/* Autosave por presupuesto: solo escribe si hay cambios y pasó el
 * intervalo. Con flag limpio o autosave en 0: coste cero. true = commitó. */
bool GSv_Tick(float deltaSeconds);

/* ------------------------------------------------------------------ */
/* Clave-valor tipado                                                  */
/* ------------------------------------------------------------------ */

GSvResult GSv_SetInt(const char* key, int64_t v);
int64_t GSv_GetInt(const char* key, int64_t defecto);
GSvResult GSv_SetFloat(const char* key, double v);
double GSv_GetFloat(const char* key, double defecto);
GSvResult GSv_SetBool(const char* key, bool v);
bool GSv_GetBool(const char* key, bool defecto);
GSvResult GSv_SetString(const char* key, const char* v);
const char* GSv_GetString(const char* key, const char* defecto);
GSvResult GSv_SetBytes(const char* key, const void* data, uint32_t len);
/* Copia hasta cap bytes; devuelve cuántos copió (0 = ausente o no cabe). */
uint32_t GSv_GetBytes(const char* key, void* buf, uint32_t cap);
bool GSv_HasKey(const char* key);
GSvKind GSv_GetKind(const char* key);
void GSv_DeleteKey(const char* key);
int GSv_KeyCount(void);
/* Iteración de claves en ORDEN DE INSERCIÓN (volcado/diagnóstico):
 * index 0..GSv_KeyCount()-1; NULL fuera de rango o sin módulo iniciado.
 * El puntero apunta al nombre interno: válido hasta la siguiente
 * operación que modifique el contenedor. */
const char* GSv_KeyAt(int index);

/* ------------------------------------------------------------------ */
/* Bloques binarios versionados                                        */
/* ------------------------------------------------------------------ */

GSvResult GSv_PutBlock(const char* name, uint16_t version, const void* data,
                       uint32_t len);
/* NULL si no existe; version/len pueden ser NULL. */
const void* GSv_GetBlock(const char* name, uint16_t* version, uint32_t* len);

/* ------------------------------------------------------------------ */
/* Migraciones: cadena declarativa vN -> vN+1 aplicada al cargar       */
/* ------------------------------------------------------------------ */

typedef struct GSvWriter GSvWriter;

/* Lector de bytes acotado: todo acceso verifica límites. Los migradores
 * lo reciben del motor; también puede construirse sobre un buffer propio. */
typedef struct GSvReader {
    const uint8_t* data;
    uint32_t len;
    uint32_t pos;
} GSvReader;

typedef GSvResult (*GSvMigrator)(GSvReader* in, GSvWriter* out);

GSvResult GSv_RegisterMigration(const char* name, uint16_t desdeVersion,
                                GSvMigrator fn);

/* Lectura acotada para migradores: toda lectura verifica límites. */
GSvResult GSv_ReadU8(GSvReader* r, uint8_t* out);
GSvResult GSv_ReadU16(GSvReader* r, uint16_t* out);
GSvResult GSv_ReadU32(GSvReader* r, uint32_t* out);
GSvResult GSv_ReadU64(GSvReader* r, uint64_t* out);
GSvResult GSv_ReadF64(GSvReader* r, double* out);
GSvResult GSv_ReadStr(GSvReader* r, char* buf, uint32_t cap);
GSvResult GSv_ReadBytes(GSvReader* r, void* buf, uint32_t len);

/* Escritura para migradores: buffer dinámico propio del migrador. */
GSvWriter* GSv_WriterCreate(void);
GSvResult GSv_WriteU8(GSvWriter* w, uint8_t v);
GSvResult GSv_WriteU16(GSvWriter* w, uint16_t v);
GSvResult GSv_WriteU32(GSvWriter* w, uint32_t v);
GSvResult GSv_WriteU64(GSvWriter* w, uint64_t v);
GSvResult GSv_WriteF64(GSvWriter* w, double v);
GSvResult GSv_WriteStr(GSvWriter* w, const char* s);
GSvResult GSv_WriteBytes(GSvWriter* w, const void* data, uint32_t len);
const uint8_t* GSv_WriterData(const GSvWriter* w, uint32_t* len);
void GSv_WriterFree(GSvWriter* w);

/* ------------------------------------------------------------------ */
/* Persistencia                                                        */
/* ------------------------------------------------------------------ */

GSvResult GSv_Load(void);
GSvResult GSv_Commit(void);
void GSv_Clear(void);
bool GSv_IsDirty(void);

/* Compactación de la arena a lo vivo EXACTO (tras borrados masivos o
 * sobreescrituras que crecen: la arena bump deja bytes muertos). O(bytes)
 * con memmove en sitio, coste medido en el oráculo. El contenido (claves,
 * valores, orden de inserción) no cambia: no marca dirty. Devuelve en
 * bytesReclamados (si no es NULL) lo recuperado. */
GSvResult GSv_Defrag(uint32_t* bytesReclamados);

/* ------------------------------------------------------------------ */
/* Estadísticas y utilidades                                           */
/* ------------------------------------------------------------------ */

typedef struct GSvStats {
    uint32_t blocks;
    uint32_t bytes;
    uint32_t arenaCap;
    uint32_t saves;
    uint32_t loads;
    uint32_t recoveries;
    uint32_t migrations;
} GSvStats;

const GSvStats* GSv_GetStats(void);

/* CRC32 IEEE 0xEDB88320 expuesto: el oráculo y los consumidores pueden
 * verificar integridad sin reimplementarlo. */
uint32_t GSv_Crc32(const void* data, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* GSAVE_H */
