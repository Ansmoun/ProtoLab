# ESTADO — geditor (P-06, ALFA)

## v0.1.0 — UNIDAD 1 (B11, contrato S5 §orden 1): núcleo del inspector

- Módulo NUEVO `modulos/geditor/`. Núcleo headless del INSPECTOR de escena
  en vivo (época Cube/Sauerbraten), antes de la capa Nuklear (decisión
  U69: Nuklear desde el día 0 — la capa llega en la unidad 2).
- `src/ged.h` + `src/ged_core.c`: schemas de componentes tipados
  (INT/FLOAT/BOOL/ENUM/STR-recurso) como dato inmutable, entidades con ids
  de ranura estables y presupuesto fijo (128/8/8, cero malloc), edición
  validada (prop/tipo/rango; valor igual = sin op ni dirty), dirty por
  entidad para el guardado redondo T4, selección única, undo/redo de una
  historia con MERGE determinista por objetivo contiguo (el arrastre
  continuo de Godot G3 = UNA op que deshace al valor previo al arrastre),
  invalidación de redo al editar, presupuesto de 256 ops.
- Oráculo: **84/0** con números exactos + ESPEJO GOLDEN de sesión completa
  verificado a mano (`tests/golden/geditor_inspector_trace.golden`) +
  modo fantasma (`-DGED_DISABLED`). `make test` íntegro. ASan limpio.
- **Coste medido: 106 ns/set** (1M sets, 32 entidades) — op de editor.
- Contrato: `docs/INSPECTOR.md` (schema, validación, merge, fuera de alcance).
- Fricción medida: 2 bugs del núcleo cazados por el oráculo ANTES del
  commit (entidad 0 viva leía como muerta por chequear `ent != 0` en vez
  de `>= 0`, en 3 funciones; DirtyCount con el mismo error) + 2
  expectativas del propio oráculo recalculadas (el merge SOLO aplica
  contra el tope real de la pila tras redos; dirty de alta de componentes).
- Siguiente unidad (S5 §3 orden 2-3): capa Nuklear + demo de inspector en
  vivo; árbol de entidades con selección → inspector.

- ACUSE [R04] (ALFA) - 2026-12-16 ~04:45 UTC - unidad B11/1 cerrada con oráculo verde y contrato docado
