# gworld — DISEÑO (puerta 2, contrato del módulo)

Complementa `docs/MOTOR.md` (el porqué) con el contrato verificable
(el qué). Fuente de verdad de la puerta 4: todo lo de aquí se prueba
con números o se marca como NO-objetivo.

## Modelo

- **Tabla plana de entidades** con handle generacional de 32 bits:
  `GWEntity = gen<<16 | index` (0 = nulo). `GW_Spawn` toma la ranura
  libre de índice más bajo y sube la generación; `GW_Destroy` lápida
  (gen+1). CONTRATO DE HANDLES: un handle viejo JAMÁS resucita —
  `GW_Alive` devuelve `GW_ALIVE_NO`, `GW_Destroy` devuelve
  `GW_ERR_NOT_FOUND`, `GW_Get`/`GW_Has` no ven la entidad.
- **Componentes en tablas planas POR TIPO**: cada tipo registrado
  (`GW_RegisterType`) fija slotSize (0 = solo flag), techo de slots y
  nombre de diagnóstico. Attach/Get/Detach O(1) por índice. Doble
  attach = `GW_ERR_ARG`; detach de lo no adjunto = `GW_ERR_NOT_FOUND`.
- **Queries deterministas**: por tipo (`GW_QueryFirst/Next`),
  intersección de dos (`GW_Query2*`) y por máscara de hasta 32 tipos
  (`GW_QueryMask*`) — todas iteran en índice ASCENDENTE; el orden no
  depende del contenido. `GW_EntityAt` consulta directa por índice.
- **Jerarquía (v0.4)**: un padre por entidad; hijos en orden de índice;
  ciclos rechazados (`GW_ERR_ARG`); destrucción en cascada hijos
  primero, índice ascendente, lápidas contables en stats.
- **Serialización GWLD (v0.2/v0.4)**: `GW_Save` vuelca TODO el estado
  (celdas gen/flags + componentes usados + padres) a un buffer del
  host con magic GWLD1/GWLD2; `GW_Load` exige mundo RECÉN iniciado con
  maxEntities y tipos registrados en el MISMO orden y tamaños — el
  snapshot se auto-valida (magic, tamaño, cap).
- **Errores como valores**: `GW_OK/GW_ERR_ARG/GW_ERR_FULL/
  GW_ERR_NOT_FOUND` + `GW_GetError` diagnóstico. Nada lanza, nada
  aborta, nada malloc-a-silencio.

## API pública (contrato — src/gworld.h)

Ver `src/gworld.h` (117 líneas, documentada por contrato en cada
firma). Resumen de semántica de error:

| Operación | Éxito | Fracasos |
|---|---|---|
| `GW_Init` | 0 | — (config 0 = defaults 4096/16) |
| `GW_RegisterType` | id ≥ 0 | ARG (NULL/techo de tipos), FULL |
| `GW_Spawn` | handle ≠ 0 | 0 si mundo lleno |
| `GW_Destroy` | OK | ARG (0), NOT_FOUND (muerto) |
| `GW_Attach` | OK | ARG (tipo/handle/doble), NOT_FOUND, FULL |
| `GW_Detach` | OK | ARG, NOT_FOUND |
| `GW_SetParent` | OK | ARG (ciclo/self), NOT_FOUND |
| `GW_Save` | OK | FULL (cap del buffer) |
| `GW_Load` | OK | ARG (magic/tamaño/tipos/maxEntities) |

## Estructuras y límites (sin malloc tras Init)

- Techo por defecto: 4096 entidades, 16 tipos (configurable por
  `GWConfig`). Todo reservado en `GW_Init`; `GW_Shutdown` libera.
- 16 bits de generación por ranura: lápida-techo por ranura ~65536
  reusos (límite documentado, no alcanzable en una sesión de juego).
- Máscara de query: 32 tipos máximo por llamada (los registrados
  pueden ser más; la máscara cubre los primeros 32).

## Determinismo (contrato de la casa)

- Todo orden de iteración es índice ascendente: queries, hijos,
  cascada de destrucción. El estado del mundo es función de la
  secuencia de llamadas, no de direcciones ni de tiempo.
- GWLD bit-exacto: Save→Load→Save produce bytes idénticos; dos mundos
  con la misma secuencia de operaciones son indistinguibles byte a
  byte (base del replay y del fuzz de la puerta 4).

## Presupuesto (verificado con límite duro en el oráculo)

- Spawn+Destroy+Attach+Detach (ciclo completo) ×100 ≤ 0.05 ms
  (GT_Budget; nativo 0.00002 ms, ASan 0.00006 ms — ×3000 de margen).
- Query de tipo sobre mundo lleno (4096 entidades) ≤ 0.50 ms por
  recorrido completo (GT_Budget; nativo 0.014 ms, ASan 0.24 ms — la
  query escanea celdas byte a byte y ASan penaliza ×17 el acceso a
  memoria: el límite cubre ASan con ~2x de holgura; el contrato real
  en nativo es 0.014 ms medido 2026-12-19, ver ultima_corrida.log).
- Los números medidos quedan en ../../../test/gworld/ultima_corrida.log.

## Verificación (puerta 4)

- Oráculo gtest (`../../../test/gworld/test_gworld.c` migrado): lápidas y
  generaciones, componentes con datos, queries por tipo/2/máscara,
  jerarquía con cascada, límites sin malloc, GWLD roundtrip bit-exacto
  + golden byte a byte en disco.
- Fuzz gtest (`../../../test/gworld/fuzz_gworld.c`, NUEVO): ≥10k ops LCG
  (spawn/destroy/attach/detach/setparent + queries + Save/Load) con
  MODELO DE ESTADO espejo (handles vivos, componentes, padres) e
  invariantes por iteración: ningún handle muerto visible, queries en
  orden ascendente, roundtrip exacto, contadores de stats cuadrando
  con el modelo.
- Puente existente (`test_bridge_bravo.c` + goldens de captura)
  sigue en `make test`.
- Demo visual + pixel_oracle (protocolo de madurez) intactos.

## Qué NO hace gworld

- No ejecuta lógica de juego ni callbacks por entidad (el consumidor
  itera: docs/MOTOR.md, "el tick es por fases").
- No hace colisiones ni broadphase (dominio de otro módulo).
- No crece: techo fijo con error explícito, jamás realloc en el
  camino caliente.
- No persiste fuera del formato GWLD (sin IO de archivos: el buffer
  es del host).
