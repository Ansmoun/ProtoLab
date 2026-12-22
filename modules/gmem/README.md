# gmem — P-18: allocadores con presupuesto (módulo 23)

Arena de frame + pool de bloques. Base de la regla transversal
"sin malloc por frame" y del tracking que alimenta telemetry (12).

## Contrato (src/gmem.h)

- `GMEM_ArenaInit(a, buf, cap)` — el buffer es del HOST (el módulo
  jamás llama malloc). `GMEM_ArenaAlloc(a, size, align)` bump O(1);
  NULL + OOM contado si no hay presupuesto. `GMEM_ArenaReset(a)`
  recicla el frame de golpe conservando el HIGHWATER (stats.peak).
- `GMEM_PoolInit(p, buf, cap, block_size, align)` — bloques de tamaño
  fijo con freelist en sitio. `GMEM_PoolAlloc`/`GMEM_PoolFree` O(1);
  `Free` rechaza punteros ajenos o mal alineados (false, sin corromper).
- `GMemStats` en ambos: allocs/frees/ooms/bytes_used/peak — lectura
  directa para telemetry (12).

## F0: tracking por sistema (etiquetas, v0.3.0)

Atribución del presupuesto por SISTEMA al nivel del allocator (T7
DOOM-3: memory tags), sin headers por bloque y con cero malloc:

```c
int fis = GMEM_ArenaTag(&a, "fisica");       /* id estable; repetido  */
void* p = GMEM_ArenaAllocT(&a, 64, 8, fis);  /* = mismo id (interning)*/
const GMemTagStats* s = GMEM_ArenaTagStats(&a, fis);
/* s->allocs: acumulado; s->bytes: servidos desde el último Reset;
 * s->peak: máximo histórico por frame (presupuesto/sistema) */
```

- Máximo 8 etiquetas por allocator, nombre ≤ 15 chars; tabla llena /
  NULL / nombre largo = `GMEM_ERR_ARG`. Ídem `GMEM_PoolTag` /
  `GMEM_PoolAllocT` / `GMEM_PoolTagStats`.
- Semántica SERVIDO documentada: Rollback y PoolFree NO descuentan
  etiquetas (el global bytes_used/peak sí es vivo). `Reset` pone
  bytes a 0 por etiqueta y conserva peak y allocs.
- Diseño completo: `docs/DISENO.md`; referencias con fichas de cuartel
  en `docs/REFERENCIAS.md`.

## Decisiones (docs/MOTOR.md tiene la fusión)

1. Highwater de primera clase (T7 DOOM-3: memoryHighwater; G22 Godot:
   PagedAllocator; B4 bgfx: presupuesto por chunks con mínimo).
2. Presupuesto = capacidad del buffer del host: agotarse es un evento
   contado y visible (OOMs), nunca un malloc silencioso.
3. Determinismo total: mismos offsets en cada ejecución con la misma
   secuencia — por eso hay golden espejo.

## Bench (determinista: trabajo fijo, coste medido)

`make demo` — arena ~1.6 ns/op, pool ~2.1 ns/op (sandbox, O2). El
trabajo es fijo (100k ops); el reloj solo mide, nunca decide.

## Estado

- Oráculo 19/0 en verde (también bajo ASan/UBSan) + golden espejo de
  la traza de offsets/stats (`../../test/gmem/golden/gmem_trace.golden`).
- Pendiente v0.2: allocador de frame "con marca" (marcar/retroceder en
  la arena para sub-frames), y gancho para el presupuesto de gjob.

## Demo visual + glshot (madurez BRAVO)

`make glshot` — corre la demo visual bajo xvfb+llvmpipe (raylib 6 real,
GL 3.3 software) y valida la captura con `../../test/gmem/pixel_oracle.py`
(stdlib pura). La demo (`../../examples/gmem/demo_gmem_visual.c`) renderiza el estado
REAL del núcleo por API pública:

- Tira de la arena (4096 B → 840 px) con bloques coloreados por hue de
  asignación (cian/verde/amarillo/lila/naranja), bump pointer en
  amarillo y highwater en línea roja (no baja con los resets).
- Cuadrícula del pool (64 celdas): verde = ocupada, gris = libre.
- Overlay de stats en vivo (allocs/ooms/used/PEAK de arena y pool) y
  avisos: `ArenaReset` cada 60 frames, OOM contado en el frame 120
  (8192 B > 4096 B de presupuesto).
- En captura (`--shot`), el último frame asigna en vez de resetear:
  los bloques quedan visibles en la foto (la captura es del último
  frame dibujado).

Determinista: paso fijo, guion por frames, capturas idénticas byte a
byte en corridas repetidas (verificado con `cmp`).

## Presupuesto de rendimiento

Medido 2026-12-17 (cc -O2, sandbox; sonda 100000 allocs ×5, mediana):

- Arena: ~1.6 ns/op (bump + alineación 16), sandbox O2.
- Pool: ~2.1 ns/op (freelist en sitio), sandbox O2.
- Overhead de `AllocT` con etiqueta vs `Alloc`: **< 1 ns** medible
  (por debajo de la resolución del reloj del sandbox; presupuesto
  ≤ 5 ns — `GT_Budget` en verde en el oráculo F0).
- 0 mallocs del módulo por frame: buffer del host; agotarse es OOM
  contado, nunca malloc silencioso.
