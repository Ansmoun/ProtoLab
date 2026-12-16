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
  la traza de offsets/stats (`tests/golden/gmem_trace.golden`).
- Pendiente v0.2: allocador de frame "con marca" (marcar/retroceder en
  la arena para sub-frames), y gancho para el presupuesto de gjob.
