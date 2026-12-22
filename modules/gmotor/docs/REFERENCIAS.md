# gmotor — REFERENCIAS de la profundización F0 (puerta 1)

Unidad F0: **servicios declarativos de update + snapshot/restore del
estado del motor** (huecos del roadmap §1.1: "Servicios, orden de
sistemas configurable, snapshot/restore del estado"). Fichas del
cuartel leídas en `Ansmoun/Central-/ordenes/ProtoLab/rescate/fichas/`.

## Fichas estudiadas para ESTA unidad

### handmade-hero H2 (replay y determinismo) — referencia principal
- Replay bit-exacto = estado serializable + entrada grabada; el estado
  del motor debe poder volcarse y restaurarse SIN ambigüedad (sin
  punteros en el estado, tamaños fijos, layout estable).
  **Adoptado**: `GM_Snapshot/GM_Restore` con layout fijo little-endian,
  doubles serializados como sus bits exactos (u64), magic+versión, y
  gemelas A/B: dos ejecuciones que parten del mismo snapshot producen
  estados memcmp-idénticos.
- "Selective Memory Restoration" (day344): restaurar SOLO lo que el
  motor posee. **Adoptado**: el snapshot cubre el estado del BUCLE
  (acc/alpha/flags/exit/stats); los callbacks y ud son del HOST y NO
  se serializan — Restore exige GM_Init previo del host.

### love L8 (love.run) y L1 (callbacks) — ya base de v0.1.0
- El loop es reemplazable y el orden observable es load → update* →
  render → quit. **Re-verificado en F0**: la nueva capa de servicios
  se inserta DESPUÉS de update* y ANTES del fin de Tick, sin alterar
  el orden observable clásico (los servicios son extra, no sustituyen).

### godot G13 (Main::Iteration) — ya base de v0.1.0
- El frame es una secuencia de fases fijas; los procesos/nodos se
  cuelgan de esas fases. **Adoptado el concepto de servicios**:
  puntos de enganche DECLARADOS por el host (nombre único + función),
  ejecutados en orden de declaración con el mismo criterio que el
  plan GMF (el orden es dato, no código disperso).

### gtest (F0 #2, BETA) — framework de verificación de la casa
- **Adoptado**: los tests nuevos de esta unidad usan la API gtest
  (GT_Check*/GT_Golden/GT_Budget) en vez de inventar macros — primer
  módulo que migra tests nuevos al framework unificado.

## Qué se DESCARTA y por qué
- **Servicios con prioridades numéricas** (Godot node processing con
  prioridad): el orden por PRIORIDAD rompe el determinismo "el orden
  es la declaración" de la casa y duplica lo que GMF ya hace para el
  render. El orden es la declaración, punto.
- **Snapshot del juego completo** (save-state estilo emulador): eso es
  gsave (P-15). gmotor solo serializa SU estado — el snapshot del
  mundo es composición de snapshots por módulo.
- **Callbacks serializados / restauración de ud**: punteros en estado
  serializado está PROHIBIDO (roadmap §4.2.2).
- **Servicios por frame vs por update**: los servicios corren UNA vez
  por Tick (post-updates), no N veces — el coste por servicio es O(1)
  por frame y el presupuesto del §5 no se toca.

## Adopción por ficha (resumen)
| Ficha | Concepto adoptado | Dónde |
|---|---|---|
| handmade-hero H2 | snapshot bit-exacto + gemelas A/B memcmp | GM_Snapshot/GM_Restore |
| handmade-hero H2 | restauración selectiva (solo lo propio) | Restore exige Init previo |
| godot G13 | enganches declarados por fase | GM_SetServices (orden=declaración) |
| love L8/L1 | orden observable clásico intacto | servicios extra post-update |
| gtest | oráculo unificado | ../../../test/gmotor/test_gmotor_f0.c |
