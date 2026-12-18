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
  (xvfb+llvmpipe), verificada por `tests/pixel_oracle.py` (stdlib pura:
  0% negro). Captura de evidencia: `demo/captura_final.png`; resumen en
  `tests/ultima_corrida.log`.

## Presupuesto (pase F0, medido 2026-12-18, -O2, límite duro en
## tests/test_f0.c; bajo ASan los límites van x10)

- `GED_SetFloat` (op de editor con undo): **0.000010 ms/op** (límite
  0.001 ms/op; 1M sets, 32 entidades).
- `GED_Undo` con merge: **0.000001 ms/op** (límite 0.001; 100k undos).
- `GED_SaveText` 32 entidades: **0.017 ms** (límite 0.5).
- `GED_LoadText`: **0.021 ms** (límite 0.5; carga atómica).
- Reparent + `GED_TreeAt` (32 entidades, 3 niveles): **0.002 ms**
  (límite 0.05).

Oráculo F0: 20 checks + golden de invariantes sin timings (FNV
4196123511, 3 corridas idénticas, idéntico bajo ASan/UBSan); suite
íntegra 161+148+340+80 checks + fantasmas + runtime golden/A-B.
Referencias y diseño del pase F0: docs/REFERENCIAS.md, docs/DISENO.md.
