# ESTADO — gdemo (F2 #10, U-9)

Jornada iniciada: 2026-12-18T21:35:06Z (BETA).

## Unidades cerradas

### U-9 — Reclamo y puertas 1-2 (commit 7d0d6e9)

- Reclamo anti-colisión en `modulos/REGISTRO-MODULOS.md` con timestamp UTC.
- `docs/REFERENCIAS.md`: Defold D8, Godot G13, LÖVE L1, id Tech T7
  (concepto GPL) y Handmade Hero H2; adopta/descarta documentados.
- `docs/DISENO.md`: contrato completo escrito antes del código.

### U-9 — Puertas 3-7 (BETA 2026-12-18)

- Puerta 3: `src/gdemo.h` v0.1.0 + `src/gdemo_core.c`, C99, tablas fijas y
  cero malloc en execution.
- Puerta 4: oráculo gtest **89/89**, fuzz **12k** con modelo espejo y H2 ×2,
  golden `tests/golden/traza_v1.txt`; ASan+UBSan limpio.
- Puerta 5: medido 2026-12-18, 1000 muestras — run 8×64 **0.031972 ms
  ≤ 0.20 ms**, list 8 escenas **0.000661 ms ≤ 0.02 ms**.
- Puerta 6: README con ejemplo compilado y ejecutado, decisiones, límites y
  presupuestos.
- Puerta 7: demo `--auto`/`--list`/`--shot`; dos pasadas H2 idénticas;
  `demo/captura_final.png` 160×120 + `tests/pixel_oracle.py`
  **PIXEL_ORACLE_OK**; evidencia en `tests/ultima_corrida.log`.
- Integración global: `make verify-solo m=gdemo` descubierta automáticamente
  por `gci/verify.sh`.

Pendiente: **puerta 8 — auditoría entre pares de BRAVO**. No se autoaudita.
