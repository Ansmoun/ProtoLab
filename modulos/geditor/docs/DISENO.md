# DISENO — geditor pase F0 (2026-12-18, BRAVO)

Puerta 2 del testamento. El núcleo v0.4.1 (S5-inspector+multi-doc) ya
cubre la línea F0 del roadmap ("edición en vivo, undo/redo"): este
documento fija la superficie de API, los invariantes y los PRESUPUESTOS
con límite duro que faltaban. Sin cambios de código salvo el oráculo
nuevo (tests/test_f0.c) que los mide.

## Superficie de API (resumen; contrato completo en docs/INSPECTOR.md)

- Vida: `GED_Init`, multi-documento `GED_DocOpen/Close/Activate/Count`
  (una historia de undo POR documento; el doc 0 nunca se cierra).
- Schemas: `GED_RegisterSchema` (INT/FLOAT/BOOL/ENUM/STR), por documento.
- Entidades: `GED_AddEntity/RemoveEntity/RenameEntity` (ids de ranura
  estables), componentes `GED_AddComp/HasComp/CompAt` (8 por entidad).
- Jerarquía: `GED_SetParent/Parent/ChildCount/ChildAt/Depth/TreeAt`
  (preorden DFS determinista, sin ciclos ni huérfanos).
- Edición validada: `GED_SetInt/SetFloat/SetBool/SetEnum/SetStr`;
  `GED_Undo/Redo/Undone` con merge por objetivo contiguo.
- Guardado redondo: `GED_SaveText/GED_LoadText` (GEDSCENE 1, simétrico,
  Load atómico).
- Selección: `GED_Select/Selected`.
- Compile-out: `-DGED_DISABLED` (stubs inline, cero estado).

## Invariantes (verificados por la suite existente + test_f0)

- I1: cero malloc y cero relojes en el núcleo; presupuestos fijos
  (128 entidades / 16 schemas / 8 props / 8 comps / 256 ops / 4 docs).
- I2: edición válida = op de undo; valor idéntico = sin op ni dirty.
- I3: merge SOLO contra el tope real de la pila tras redos; editar
  invalida la pila de redo.
- I4: SaveText/LoadText simétricos; Load atómico ante cualquier error.
- I5: el modo fantasma (-DGED_DISABLED) compila y devuelve fracasos sin
  estado (verificado por los fantasmas de la suite).

## Presupuestos (límite duro en tests/test_f0.c, medido 2026-12-18)

| Operación | Límite duro | Condición |
|---|---|---|
| GED_SetFloat (op de editor, con undo) | ≤ 0.001 ms (1 µs) | 1M sets, 32 entidades (medido ~0.0001) |
| GED_Undo | ≤ 0.001 ms | 100k undos con merge |
| GED_SaveText 32 entidades | ≤ 0.5 ms | texto GEDSCENE 1 completo |
| GED_LoadText del mismo texto | ≤ 0.5 ms | carga atómica completa |
| GED_SetParent + TreeAt 32 entidades | ≤ 0.05 ms | árbol de 3 niveles |

Bajo ASan/UBSan los límites van x10 (holgura medida ~x7).

## Oráculo F0 (tests/test_f0.c)

- Presupuestos de la tabla con clock_gettime (CLOCK_MONOTONIC), límite
  duro, holgura ≥ x10 sobre lo medido en nativo.
- Invariantes rápidas que sostienen el presupuesto: merge contiguo (10
  sets seguidos = 1 undo), invalidación de redo, save/load redondo
  byte a byte del texto, valor idéntico = DirtyCount sin cambios.
- Traza SIN timings con los resultados (FNV registrado en
  tests/golden/geditor_f0_trace.golden); 3 corridas idénticas.
