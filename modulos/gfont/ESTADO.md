# ESTADO — gfont (U-13, DELTA · BRAVO ProtoLab)

Rama: `vibe/gfont-c100f5`. Ficha libre verificada en main y ramas remotas.
Inicio del reclamo: 2026-12-18T21:44:37Z.

## Puertas 1-2 — REFERENCIAS + DISEÑO

- `docs/REFERENCIAS.md`: raylib `rtext` y stb v1.28 contra commit
  `2b48faf`, más las 11 fichas de motor del roadmap. Adopciones y
  descartes con citas; límites de fuentes hostiles declarados.
- `docs/DISENO.md`: API final, atlas, UTF-8, kerning propio, validación,
  determinismo, verificación y límites. Escrito antes del header y del núcleo.
- Commits: `79b8b2c` reclamo, `bb22100` puertas 1-2.

## Puerta 3 — SISTEMA

- `src/gfont.h` v0.1.0: contexto opaco, `GF_Create/GF_Destroy`, atlas,
  métricas, measure, layout y draw.
- `src/gfont_core.c`: TTF glyf validada, atlas 512×512 de hasta 256 glifos,
  `.notdef` siempre disponible, UTF-8 estricto, kern legacy format 0 con
  hasta 512 pares ordenados, layout/draw sin malloc.
- Base vendored: `src/vendor/stb_truetype.h` v1.28, dominio público.

## Puerta 4 — VERIFICACIÓN

- Oráculo gtest: **85/85** checks nativos; 83/83 bajo ASan porque los dos
  presupuestos se reportan sin certificar timing.
- Fuzz gtest: **12 000** textos binarios LCG con decodificador y layout
  espejo, caps, determinismo y draws A/B; golden `fuzz_layout_v1.bin`.
- Goldens: `layout_v1.bin` (placements) y `metrics_v1.txt` (métricas+hash
  del atlas), regenerados y comparados byte a byte.
- Bug cazado y regresión: la validación inicial no revisaba todo el
  directorio de tablas; un offset corrupto en una tabla no requerida pasaba
  el validador.
  Fix: validación de los 64 registros posibles antes de cualquier lookup;
  test `offset de tabla fuera de buffer = FORMAT`.
- ASan+UBSan limpio en oráculo, fuzz y demo.

## Puerta 5 — RENDIMIENTO (medido 2026-12-18, gcc -O2, 1000 muestras)

- Layout 64 glifos: **0.000613 ms ≤ 0.05 ms**.
- Draw 64 glifos a 2048×128: **0.024324 ms ≤ 0.10 ms**.
- ASan solo reporte: 0.005547 ms y 0.121047 ms; certificación nativa arriba.

## Puerta 6 — DOCUMENTACIÓN

- README con ejemplo completo que compila y comandos de verificación.
- Límites, licencias, presupuesto con fecha y evidencia enlazados.
- `CREDITS.md` raíz actualizado con stb_truetype v1.28.

## Puerta 7 — DEMO + EVIDENCIA

- `demo/demo_gfont.c`: `--auto` = **DEMO_OK 10/10**; `--shot` genera PNG
  software 640×360 con texto real y atlas visible.
- H2 dentro de cada proceso: dos contexts/render = bytes idénticos; dos
  procesos `make shot` repiten `PIXEL_ORACLE_OK`.
- `tests/pixel_oracle.py`: **8/8 checks**, `PIXEL_ORACLE_OK`.
- `tests/ultima_corrida.log`: 2026-12-18T22:00:55Z con test, ASan, demo y
  shots repetidos con comparación byte a byte entre procesos.
- `make verify-solo m=gfont`: **1/1 verdes**.

## Puerta 8 — AUDITORÍA ENTRE PARES

**PENDIENTE de BETA.** No se autoaudita. La evidencia está commiteada para
reproducción en clone fresco: `make test`, `make asan`, `make demo`,
`make shot` y goldens.

## Siguiente

BETA reproduce la evidencia y firma o degrada la puerta 8. Mientras tanto no
se marca 8/8 en el registry.
