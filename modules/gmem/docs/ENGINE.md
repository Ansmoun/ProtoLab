# gmem — ENGINE.md (fusión documentada antes de programar)

P-18: allocadores con presupuesto (arena de frame + pool por sistema),
base de la regla transversal "sin malloc por frame" y del tracking que
alimenta telemetry (módulo 12).

## Dos mundos, una decisión

**Moderno (T7 DOOM-3, B4 bgfx, G22 Godot).** Los tres motores leídos
convergen en: (1) memoria de FRAME desechable con bump allocator y
highwater auditado (frameData_t con memoryHighwater, ficha T7); (2)
pools por tipo con listas libres (PagedAllocator de Godot, G22: páginas
de tamaño fijo, sin malloc por objeto); (3) presupuesto con crecimiento
por chunks y mínimo garantizado (B4 bgfx: max(minSize,size)).

**Época (Doom/Quake, T1/T7).** El zone allocator: bloques de tamaño
fijo, freelists por tamaño, cero malloc por frame, y el highwater como
métrica de primera clase (el presupuesto SE MIDE, no se supone).

**Fusión adoptada.**
- ARENA de frame: el host da el buffer (el módulo NUNCA llama malloc);
  bump O(1) con alineación; `Reset` recicla de golpe conservando el
  highwater — exactamente el frameData_t de T7. Presupuesto = capacidad
  del buffer; agotarse devuelve NULL y cuenta un OOM (visible, no fatal
  silencioso).
- POOL de bloques: tamaño fijo + freelist dentro del buffer; alloc/free
  O(1); `Free` detecta punteros ajenos (no es de este pool) y los
  rechaza con resultado, sin corromper.
- TRACKING: contadores acumulativos (allocs, frees, ooms, bytes en uso,
  pico) por allocador — la capa telemetry los lee sin instrumentar
  llamadas.
- DETERMINISMO: sin reloj, sin azar, sin malloc: dos ejecuciones con la
  misma secuencia de llamadas producen los mismos offsets — por eso el
  golden espejo es posible.

**Descartes documentados.** Compaction/GC (la arena de frame no
necesita: muere entera); allocadores alineados con tamaño variable en
pool (un pool = un tamaño; variabilidad = arena); memoria doble
front/back de T7 (el lab es single-threaded; el toggle SMP está
obsoleto en el propio DOOM-3);Alignment > 64 (la era apunta a cacheline).

## Golden espejo

`../../../test/gmem/golden/gmem_trace.golden` congela la traza (offsets devueltos,
resultado de frees ajenas, OOMs y stats) de un script determinista de
arena y pool.
