# ESTADO — gsprite (R1)

## R1 v0.1.0 — sprites en lotes ordenados por estado (2026-12-16, j4)

- Núcleo `src/gsb_core.c`: counting sort estable O(n) por clave
  `capa*16+tex`; lotes = runs contiguos; `End` idempotente; sin malloc.
  Stubs `GSB_DISABLED`.
- Oráculo `tests/test_gsb.c`: 18234/18234; ASan+UBSan rc 0; ghost OK;
  bench 5000 sprites / 128 lotes = 0.055 ms/frame (contrato 0.1 ms).
- Capa raylib `src/gsb_raylib.h`: `GSB_Draw` por lote (`DrawTexturePro`).
- Demo `demo/demo.c`: 5000 sprites, 3 texturas checker procedurales 16×16,
  senos deterministas cuantizados a rejilla de 8 px, paso fijo 60 Hz,
  `--shot` con `TakeScreenshot` ANTES de `EndDrawing`, HUD con nº lotes.
  Captura ×2 `cmp` byte a byte OK; histograma: 3 paletas dominantes
  (verde 120,200,90 / ámbar 110,200,240 / azul 240,150,120 — con el swap
  R↔B del readback RLSW) + oscuro 32,22,20.
- Diseño en `docs/MOTOR.md` (escrito antes del código).

## Lecciones de la demo (RLSW)

1. Cargar texturas ANTES de `InitWindow` no tiene GL listo: quedan con
   id=0 y `GSB_Draw` salta los lotes (warning "GPU is not ready").
2. El rasterizador de RLSW mezcla texels con ciertos valores enteros de
   posición (precisión float de su transform): la demo cuantiza el
   movimiento a rejilla de 8 px para captura verificable. En GPU real
   no ocurre.
