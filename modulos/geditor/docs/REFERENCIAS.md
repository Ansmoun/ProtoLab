# REFERENCIAS — geditor (pase F0, 2026-12-18, BRAVO)

Puerta 1 del testamento. El pase F0 NO reescribe el núcleo (inspector
schema-driven + undo/redo multi-historia + guardado redondo epairs, ya
con 161+148+340+80 checks y golden runtime): lo formaliza contra la
ficha del cuartel y fija los presupuestos con límite duro.

## Fichas leídas

| Ficha | Sistema | Veredicto |
|---|---|---|
| `geditor/alfa-S5-sintesis-geditor.md` | contrato v1 de geditor (Godot G3 + id Tech T4 + Cube/Sauerbraten) | BASE — los 4 bloques del contrato ya construidos y verificados |
| `alfa-S5` §2 (G3) | inspector por property-lists | "widget genérico dirigido por la lista de propiedades" → adoptado como SCHEMA inmutable (más barato y tipado que property-list dinámica) |
| `alfa-S5` §2 (G3) | undo/redo multi-historia con merge | "acción = lista de operaciones + merge por timestamp para arrastres continuos" → adoptado con merge por OBJETIVO CONTIGUO (sin relojes: determinista) |
| `alfa-S5` §2 (T4) | guardado redondo epairs | "epairs + primitivas versionadas con Parse/Write simétricos" → adoptado como GEDSCENE 1 (Write/Parse simétricos verificados en el oráculo) |
| `alfa-S5` §2 (Cube/Sauerbraten) | edición EN el juego | "el inspector en vivo sobre el motor corriendo" → adoptado en la unidad M3-5 (GED_GetFloat/SetFloat leídos por tick desde gmotor) |

## ADOPTA (con cita) — ya en el núcleo, verificado

1. **Inspector por schema** (G3 vía S5): schemas tipados INT/FLOAT/BOOL/
   ENUM/STR como dato inmutable; edición validada (prop/tipo/rango,
   valor igual = sin op ni dirty).
2. **Undo/redo multi-historia con merge** (G3): una historia POR
   documento (GED_MAX_DOCS 4); merge determinista por objetivo contiguo
   (el arrastre continuo = UNA op que deshace al valor previo); redo se
   invalida al editar; presupuesto 256 ops.
3. **Guardado redondo epairs versionado** (T4): formato texto GEDSCENE 1
   con Write/Parse simétricos; Load ATÓMICO (ante error el documento
   queda como estaba).
4. **Jerarquía** (G3): árbol de entidades con SetParent validado (sin
   ciclos, sin huérfanos), hijos por id ascendente, reparent undoable.
5. **Edición en vivo sobre el motor** (Cube/Sauerbraten vía S5): la
   fachada gmotor lee valores del inspector por tick (golden runtime
   M3-5 con A/B de hashes).

## DESCARTA (y por qué)

1. **Merge por timestamp** (G3): necesita reloj; el motor exige C99
   determinista sin relojes en el núcleo. El merge por objetivo contiguo
   cubre el mismo caso (arrastre continuo) de forma reproducible.
2. **Editor de scripts, shaders, debugger, import system** (S5 §4):
   fuera de v1 por contrato; cada uno vive en su módulo (gscript,
   representa3d, gassets).
3. **Paneles con layout persistente centralizado** (G3): "sobre-maquinaria
   para v1"; Nuklear ya da paneles cuando llegue la capa UI.
4. **Nada de código de Godot/id Tech**: Concepto/NO-EXTRACCIÓN; solo
   diseños y el FORMATO epairs como spec, reimplementado en C99.
