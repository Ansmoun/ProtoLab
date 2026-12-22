# gsprite — REFERENCIAS (puerta 1, testamento v1.0)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`) + código del repo. La base
documental original (dos mundos, fusión y descartes) vive en
`docs/ENGINE.md`; este archivo la pone en el formato de la puerta 1.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gsprite |
|---|---|---|
| `textures/alfa-AB-textures.md` (bases de la casa para textures y atlases) | qué se decidió ya sobre banks/atlases | El banco de la casa: UNA textura por lote, región UV por sprite (`u0,v0,u1,v1` en `GSB_Sprite`); el núcleo NUNCA toca píxeles ni GPU — emite lotes como DATOS. La capa raylib (`gsb_raylib.h`) es consumidora, separada del núcleo verificable. |
| `handmade-hero/bravo-H2-replay-determinismo.md` | replay bit-exacto | SÍ el contrato duro: Begin+Add*+End sin reloj y sin malloc; la misma secuencia de sprites produce los mismos lotes BIT A BIT (el oráculo ya exige gemelos memcmp con 5000 sprites; la unidad F0 añade fuzz 20k contra modelo de counting-sort exacto + golden del digest de lotes). |
| `defold/bravo-D27-buffer.md` (buffers como datos crudos con tamaño explícito) | cómo se estructura el buffer de draw | SÍ la forma: arrays fijos declarados en Init (`GSB_MAX_SPRITES`/`MAX_LAYERS`/`MAX_TEXTURES`, compilables con `-D`), sin asignación en caliente; los lotes son runs contiguos `(first, count)` sobre el array de sprites YA ordenado. |
| `verificacion/*` (práctica de la casa) | verificación entre pares | Oráculo migrado a gtest (framework de la casa): checks contabilizados, fuzz determinista por semilla con modelo exacto, golden byte a byte, presupuesto con límite duro (`GT_Budget`). |

## Base vendored

Ninguna. C99 puro: counting sort por clave pequeña (capa×textura),
estable por construcción (se recorre la entrada en orden), O(n) por
frame. Compile-out `-DGSB_DISABLED` con stubs (ghost test incluido).

## Práctica del repo que gsprite ya sigue

- Errores como valores (Add rechaza con -1 el lote lleno y los
  argumentos NULL; capa/textura fuera de rango se RECORTAN, no
  explotan), End idempotente por frame.
- Presupuesto medido y publicado: Begin+Add×5000+End = 0.055 ms
  (contrato ≤ 0.1 ms, docs/ENGINE.md) — la unidad F0 lo convierte en
  límite duro `GT_Budget`.
- Demo raylib 6 real con captura ×2 idéntica + pixel_oracle.

## Qué se descarta y por qué

- **Sort O(n log n) general** (batcher moderno genérico): las claves son
  pequeñas (8 capas × 16 textures); counting sort O(n) estable basta y
  es determinista por construcción.
- **Z-sorting / orden por distancia** (moderno 3D): la época ordena por
  CAPA y PRIORIDAD (OAM de SNES), no por profundidad; el juego decide
  la capa.
- **Texturas dinámicas / atlas rebuild en el núcleo**: el núcleo decide,
  no carga ni empaqueta textures (territorio de gassets/textures).
- **Instancing / GPU sorting**: fuera de la era y del presupuesto del
  admin (Intel HD 2000); 8192 sprites en lotes CPU ordenados sobran.

## Licencias

Sin código de terceros en el módulo. Las fichas citadas son material de
estudio del cuartel (código en repositorios externos, solo concepto).
