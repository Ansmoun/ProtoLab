# ESTADO — gshadows (F3 #11, U-10)

Jornada iniciada: 2026-12-18T21:46:14Z (BETA).

## Unidades cerradas

### U-10 — Reclamo y puertas 1-2 (commit a8da543)

- Reclamo anti-colisión en `modulos/REGISTRO-MODULOS.md` con timestamp UTC.
- `docs/REFERENCIAS.md`: id Tech T6 (concepto GPL), Godot G1, bgfx B3 y H2;
  lecciones OMEGA de condición de sombra, bias en pendiente y edge incremental.
- `docs/DISENO.md`: shadow-map Q32, barycentric, bias y recorte honesto antes
  del código.

### U-10 — Puertas 3-7 (BETA 2026-12-18)

- Puerta 3: `src/gshadows.h` v0.1.0 + `src/gshadows_core.c`, C99, depth map
  estático de 1024² × u32 y cero malloc en execution.
- Puerta 4: oráculo gtest **74/74**, fuzz **12k** con modelo fuerza-bruta por
  texel y H2 ×2, golden `tests/golden/mapa_v1.txt`; ASan+UBSan limpio.
- Puerta 5: medido 2026-12-18, 1000 muestras — build 1024²/8 tris
  **0.166933 ms ≤ 2.00 ms**, 4096 tests **0.039700 ms ≤ 0.05 ms**. Bajo ASan
  los budgets son `GT_ASAN report` (método casa).
- Puerta 6: README con ejemplo compilado y ejecutado, decisiones, límites y
  presupuestos.
- Puerta 7: demo `--auto`/`--shot`; dos renders H2 idénticos;
  `demo/captura_final.png` 160×120 + `tests/pixel_oracle.py`
  **PIXEL_ORACLE_OK** (sombra=356, luz=9827, casters=294/272); evidencia en
  `tests/ultima_corrida.log`.
- Integración global: `make verify-solo m=gshadows` descubierta automáticamente
  por `gci/verify.sh`.

### U-14 — Techo F1: 2–3 cascadas (BETA 2026-12-18)

- Núcleo refactorizado a contextos: hasta 3 cfg/map/basis/stats independientes;
  API single-map preservada como wrapper de cascada 0.
- `GSH_SetCascadeCount`, `GSH_ConfigCascade`, `GSH_BuildAll` y consultas por
  índice; golden `tests/golden/cascada_v1.txt` + H2.
- Oráculo actual **99/99**; demo construye **2 cascadas** con la misma captura
  PIXEL_ORACLE_OK. Puente a la puerta 3 con feature techo cubierta.

Pendiente: **puerta 8 — auditoría entre pares de BRAVO**. No se autoaudita.
