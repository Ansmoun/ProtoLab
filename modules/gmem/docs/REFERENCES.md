# REFERENCIAS — gmem F0 (tracking por sistema)

Fichas de cuartel en `ordenes/ProtoLab/rescate/fichas/` (repo Central-).

## Fichas que sostienen la unidad

- **T7 (DOOM-3, idTech 4)** — `frameData_t` y memory tags: el motor
  etiqueta las allocaciones por SISTEMA y reporta bytes por etiqueta
  en el allocation profile; el highwater por clase de memoria es
  métrica de primera clase. Sostiene: contadores por etiqueta como
  parte del presupuesto, no como depuración.
- **G22 (Godot, PagedAllocator)** — pools por páginas con contabilidad
  por uso; la atribución de consumo va junto al allocator, no en una
  capa aparte. Sostiene: el tag viaja en la llamada del allocator.
- **B4 (bgfx, Allocator)** — presupuesto por chunks con stats
  acumuladas por consumidor; "si no está contado, no está
  presupuestado". Sostiene: error como valor y stats visibles.

## Prácticas del oficio (handmade-hero)

- Casey Muratori, "allocators": un contador que nadie lee no sirve;
  el contador debe responder "¿quién se comió el presupuesto?" —
  atribución por sistema es la pregunta del帧 frame budget.

## Descartes documentados (esta unidad)

- **Punteros con tag embebido (header por bloque)**: la arena de frame
  es bump puro; un header por bloque rompe el reset O(1) y el layout
  congelado del oráculo. Descartado.
- **Tags con strings en cada alloc (hash en caliente)**: coste por
  alloc y no determinista. El tag es un id pequeño registrado una vez.
- **Descontar Rollback por etiqueta**: requeriría un side-log por
  alloc; los contadores por etiqueta quedan documentados como SERVIDO
  (acumulados), el global bytes_used/peak sí es vivo. Honestidad > lujo.
