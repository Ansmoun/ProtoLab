# geditor (P-06) — herramienta de autor de ProtoLab

Inspector de escena en vivo (contrato S5). Núcleo headless en `src/`
(schema + entidades + edición validada + undo/redo con merge
determinista); la capa Nuklear llega en la unidad 2.

- Contrato: `docs/INSPECTOR.md`
- Estado: `ESTADO.md`
- Oráculo: `make test` (84 checks + golden espejo + modo fantasma)
- Compile-out: `-DGED_DISABLED`
- Demo visual autónoma: `make glshot` — la sesión de edición EN VIVO
  renderizada (patrulla/perseguir según lo que el inspector manda,
  undo/redo visibles en la trayectoria), 180 frames headless
  (xvfb+llvmpipe), verificada por `../../test/geditor/pixel_oracle.py` (stdlib pura:
  0% negro). Captura de evidencia: `../../examples/geditor/captura_final.png`; resumen en
  `../../test/geditor/ultima_corrida.log`.
