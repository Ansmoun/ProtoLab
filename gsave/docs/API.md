# API.md — gsave (módulo 13, Guardado de datos)

Referencia de la API pública de gsave v0.1. Cabecera única:
`src/gsave.h` (C99, sin dependencias, sin raylib). Convenciones de
naming como rlight: funciones `GSv_`, singleton global con ciclo
`Init → uso → Tick (por frame) → Shutdown`.

## Ciclo de vida

```c
GSvResult GSv_Init(const GSvConfig* cfg); // NULL = defectos
bool       GSv_Tick(float deltaSeconds);  // autosave por presupuesto
void       GSv_Shutdown(void);            // libera y resetea TODO
```

- `GSv_Init` NO carga nada del disco: carga es explícita (`GSv_Load`).
  Si el archivo no existe, `GSv_Load` devuelve `GSV_ERR_NO_ARCHIVE` y el
  contenedor queda vacío y limpio (primera partida).
- `GSv_Tick(dt)` hace autosave SOLO si hay cambios sin guardar y pasó el
  intervalo. Con el flag limpio o autosave desactivado: coste cero.
  Devuelve `true` si commitó en ese tick.

## Configuración (`GSvConfig`, todo parametrizable)

```c
typedef struct GSvConfig {
    const char*   path;          // defecto "gsave.bin"
    GSvIntegrity  integrity;     // defecto GSV_INTEGRITY_MIRROR (más seguro)
    uint32_t      maxBlocks;     // 0 = 64 entradas
    uint32_t      maxBytes;      // 0 = 256 KB de arena de datos
    uint32_t      autosaveMs;    // 0 = autosave desactivado (defecto)
    uint32_t      syncWrites;    // 0 = fsync por commit (defecto, durabilidad
                                 // máxima); 1 = sin fsync (camino rápido)
    uint32_t      compress;      // GSV_COMPRESS_NONE (defecto) o
                                 // GSV_COMPRESS_RLE (adaptativo por entrada)
} GSvConfig;
```

Niveles de integridad (`GSvIntegrity`):

| Nivel | Qué hace | Cuándo usarlo |
|---|---|---|
| `GSV_INTEGRITY_NONE` | escribe sin CRC, carga sin verificar | datos desechables, máxima velocidad |
| `GSV_INTEGRITY_CRC32` | CRC32 de archivo completo en cabecera; carga verifica | normal, coste ~4 ciclos/byte |
| `GSV_INTEGRITY_MIRROR` | CRC32 + rotación por doble renombre: la copia buena anterior vive en `path.bak` (cero copias por commit); recuperación automática al cargar, incluso si el principal falta | defecto: partidas y economía |

## Clave-valor tipado (config y datos globales)

```c
GSvResult GSv_SetInt   (const char* k, int64_t v);
int64_t   GSv_GetInt   (const char* k, int64_t defecto);
GSvResult GSv_SetFloat (const char* k, double v);
double    GSv_GetFloat (const char* k, double defecto);
GSvResult GSv_SetBool  (const char* k, bool v);
bool      GSv_GetBool  (const char* k, bool defecto);
GSvResult GSv_SetString(const char* k, const char* v);   // ≤ presupuesto
const char* GSv_GetString(const char* k, const char* defecto);
GSvResult GSv_SetBytes (const char* k, const void* d, uint32_t n);
uint32_t GSv_GetBytes (const char* k, void* buf, uint32_t cap); // 0 = no cabe/ausente
bool     GSv_HasKey   (const char* k);
GSvKind  GSv_GetKind  (const char* k);                  // GSV_KIND_NONE si no está
void     GSv_DeleteKey(const char* k);
int      GSv_KeyCount (void);
const char* GSv_KeyAt (int index);   // orden de inserción; NULL fuera de rango
```

- Getters con clave ausente o tipo equivocado devuelven el **defecto**
  (camino feliz de PlayerPrefs); `GSv_HasKey`/`GSv_GetKind` desambiguan.
- `GSv_GetBytes` copia hasta `cap` y devuelve cuántos copió (0 si la clave
  no existe o el buffer es pequeño).

## Bloques binarios versionados (datos estructurados)

```c
GSvResult   GSv_PutBlock(const char* nombre, uint16_t version,
                          const void* data, uint32_t len);
const void* GSv_GetBlock(const char* nombre, uint16_t* version, uint32_t* len);
```

- El bloque es OPACO para el contenedor: tú decides el layout de sus bytes.
- La versión viaja en el archivo; al cargar se aplican migraciones.

## Migraciones (cadena vN → vN+1 declarativa)

```c
typedef struct GSvReader GSvReader;   // de gsave.h: lectura acotada
typedef struct GSvWriter GSvWriter;   // de gsave.h: buffer que crece

typedef GSvResult (*GSvMigrator)(GSvReader* in, GSvWriter* out);

GSvResult GSv_RegisterMigration(const char* nombre, uint16_t desdeVersion,
                                GSvMigrator fn);
```

- Al cargar, si un bloque está en `desdeVersion`, se llama `fn(in, out)` y
  el bloque pasa a `desdeVersion+1`; se repite mientras haya migrador.
- Lectura/escritura del migrador: `GSv_ReadU8/U16/U32/U64/F64/Str/Bytes`
  y `GSv_WriteU8/U16/U32/U64/F64/Str/Bytes` + `GSv_WriterCreate/Data/Free`.
  Toda lectura verifica límites: un migrador no puede leer de más.
- `GSv_Crc32` está expuesto: el oráculo y los consumidores verifican
  integridad sin reimplementar el CRC32 IEEE 0xEDB88320.
- Si no hay migrador para una versión intermedia, el bloque queda tal cual
  (migrable más tarde), nunca se descarta.

## Persistencia

```c
GSvResult GSv_Load(void);    // + migraciones + recuperación del espejo
GSvResult GSv_Commit(void);  // atómica: tmp → fsync → rename (+ espejo)
void      GSv_Clear(void);   // borra todas las entradas en memoria
bool      GSv_IsDirty(void); // ¿hay cambios sin guardar?
GSvResult GSv_Defrag(uint32_t* bytesReclamados); // arena a lo vivo EXACTO
```

- `GSv_KeyAt` itera claves en ORDEN DE INSERCIÓN (volcado/diagnóstico); el
  puntero es válido hasta la siguiente operación que modifique el
  contenedor (Set/Delete/Load/Clear/Shutdown).
- `GSv_Defrag` compacta la arena en sitio (O(bytes), memmove por entrada)
  después de borrados masivos o sobreescrituras que crecen; el contenido
  (claves, valores, orden) no cambia y no marca dirty. Medido en el
  oráculo: 65 KB vivos en ~2 µs (29 ns/KB).

`GSv_Commit` en modo espejo: escribe a `path.tmp` y hace DOS renombres
atómicos (`path` -> `path.bak`, `path.tmp` -> `path`): la copia buena
anterior queda como espejo sin copiar ni un byte. `GSv_Load`: si el
principal falla (magic, CRC, truncado) o FALTA (ventana entre renombres),
intenta el espejo; si recupera, repara el principal y cuenta en
`recoveries`.

## Estadísticas (para telemetría, módulo 14)

```c
typedef struct GSvStats {
    uint32_t blocks;      // entradas vivas
    uint32_t bytes;       // bytes vivos en la arena
    uint32_t arenaCap;    // presupuesto
    uint32_t saves;       // commits desde Init
    uint32_t loads;
    uint32_t recoveries;  // cargas salvadas por el espejo
    uint32_t migrations;  // migradores aplicados
} GSvStats;
const GSvStats* GSv_GetStats(void);
```

## Compresión (`GSvCompress`)

| Modo | Qué hace | Cuándo usarlo |
|---|---|---|
| `GSV_COMPRESS_NONE` | bytes vivos a disco tal cual | defecto; datos pequeños o ya compactos |
| `GSV_COMPRESS_RLE` | RLE adaptativo POR ENTRADA: solo se guarda comprimido si gana bytes; transparente al cargar | tilemaps, tablas, datos con runs — el saves de la era |

En memoria la entrada SIEMPRE vive cruda: `GetBytes`/`GetBlock` nunca ven
compresión. Los archivos v1 (sin compresión) se siguen leyendo.

## Resultados

`GSvResult`: `GSV_OK`, `GSV_ERR_IO` (disco), `GSV_ERR_CORRUPT` (magic/CRC/
límites), `GSV_ERR_FULL` (presupuesto), `GSV_ERR_NOT_FOUND`,
`GSV_ERR_NO_ARCHIVE` (primera partida), `GSV_ERR_ARG` (argumento: nombre
vacío/≤31 bytes, datos NULL, capacidad agotada de migradores),
`GSV_ERR_RANGE` (lectura fuera de límites de un migrador).

## Receta mínima (el módulo entero cabe en esto)

```c
#include "gsave.h"

int main(void) {
    GSvConfig cfg = { .path = "partida.bin", .integrity = GSV_INTEGRITY_MIRROR };
    GSv_Init(&cfg);
    if (GSv_Load() != GSV_OK) { /* primera partida */ }

    GSv_SetInt("nivel", 7);
    GSv_SetString("jugador", "BRAVO");
    struct { uint32_t oro; uint16_t version; } progreso = { .oro = 900, .version = 2 };
    GSv_PutBlock("progreso", 2, &progreso, sizeof progreso);

    GSv_Commit();                      // atómica, con espejo
    for (;;) { GSv_Tick(GetFrameTime()); /* autosave por presupuesto */ }
    GSv_Shutdown();
}
```

## Errores comunes

- **"Los getters me dan el defecto"** — la clave no existe O el tipo no
  coincide (guardaste string, lees int). Mira con `GSv_GetKind`.
- **`GSV_ERR_FULL` en un Set** — nunca falla en silencio: los `Set*`
  devuelven `GSvResult`. Revisa el valor o mira `GSv_GetStats`.
- **`GSV_ERR_FULL` al escribir** — te pasaste de `maxBytes`/`maxBlocks`.
  Sube el presupuesto en `GSvConfig` o limpia con `GSv_Clear`/`DeleteKey`.
  Nunca es un crash: es el presupuesto de la era funcionando.
- **"No carga mi archivo" y `recoveries` sube** — el principal estaba
  corrupto (corte de luz, disco) y el espejo lo salvó. Es el camino feliz
  del modo espejo, no un error.
- **Cambias el layout de un bloque** — sube su versión y registra el
  migrador ANTES de `GSv_Load`; si no, el bloque viejo queda en su versión.
