# gsave — REFERENCIAS (puerta 1, testamento v1.0)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`) + código del repo. La base
documental original (dos mundos, fusión y descartes) vive en
`docs/ENGINE.md`; este archivo la pone en el formato de la puerta 1.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gsave |
|---|---|---|
| `gsave/bravo-S3-sintesis-gsave.md` (síntesis de G44 FileAccess / G45 comprimido / G46 cifrado / G47 códecs / D34 escritura atómica / L20 estado serializable) | el contrato completo del guardado según la pila de Godot/Defold/LÖVE | SÍ las capas que el módulo ya materializa: valores con prefijo de longitud (parse sin lookahead), escritura ATÓMICA (temp + rename, el apagón a mitad de escritura nunca corrompe), espejo `.bak` con recuperación automática y contador (`recoveries`), integridad por CRC32 en el header que se verifica ANTES de servir datos (nunca media carga presentada como buena), compresión RLE transparente que se abstiene cuando no gana. NO de la ficha: cifrado con AEAD/KDF (v1 sin criptografía — decisión declarada en ENGINE.md; capa futura), descompresión perezosa por bloques con tabla (el save de la era cabe entero en RAM), Variant serializable. |
| `defold/bravo-D16-configfile.md` (INI como recurso inmutable: hash64→índice a buffer de strings, valores como ventanas del buffer, documento congelado en arrays exactos al terminar el parse) | cómo se estructura el almacenamiento clave→valor | SÍ la lección de almacenamiento: tabla de entradas + ARENA de bytes donde el valor es una ventana (los getters devuelven punteros dentro, cero copias fuera); documento congelado con presupuestos fijos (`maxBlocks`, `maxBytes` declarados en Init, `GSV_ERR_FULL` honesto). Defrag = compactar la arena a lo vivo EXACTO con coste O(bytes) contado (`reclamados`). NO: hash64 de claves (las claves de gsave son strings ≤ 63 comparables e iterables en orden de inserción — `GSv_KeyAt`, contrato del defrag), overrides de CLI, plugins. |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | El archivo gsave ES la pieza de replay de la casa: mismo dataset + mismo código → mismos bytes (golden CRC32 del archivo completo como CONSTANTE en `../../../test/gsave/golden.h`; golden byte a byte del archivo del fuzz bajo `../../../test/gsave/golden/`). Cero reloj del sistema en el FORMATO (el autosave usa el dt que pasa `GSv_Tick`). Las migraciones versionadas aplican en cadena determinista v1→v2→v3 al cargar. |
| `verificacion/*` (práctica de la casa) | verificación entre pares | Oráculo migrado a gtest (framework de la casa): checks contabilizados, goldens con regen explícita, fuzz determinista por semilla bajo `GT_Fuzz` con invariantes por iteración contra sombra, presupuesto con límite duro (`GT_Budget`). |

## Base vendored

Ninguna. C99 puro sin dependencias: CRC32 IEEE propio, RLE propio,
I/O estándar (stdio + unistd para el truncate del apagón simulado).

## Práctica del repo que gsave ya sigue

- Errores como valores (`GSV_ERR_ARG/FULL/CORRUPT/NO_ARCHIVE`),
  presupuestos fijos en Init, cero malloc fuera del ciclo Init→Shutdown.
- Corrupción SIMULADA en el oráculo (poke de bytes, truncate, espejo
  basura): la carga rechaza limpia y el contenedor queda vacío.
- Formato legacy: un archivo GSV1 v1 construido A MANO se sigue leyendo
  (migración de formato: nunca se descarta un save viejo).
- Demo visual memory card + captura + `../../../test/gsave/pixel_oracle.py`.

## Qué se descarta y por qué

- **Cifrado (G46 tal cual, MD5+CFB)**: la ficha misma exige AEAD+KDF;
  v1 lo declara fuera de alcance en vez de fingir seguridad.
- **Descompresión perezosa por bloques con tabla de offsets** (G45):
  dos pasadas y estado extra para saves que caben enteros; RLE entero
  con abstención honesta (ruido → crudo) basta para la era.
- **Hash de claves 64-bit** (D16): mata la iteración ordenada estable
  que el defrag y los slots necesitan; strings cortas comparables.
- **QSaveFile/transacciones externas**: el temp+rename + espejo propio
  ya da la garantía atómica sin dependencias.
- **Slots + metadatos** (roadmap §6): unidad futura de la fase F3;
  esta unidad F0 NO toca el formato (golden CRC intacto).

## Licencias

Sin código de terceros en el módulo. Las fichas citadas son material de
estudio del cuartel (MIT Godot, Defold License 1.0 y zlib LÖVE en
repositorios externos; solo concepto).
