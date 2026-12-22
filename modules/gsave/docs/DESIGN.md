# gsave — DISEÑO (puerta 2, testamento v1.0)

Contrato verificable del módulo. El PORQUÉ vive en `docs/ENGINE.md`; la
fuente de verdad de la API es `src/gsave.h`. Este documento se escribió
ANTES de la unidad de verificación F0 (migración del oráculo y del fuzz
a gtest).

## API pública (headers finales — `src/gsave.h`)

- Vida: `GSv_Init(const GSvConfig*) → GSV_OK | error`, `GSv_Shutdown()`,
  `GSv_Tick(deltaSeconds) → bool` (autosave por presupuesto: true =
  commitó; flag limpio o autosave 0 = coste cero).
- Clave-valor tipado: `SetInt/Float/Bool/String/Bytes`, getters con
  defecto honesto (tipo equivocado → defecto), `GetBytes(key, buf, cap)
  → copiados (0 = ausente o no cabe)`, `HasKey`, `GetKind`, `DeleteKey`,
  `KeyCount`, `KeyAt(index)` (ORDEN DE INSERCIÓN; NULL fuera de rango).
- Bloques versionados: `GSv_PutBlock(name, version, data, len)`,
  `GSv_GetBlock(name, &version, &len)`.
- Migraciones: `GSv_RegisterMigration(name, desdeVersion, migrator)`
  (cadena aplicada al cargar, determinista).
- Persistencia: `GSv_Commit()`, `GSv_Load()`, `GSv_IsDirty()`,
  `GSv_Clear()`.
- Streams (para migradores): `GSv_WriterCreate/Data/Free`,
  `GSv_Write{U8,U16,U32,U64,F64,Str,Bytes}`, `GSv_Read*` acotado (leer
  pasado el final = error limpio, no crasheo).
- Utilidades: `GSv_Crc32(buf, len)`, `GSv_Defrag(&reclamados)`,
  `GSv_GetStats()` (saves, recoveries, migrations, bytes).
- Tipos: `GSvConfig{path, integrity (CRC32|MIRROR), maxBlocks (0=64),
  maxBytes (0=256KB), autosaveMs, syncWrites, compress (NONE|RLE)}`,
  `GSvResult`, `GSvKind` (NONE/BOOL/I64/F64/STR/BYTES).

## Estructuras de datos

- Tabla de entradas (arena estática, `maxBlocks`): clave copiada ≤ 63,
  kind, versión (bloques), orden de inserción estable, ventana a la
  arena (offset+len). Borrar marca muerto (la iteración salta).
- Arena de bytes (`maxBytes`) bump-allocator: reasignar un valor deja
  el bloque viejo muerto; `GSv_Defrag` compacta a lo vivo EXACTO en
  orden de inserción con coste O(bytes) y reporta `reclamados` (no
  toca el flag dirty).
- Cero malloc tras Init; errores como valores; sin reloj del sistema.

## Máquina de estados de la persistencia

1. `GSv_Init`: abre/crea el contenedor en memoria (no toca disco).
2. `GSv_Load`: lee el archivo; verifica CRC/formato ANTES de presentar
   datos; en modo MIRROR, principal corrupto → espejo (recoveries++,
   principal reparado); ambos corruptos → `GSV_ERR_CORRUPT` con
   contenedor vacío. Migraciones en cadena al cargar (migrations++).
3. Mutaciones marcan dirty; `GSv_Commit`: archivo temporal + rename
   atómico (espejo rotado en modo MIRROR); el formato (cabecera 20
   bytes + entradas con prefijo de longitud) es byte-exacto y lo
   congela el golden CRC.
4. `GSv_Tick(dt)`: autosave solo si dirty y dt acumulado ≥ autosaveMs.

## Códigos de error

`GSV_OK=0`, `GSV_ERR_ARG` (cfg/clave inválida, clave > 63 o vacía),
`GSV_ERR_FULL` (maxBlocks/maxBytes agotados), `GSV_ERR_CORRUPT` (CRC o
formato), `GSV_ERR_NO_ARCHIVE` (primera partida, sin archivo).

## Límites

- Claves ≤ 63 chars; strings y bytes dentro de la arena declarada.
- Bloques versionados: u16 de versión, cadena de migradores por nombre.
- v1 SIN cifrado (declarado en REFERENCIAS/MOTOR); compresión RLE
  adaptativa solo si gana bytes (ruido → crudo).

## Determinismo (contrato §4.2 verificado)

- Mismo dataset + mismo código → archivo BIT A BIT idéntico: golden
  CRC32 en `../../../test/gsave/golden.h` (CONSTANTE de formato; cambio = declarado
  en STATUS.md) + golden byte a byte del archivo del fuzz en
  `../../../test/gsave/golden/`.
- Migraciones y defrag en orden de inserción; cero reloj en el formato.

## Presupuesto (puerta 5, límite duro en el oráculo)

- `GSv_Commit` del dataset del fuzz (64 claves mixtas, MIRROR, SIN
  fsync) ≤ 1.0 ms (GT_Budget; baseline previa 0.758 ms — mismo
  contrato). El commit con fsync (defecto de producción) mide I/O de
  disco del anfitrión: se reporta, no se hace contrato. El commit es
  por evento (guardar partida), no por frame: fuera del presupuesto de
  frame de §5.

## Verificación (puerta 4 de esta unidad)

- Oráculo clásico (135 checks, 13 secciones: crc32, kv roundtrip,
  persistencia, atomicidad/corrupción, espejo, migraciones v1→v3,
  presupuestos, autosave, compresión RLE, formato v1 legado, iteración
  + defrag, streams, golden determinista) MIGRADO 1:1 a gtest; las
  modalidades CLI `--golden` / `--golden-update` se conservan.
- Fuzz migrado a `GT_Fuzz` 100k iteraciones LCG (techo F0 para los 6
  módulos críticos: gmem, gsave, gpack, gphys, gscript, gnet): ops
  set (5 tipos)/delete/verificar contra sombra clave a clave, defrag
  periódico con verificación total, y al final commit→apagón→load que
  debe reproducir la sombra EXACTA + golden byte a byte del archivo.
- ASan+UBSan sobre oráculo y fuzz; `make test` = ambos en un comando.
