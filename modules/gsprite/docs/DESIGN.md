# gsprite — DISEÑO (puerta 2, testamento v1.0)

Contrato verificable del módulo. El PORQUÉ vive en `docs/ENGINE.md` y
`docs/REFERENCES.md`; la fuente de verdad de la API es `src/gsb.h`.
Este documento se escribió ANTES de la unidad de verificación F0
(migración del oráculo y fuzz a gtest).

## API pública (headers finales — `src/gsb.h`, 9 símbolos)

- Vida: `GSB_Init(GSB_Batcher*)` (capacidades fijas por `-D`:
  GSB_MAX_SPRITES 8192, GSB_MAX_LAYERS 8, GSB_MAX_TEXTURES 16).
- Por frame: `GSB_Begin(b)` (descarta el frame anterior),
  `GSB_Add(b, const GSB_Sprite*) → índice | -1` (lleno o argumento
  malo; capa/textura fuera de rango se RECORTAN; no ordena),
  `GSB_End(b)` (counting sort estable O(n) + lotes; idempotente por
  frame).
- Consulta: `GSB_BatchCount(b)`, `GSB_BatchAt(b, i) → const GSB_Batch* |
  NULL`, `GSB_SpriteAt(b, orderedIdx) → const GSB_Sprite* | NULL`.
- Tipos: `GSB_Sprite{x, y, w, h, u0,v0,u1,v1, layer, tex, flip}`,
  `GSB_Batch{layer, tex, first, count}` (run contiguo).
- Compile-out: `-DGSB_DISABLED` (stubs vacíos, ghost test).

## Estructuras de datos

- `GSB_Batcher` estático por parte del consumidor: sprites del frame en
  orden de inserción + `seq[]` (índice original, desempate) + lotes
  (máx 8×16 runs) + `sorted`. CERO malloc tras Init (el sort usa
  buffers estáticos del módulo: una sola hebra dueña, como todo el
  motor).

## Máquina de estados del frame

1. `GSB_Begin`: n=0, nb=0 (idempotente si se llama dos veces).
2. `GSB_Add`: copia el sprite, recorta capa/textura al rango, guarda
   seq; rechaza con -1 si lleno o b/s NULL.
3. `GSB_End` (primera vez del frame): counting sort por clave
   layer*16+tex — dos pasadas de conteo + colocación estable (i asc),
   una pasada de vuelta; luego lotes = runs contiguos de (layer, tex).
4. Consultas solo LEEN el último End.

## Códigos de error

`-1` de `GSB_Add` (lote lleno, b o s NULL); NULL de las consultas fuera
de rango; recorte silencioso de layer/tex (dato fuera de rango NO es
error: es la capa/textura máxima). End/Begin NULL-safe.

## Límites

- 8192 sprites, 8 capas, 16 textures por frame (compilables con -D).
- Sin rotación (solo flip X/Y), sin blending por sprite (el lote es la
  unidad de estado), sin textures dinámicas.

## Determinismo (contrato §4.2 verificado)

- Misma secuencia de Add → mismos lotes y mismo orden BIT A BIT
  (gemelos memcmp con 5000 sprites en el oráculo; F0: fuzz 20k contra
  modelo de counting-sort exacto + golden del digest de lotes).
- Cero reloj, cero RNG en el núcleo.

## Presupuesto (puerta 5, límite duro en el oráculo)

- Begin + Add×5000 + End ≤ 0.1 ms (GT_Budget; medido 0.055 ms/frame a
  -O2, docs/ENGINE.md — margen ~2x, holgura documentada bajo ASan).

## Verificación (puerta 4 de esta unidad)

- Oráculo clásico (18234 checks: vacío, lotes exactos por (capa, tex),
  orden estable de empates, recorte de rango, End idempotente, lleno,
  determinismo ×2 con 5000 sprites) MIGRADO 1:1 a gtest.
- Fuzz `GT_Fuzz` 20k iteraciones LCG con modelo EXACTO del counting
  sort: sprites aleatorios (capa/tex/coordenadas), lotes (número,
  (layer,tex,first,count)) y orden de sprites comparados contra el
  modelo estable; digest FNV de los lotes con golden byte a byte.
- ASan+UBSan sobre oráculo y fuzz; ghost test intacto; `make test` =
  oráculo + fuzz en un comando.
