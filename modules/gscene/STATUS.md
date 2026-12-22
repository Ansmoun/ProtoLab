# ESTADO — gscene

- U-9 (2026-12-21T23:03:47Z): reclamo VIBE; puertas 1-2 documentadas en
  commit `f8c5704`.
- Núcleo C99 v0.2.0: `src/gscene_core.c`, `src/gscene_snapshot.c` y `src/gscene_ui.c`;
  API pública en `src/gscene.h`; depende de la API pública de `gmath`.
- Implementación y evidencia anteriores: commit `ac5511d`.
- Extensión UI 3D, spawn y demo visual: commit `a0e2523`.
- Oráculo: `make test` = **284 checks, 0 fallos**, incluye fuzz determinista
  de 10.000 casos, golden de snapshot y golden de proyección UI.
- Demo visual: `make shot` genera `../../examples/gscene/captura_final.png` (640x360) y
  `../../test/gscene/pixel_oracle.py` = **13 checks OK, PIXEL_ORACLE_OK**. La escena
  muestra un cuadrado plano y un menú 3D inclinado/rotado/deformado.
- Sanitizers: `make asan` = **284 checks, 0 fallos**, ASan/UBSan limpio;
  también ejecuta la demo visual y su oráculo.
- Presupuesto nativo 2026-12-22: 200 frames con 32 nodos = 0.36–0.40 ms
  (CPU, sin GPU), límite 100 ms; bajo ASan ≈5.05 ms, dentro del límite.
- Estado: **F0 EN CURSO**. La demo visual ya existe; faltan auditoría entre
  pares y lectura primaria de las referencias UI señaladas en
  `docs/REFERENCIAS.md`. No se declara MADURO.
- Análisis de motores y gaps: `docs/MOTOR-GRAFICO.md`.
- Evidencia: `../../test/gscene/ultima_corrida.log`, `golden/gscene_snapshot.bin` y
  `golden/gscene_ui_projection.bin`.
