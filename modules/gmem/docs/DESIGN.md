# DISEÑO — gmem F0: tracking por sistema (etiquetas)

## Problema

`GMemStats` global responde CUÁNTO se gastó, no QUIÉN. El presupuesto
de frame necesita atribución por sistema (física, render, audio...) al
nivel del allocator, sin headers por bloque ni coste por alloc.

## Contrato (aditivo, gmem v0.3.0)

- `GMEM_TAGS_MAX 8` etiquetas por allocator, nombre ≤ 15 chars + NUL.
- `int GMEM_ArenaTag(GMemArena* a, const char* nombre)` — registra la
  etiqueta y devuelve su id (≥0). Nombre repetido → el MISMO id
  (interning). Tabla llena / NULL / nombre largo → `GMEM_ERR_ARG`.
  Ídem `GMEM_PoolTag`.
- `void* GMEM_ArenaAllocT(GMemArena* a, size_t size, size_t align, int tag)`
  — bump normal + contabilidad en la etiqueta. Tag inválido →
  comportamiento de alloc normal SIN contabilizar (el id viene de
  TagReg; fail-visible es que el id nunca es inventado por el host).
  Ídem `GMEM_PoolAllocT`.
- `GMemTagStats { uint64_t allocs; size_t bytes; size_t peak; }`:
  - `allocs`: acumulado desde Init (no se resetea).
  - `bytes`: bytes SERVIDOS con esa etiqueta desde el último
    Reset/Init. **No descuenta Rollback** (semántica SERVIDO,
    documentada; el global bytes_used/peak sí es vivo).
  - `peak`: máximo histórico de `bytes` dentro de un frame (sobrevive
    Reset) = presupuesto por sistema por frame.
- `const GMemTagStats* GMEM_ArenaTagStats(const GMemArena* a, int tag)`
  / ídem Pool. Tag inválido → NULL.

## Semántica de reset/rollback

- `ArenaReset`: tag.bytes = 0 en TODAS las etiquetas; tag.peak y
  tag.allocs se conservan. Coherente con el global (bytes_used = 0,
  peak conservado).
- `ArenaRollback`: NO toca etiquetas (SERVIDO). El oracle documenta
  este comportamiento con un caso explícito.
- `PoolFree` con tag: el tag del bloque no se recuerda (bloques sin
  header); el free descuenta del global. `PoolAllocT` suma a la
  etiqueta al SERVIR. Semétrica SERVIDO coherente.

## Presupuesto (puerta 5)

- Overhead de `AllocT` vs `Alloc`: ≤ 5 ns por alloc (es un índice +
  dos sumas + un max). Medido con GT_Budget en el oráculo.
- Etiquetas en buffer fijo dentro de la struct: cero malloc.

## Oráculo (puerta 4)

`../../../test/gmem/test_gmem_f0.c` (gtest): registro (id estable, duplicado =
mismo id, lleno = error, nombre largo/NULL = error), alloc con tag
actualiza global Y etiqueta, Reset zero bytes y conserva peak/allocs,
Rollback no descuenta (caso documentado), tag stats NULL en inválido,
presupuesto AllocT vs Alloc. Golden de la traza existente NO cambia
(contrato previo intacto): make test completo + ASan/UBSan.
