# gpack — DISEÑO (puerta 2, contrato del módulo)

Empaquetado del juego (P-11, módulo 25). Formato GPK1/GPK2, constructor
en memoria y lector zero-copy. C99 puro, sin malloc por consulta, sin
dependencias. Este documento fija el contrato que el oráculo y el fuzz
verifican; `docs/MOTOR.md` cuenta el PORQUÉ y `docs/REFERENCIAS.md` el
DE DÓNDE.

## Formato

```
GPK1:  magic "GPK1" | u32 version=1 | u32 count | u32 dataOffset
GPK2:  magic "GPK2" | u32 version=2 | u32 count | u32 dataOffset
tabla: count × { u32 nameLen, name[nameLen] (SIN NUL),
                 u32 size, u32 dataOffset, u32 fnv1a (solo GPK2) }
datos: cada archivo alineado a 16 desde dataOffset
```

- Little-endian en disco. `dataOffset` es múltiplo de 16 y cada dato
  también (mapeable y SIMD-friendly).
- La tabla va ORDENADA por nombre: búsqueda binaria O(log n) y DOS
  builds con los mismos archivos en cualquier orden producen BYTES
  IDÉNTICOS (determinismo bit a bit, golden del oráculo).
- Nombres planos sin '/': el empaquetador aplasta `sub/x.y` → `sub_x.y`
  (hasta 255 bytes). Sin NUL en tabla: `GPK_Name` es puntero crudo y la
  comparación se acota con `GPK_NameLen`.

## API pública (contrato)

```c
/* constructor */
GPKBuilder* GPKB_New(void);
void        GPKB_Free(GPKBuilder* b);
int         GPKB_Add(GPKBuilder* b, const char* name, const void* data,
                     uint32_t size);   /* 0 ok; -1 inválido; -2 sin memoria;
                                        * -3 duplicado */
int         GPKB_Write(GPKBuilder* b, FILE* out);  /* 0 ok */
uint32_t    GPKB_TotalSize(GPKBuilder* b);  /* presupuesto exacto del
                                             * paquete sin escribirlo */

/* lector (zero-copy: los datos quedan en el buffer del HOST) */
GPKPack*    GPK_Mount(const void* buf, uint32_t size);
void        GPK_Unmount(GPKPack* p);
uint32_t    GPK_Count(const GPKPack* p);
const char* GPK_Name(const GPKPack* p, uint32_t i);      /* SIN NUL */
uint32_t    GPK_NameLen(const GPKPack* p, uint32_t i);
uint32_t    GPK_Size(const GPKPack* p, uint32_t i);
const void* GPK_Data(const GPKPack* p, uint32_t i);      /* NULL si la
                                                          * entrada cae
                                                          * fuera del buffer */
int32_t     GPK_Find(const GPKPack* p, const char* name);   /* binaria */
int32_t     GPK_FindPrefix(const GPKPack* p, const char* prefix,
                           uint32_t len);  /* primera entrada con el
                                            * prefijo; el rango se enumera
                                            * desde ahí mientras dure */

/* integridad (GPK2) */
uint32_t GPK_Version(const GPKPack* p);          /* 0 si args malos */
uint32_t GPK_Fnv1a(const void* data, uint32_t size);
uint32_t GPK_Checksum(const GPKPack* p, uint32_t i);  /* 0 si GPK1 */
int      GPK_Verify(const GPKPack* p);  /* 0 íntegro; n>0 primera entrada
                                         * corrupta (índice+1); -1 args;
                                         * 0 si GPK1 (sin checksums) */

/* errores */
const char* GPK_StrError(int code);
```

## Estructuras y límites

- `GPKBuilder`: array dinámico de entradas (datos copiados AL añadir);
  es la ÚNICA estructura que crece y su malloc es del host en tiempo de
  construcción, jamás en consulta.
- `GPKPack`: UNA asignación en `GPK_Mount` (cabecera en RAM: count y
  offsets leídos); consultas O(1)/O(log n) sin tocar memoria nueva.
- Máximos: nombre 255 bytes; tamaño de entrada y paquete: u32 (4 GB).
- `GPK_Mount` rechaza: NULL, buffer corto, magic inválido, versión no
  ∈ {1,2}, tabla truncada.

## Errores como valores

`GPKB_Add` → 0 / -1 (inválido: NULL, vacío, '/', >255) / -2 (sin
memoria) / -3 (duplicado). Montaje → NULL + sin efectos. `GPK_Verify`
→ 0/n>0/-1. `GPK_StrError` traduce. Jamás `exit()` ni assert.

## Determinismo (contrato de la casa)

- El builder escribe la tabla ordenada por nombre: el ORDEN DE ADD no
  afecta los bytes (verificado ×2 con orden distinto).
- FNV-1a 32 (offset 2166136261, primo 16777619) — la misma función
  almacena el checksum y la expone el host.
- Cero reloj, cero rand, cero direcciones de memoria en el formato.

## Presupuesto (verificado con límite duro en el oráculo)

- Camino caliente `GPK_Mount` + `GPK_Find` + `GPK_Unmount` ≤ 0.05 ms con
  512 entradas (medido 2026-12-18: 0.0015 ms nativo — el mount precalcula
  el índice de offsets y toda consulta es O(1)).
- Carga `GPK_Mount` + `GPK_Verify` ≤ 0.20 ms con 512 entradas (medido
  2026-12-18: 0.028 ms nativo, 0.094 bajo ASan — Verify recalcula el
  FNV-1a de todos los datos, ~0.9 ns/byte).
- HALLAZGO F0 (regresión de rendimiento cazada por el presupuesto):
  antes del índice precalculado, `entry_at` caminaba la tabla completa
  por consulta — Verify con 512 entradas costaba 1.14 ms (O(n²)). El
  límite duro del oráculo lo vigila desde el fix.
- Cero malloc por consulta tras el mount (por diseño, no por medición).

## Verificación (puerta 4)

- Oráculo gtest (`../../../test/gpack/test_gpack.c`): checks exactos de formato,
  orden, alineación, integridad, prefijos y defensiva + golden byte a
  byte del paquete de muestra en disco.
- Fuzz gtest (`../../../test/gpack/fuzz_gpack.c`): ≥10k operaciones LCG (add con
  nombres/contenidos derivados del LCG, duplicados, inválidos, rebuild
  + mount + verificación íntegra por entrada, búsqueda por nombre y
  prefijo, invariante de orden estricto de la tabla) + golden del
  estado final de contadores + presupuesto con `GT_Budget`.
- End-to-end (`../../../test/gpack/test_export.c`): export real ×2 byte a byte,
  carga, verificación por entrada contra el árbol original, arranque.
- ASan+UBSan limpio en todo (`make asan`).

## Qué NO hace gpack

No lee archivos del disco (el host alimenta buffers y FILE*), no
comprime ni cifra, no remapea rutas ni monta directorios virtuales, no
monta múltiples paquetes ni resuelve prioridades (eso es gassets), no
incrusta el paquete en el ejecutable (pegar el .gpk al binario es
política de gexport/gbuild).
