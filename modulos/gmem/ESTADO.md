# ESTADO.md — gmem (módulo 23, P-18, ALFA)

## Versión: v0.1.0 — núcleo completo, oráculo, golden y bench en verde

### Unidades cerradas

**U1 — docs (dos mundos).** `docs/MOTOR.md`: fusión documentada ANTES
de programar. Moderno: arena de frame con highwater (T7 DOOM-3),
pools por páginas (G22 Godot PagedAllocator), presupuesto por chunks
con mínimo garantizado (B4 bgfx). Época: zone allocator con freelists
y highwater como métrica de primera clase. Descartes documentados:
compaction/GC, pool de tamaño variable, toggle SMP (obsoleto en el
propio DOOM-3), alineación > 64.

**U2 — núcleo + oráculo en verde.** `src/gmem.h` + `src/gmem_core.c`.
- Arena de frame: bump O(1) con alineación, Reset conservando
  highwater, OOM contado y visible.
- Pool de bloques: freelist en sitio (enlaces dentro del bloque),
  LIFO, rechazo honesto de punteros ajenos/mal alineados.
- GMemStats compartido: allocs/frees/ooms/bytes_used/peak.
- Oráculo: `tests/test_gmem.c` — 19 pass, 0 fail (verde también bajo
  -fsanitize=address,undefined). Verificación doble: golden re-leído
  contra los offsets esperados del escenario antes de pushear.

**U3 — golden espejo.** `tests/golden/gmem_trace.golden`: offsets,
OOMs, frees ajenas y stats congelados de un script determinista de
arena y pool. Regeneración con `make golden`.

**U4 — bench determinista.** `demo/demo_gmem.c`: 3 frames simulados
(partículas en arena + proyectiles en pool) y bench de trabajo fijo
(100k ops): arena ~1.6 ns/op, pool ~2.1 ns/op en sandbox (O2). El
reloj solo mide, nunca decide.

### Fricción medida

- Unidad completa en ~22 min reales de contador (docs 5, código 8,
  oráculo+golden 6, demo/bench/Makefile 3).
- Fricción: el feature-test macro (_POSIX_C_SOURCE) tenía que ir antes
  de los includes del demo — dos builds corregidos.

### Próximas unidades (propuestas al COORD, no asignadas)

- v0.2: marcas de sub-frame en la arena (mark/release anidado).
- Gancho de presupuesto por sistema para gjob (P-14 en Central).
- Integración con gmotor (22): la arena de frame viva dentro del Tick.
