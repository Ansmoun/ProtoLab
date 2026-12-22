# ROADMAP — gsave (módulo 13, Guardado de datos) hasta v1.0

Solo capacidades de guardado. Cada fase declara criterios de aceptación
medibles; nada entra a main sin el oráculo en verde.

## Estado

- [x] **v0.2.0 (cerrada — Fase 2)** — compresión RLE adaptativa por entrada,
  formato v2 con lectura de v1 legado, 94/94 checks, golden regenerado a
  propósito (0xEA9F7002 -> 0x55EA3170), RLE medido: 2085 -> 101 bytes (4.8%)
  en tilemap con runs de 64.

- [x] **v0.1.0 (cerrada)** — contenedor GSV1 + atómica + CRC32 + espejo por
  doble renombre + migraciones declarativas + KV + bloques + presupuestos +
  autosave. 83/83 checks, demo 7/7, commit 4 KB 0.75 ms (A/B espejo copia vs
  renombre: -33%).

## Fase 2 — compresión opcional (v0.2, CERRADA)

- RLE adaptativo POR ENTRADA (la era comprimía así los saves: chispas, no
  gzip): solo si gana bytes, flag por entrada, transparente al consumidor.
- Formato de contenedor v2 (la v1 sigue leyéndose: migración de formato
  incluida, nunca se descarta un archivo viejo).
- Parametrizado: `compress = NONE | RLE_ADAPTIVE`.
- Aceptación: dataset con runs largos se reduce medible; dataset aleatorio
  NO crece más de un epsilon; coste por commit medido y declarado; golden
  regenerado A PROPÓSITO (cambio de formato declarado en ESTADO.md).

## Fase 3 — robustez de la cadena (v0.3, CERRADA)

- Iteración de claves (orden de inserción) para volcado/diagnóstico.
- `GSv_Defrag()`: compactar la arena a demanda (después de borrados masivos),
  coste O(bytes), medido.
- Aceptación: defrag reduce `arenaUsed` a lo vivo exacto; iteración estable
  en la suite.
- **Evidencia**: oráculo 390/390 (iteración estable al borrar en medio,
  defrag = suma exacta de vivos), ASAN/UBSAN limpio, defrag de 65 KB vivos
  en ~2 µs (29 ns/KB); golden intacto (0x55EA3170). Bug cazado de paso:
  `g_stats.bytes` quedaba obsoleto en la sobreescritura con reasignación
  (corregido en `set_entry`).

## Fase 4 — sellado del contrato en la máquina del admin

- Costes de commit/load con fsync en el Celeron 847 (la restricción del
  laboratorio: frame 16.6 ms). Igual que rlight: el contrato no se sella
  hasta el número del admin.

## Fase 5 — adopción por el ecosistema (v1.0)

- El módulo 17 (Configuración) monta su schema ENCIMA: schema = bloque
  versionado, hot-reload = re-Load. gsave no sabe que existe: API pública
  solamente.
- Telemetría (14) lee `GSv_GetStats()` en su overlay si lo decide.
