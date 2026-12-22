# ESTADO.md — gmem (módulo 23, P-18, ALFA)

## Versión: v0.3.0 — F0 tracking por sistema sobre núcleo v0.2.0

### Unidades cerradas

**U6 — F0: tracking por sistema (etiquetas) (v0.3.0, contrato
aditivo).** Atribución del presupuesto por SISTEMA al nivel del
allocator (T7 DOOM-3 memory tags, G22 Godot, B4 bgfx — fichas en
`docs/REFERENCIAS.md`, diseño ANTES de código en `docs/DISENO.md`):
`GMEM_ArenaTag/PoolTag` registran hasta 8 etiquetas de nombre ≤15 en
tabla fija (cero malloc; interning: nombre repetido = mismo id; llena/
NULL/largo = `GMEM_ERR_ARG`), `GMEM_ArenaAllocT/PoolAllocT` sirven con
atribución a `GMemTagStats {allocs, bytes, peak}` — allocs acumulados,
bytes SERVIDOS desde el último Reset (semántica SERVIDO documentada:
Rollback y PoolFree no descuentan; el global bytes_used/peak sí es
vivo), peak = máximo por frame que sobrevive al Reset (presupuesto por
sistema). Oráculo `../../test/gmem/test_gmem_f0.c` (gtest): **39/0** — ids en
orden, interning, llenado secuencial + rechazo, nombre largo/NULL,
global Y etiqueta, rollback-servido con caso explícito, reset
(conserva peak/allocs), pool con frees, presupuesto `GT_Budget`
(overhead AllocT vs Alloc ≤ 5 ns: medido < 1 ns, bajo la resolución
del reloj, 2026-12-17). Suite completa en verde: 32/0 + 0-mallocs
19/0-equivalente + F0 39/0; ASan/UBSan limpio; golden del contrato
previo SIN cambios.

**U5 — M1-2 (G5): oráculo de presupuesto, CERO mallocs por frame
(v0.1.1, contrato intacto).** `../../test/gmem/test_gmem_nomalloc.c` + target
`make test`. El gancho de malloc vive en el ENLACE
(`-Wl,--wrap=malloc/calloc/realloc/free`): toda llamada del proceso
pasa por el gancho — UNA llamada durante la fase de frames = FAIL.
Escenario: 120 frames de trabajo fijo (48 partículas en arena de frame
con reset por frame + 16 proyectiles por paso en el pool con free al
fin del paso). Medido: 0 mallocs/callocs/reallocs/free fuera de setup,
0 OOMs de presupuesto, suite íntegra 19/0, ASan/UBSan limpio, golden
sin cambios. El harness reporta sin malloc (buffer fijo + write).
Contrato `gmem.h` SIN cambios: sha256 idéntico al congelado en
`contracts/` (M1-1).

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
- Oráculo: `../../test/gmem/test_gmem.c` — 19 pass, 0 fail (verde también bajo
  -fsanitize=address,undefined). Verificación doble: golden re-leído
  contra los offsets esperados del escenario antes de pushear.

**U3 — golden espejo.** `../../test/gmem/golden/gmem_trace.golden`: offsets,
OOMs, frees ajenas y stats congelados de un script determinista de
arena y pool. Regeneración con `make golden`.

**U4 — bench determinista.** `../../examples/gmem/demo_gmem.c`: 3 frames simulados
(partículas en arena + proyectiles en pool) y bench de trabajo fijo
(100k ops): arena ~1.6 ns/op, pool ~2.1 ns/op en sandbox (O2). El
reloj solo mide, nunca decide.

### Fricción medida

- Unidad completa en ~22 min reales de contador (docs 5, código 8,
  oráculo+golden 6, ../../examples/gmem/bench/Makefile 3).
- Fricción: el feature-test macro (_POSIX_C_SOURCE) tenía que ir antes
  de los includes del demo — dos builds corregidos.

### Próximas unidades (propuestas al COORD, no asignadas)

- v0.2: marcas de sub-frame en la arena (mark/release anidado).
- Gancho de presupuesto por sistema para gjob (P-14 en Central).
- Integración con gmotor (22): la arena de frame viva dentro del Tick.**U6 — v0.2: arena con marca (sub-frames).** `GMemMark` +
`GMEM_ArenaMark`/`GMEM_ArenaRollback`: el host marca antes de un
sub-frame y retrocede sin tocar el highwater (peak queda como métrica
histórica del frame, estilo memoryHighwater de T7). Marca futura o
anterior a un Reset: ignorada con seguridad (verificado). Oráculo 32/0
(11 checks nuevos), golden de M1-2 INTACTO (escenario sin trace_add),
nomalloc 120 frames intacto, ASan limpio. Contrato: re-congelado
v0.2.0 con registro en contracts/README.md (adición retro-compatible).



---

## Actualización madurez (BRAVO) — CANDIDATO

- **Demo visual** `../../examples/gmem/demo_gmem_visual.c` (raylib 6, xvfb+llvmpipe):
  renderiza el estado real del núcleo por API pública — tira de arena
  con bloques por hue, bump pointer, highwater rojo, cuadrícula del
  pool, overlay de stats, OOM contado en frame 120. Captura final:
  `../../examples/gmem/captura_final.png`.
- **Oráculo de píxeles** `../../test/gmem/pixel_oracle.py` (stdlib pura): exige
  0% negro + fondo + tira + ≥3 hues + highwater + overlay. Verde en
  todas las corridas.
- **`make glshot` ×2**: capturas idénticas byte a byte (determinismo
  verificado con `cmp`); arena peak 4064 B, ooms 170, estables.
- **`make test`**: oráculo 32/0 + 0 mallocs en 120 frames. **`make
  asan`**: limpio (address+undefined).
- **Presupuesto de rendimiento** en README: arena ~1.6 ns/op, pool
  ~2.1 ns/op, 0 mallocs por frame.
- Evidencia: `../../test/gmem/ultima_corrida.log`.

Estado: CANDIDATO a MADURO (pendiente de validación del COORD).
