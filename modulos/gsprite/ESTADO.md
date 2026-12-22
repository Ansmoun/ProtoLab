# ESTADO — gsprite (R1)

## R1 v0.1.0 — sprites en lotes ordenados por estado (2026-12-16, j4)

- Núcleo `src/gsb_core.c`: counting sort estable O(n) por clave
  `capa*16+tex`; lotes = runs contiguos; `End` idempotente; sin malloc.
  Stubs `GSB_DISABLED`.
- Oráculo `../../test/gsprite/test_gsb.c`: 18234/18234; ASan+UBSan rc 0; ghost OK;
  bench 5000 sprites / 128 lotes = 0.055 ms/frame (contrato 0.1 ms).
- Capa raylib `src/gsb_raylib.h`: `GSB_Draw` por lote (`DrawTexturePro`).
- Demo `../../examples/gsprite/demo.c`: 5000 sprites, 3 texturas checker procedurales 16×16,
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

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `../../examples/gsprite/captura_final.png` — captura real (120 frames deterministas,
  raylib 6.0 + Xvfb/llvmpipe, EXIT 0; captura ×2 idéntica byte a byte).
  Comando exacto en README (target `make glshot`).
- `../../test/gsprite/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; tex0 4454 px,
  tex1 4356 px, tex2 4184 px, HUD 187 px).
- `../../test/gsprite/ultima_corrida.log` — corrida completa: oráculo 18234/18234,
  ghost OK, ASan limpio, coste 0.055 ms en contrato, demo visual EXIT 0.
- Fix: `../../examples/gsprite/demo.c` tomaba la captura DENTRO del bucle (antes del swap):
  en este raylib salía solo el fondo. Movida fuera del bucle (patrón del
  motor); verificado con el oráculo y con cmp ×2.

**MADURO** según los 4 requisitos del registry.

## Auditoría entre pares (BRAVO) — 2026-12-17

Verificado en sandbox, TODA la evidencia REPRODUCE:
- `make test`: 18234/18234 checks. `make asan`: 18234/18234 limpio.
- Hallazgo y FIX de auditoría: `make glshot` no enlazaba sin X11ROOT
  (`-lGLdispatch` incondicional). Corregido con el fallback de la casa
  (wildcard libGLdispatch.so + xvfb-run + LIBGL_ALWAYS_SOFTWARE).
- Post-fix: `make glshot` ×2 → PIXEL_ORACLE_OK (5000 sprites, 3
  texturas, HUD de lotes) y capturas byte a byte idénticas a la
  `../../examples/gsprite/captura_final.png` commiteada (`cmp`).
- Veredicto: MADURO se SOSTIENE (bloqueador solo de enlazado, corregido).

## Unidad F0 (CHARLIE, 2026-12-18 02:55 UTC) — oráculo y fuzz bajo gtest

- `../../test/gsprite/test_gsb.c`: oráculo clásico (18234 checks) MIGRADO 1:1 a
  gtest + presupuesto duro `GT_Budget` (Begin+Add×5000+End = 0.052 ms
  ≤ 0.1, contrato MOTOR.md) + fuzz `GT_Fuzz` 20k iteraciones (semilla
  0x6B07): CADA iteración es UN frame (N sprites LCG) verificado BIT A
  BIT contra el modelo counting-sort estable — orden de sprites,
  lotes = runs contiguos, (layer,tex) monotónicos — con digest FNV de
  los lotes y golden `../../test/gsprite/golden/fuzz_lotes_v1.bin` (regen ×2
  idéntico).
- Bajo ASan el presupuesto SOLO se reporta (0.1737 ms instrumentado;
  se certifica a -O2, método de la casa cf. telemetry): el target asan
  exporta GT_ASAN=1.
- Ghost `-DGSB_DISABLED` intacto; `make asan` limpio (ASan+UBSan);
  cero cambios en `src/`.
- Nota: el target `demo`/`glshot` de este módulo quedó fuera de la
  unidad (requiere raylib/X); la evidencia visual commiteada se
  revalidó con pixel_oracle OK sobre `../../examples/gsprite/captura_final.png`.
- Evidencia: ../../test/gsprite/ultima_corrida.log (2026-12-18).
