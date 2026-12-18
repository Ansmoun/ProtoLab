# ESTADO — gscene (F4 #16, U-11)

Jornada iniciada: 2026-12-18T21:51:57Z (BETA).

## Unidades cerradas

### U-11 — Reclamo y puertas 1-2 (commit f2fcabf)

- Reclamo anti-colisión en `modulos/REGISTRO-MODULOS.md` con timestamp UTC.
- `docs/REFERENCIAS.md`: Godot G30/G3, Handmade Hero H2 y lecciones OMEGA
  (parent=-1, lookup denso, stats sin doble descuento).
- `docs/DISENO.md`: 64 nodos, TRS/world matrices, attach genérico y walk
  preorder antes del código.

### U-11 — Puertas 3-7 (BETA 2026-12-18)

- Puerta 3: `src/gscene.h` v0.1.0 + `src/gscene_core.c`, C99, tablas fijas y
  cero malloc en toda la API.
- Puerta 4: oráculo gtest **132/132**, fuzz **12k** con modelo doble de
  world/walk y H2 ×2, golden `tests/golden/nodos_v1.txt`; ASan+UBSan limpio.
- Puerta 5: medido 2026-12-18, 1000 muestras — 64 AddNode **0.002120 ms
  ≤ 0.05 ms**, GetWorld cadena 64 **0.000895 ms ≤ 0.02 ms**, Walk 64
  **0.001868 ms ≤ 0.05 ms**. Bajo ASan: `GT_ASAN report` (método casa).
- Puerta 6: README con ejemplo compilado y ejecutado, decisiones, límites y
  presupuestos.
- Puerta 7: demo `--auto`/`--shot`; dos renders H2 idénticos;
  `demo/captura_final.png` 160×120 + `tests/pixel_oracle.py`
  **PIXEL_ORACLE_OK** (links=96, huesos=42, arma=49, camara=49); evidencia en
  `tests/ultima_corrida.log`.
- Integración global: `make verify-solo m=gscene` descubierta automáticamente
  por `gci/verify.sh`.

### U-12 — Techo F4: notificación dirty (BETA 2026-12-18)

- Bitmask de 64 bits; `AddNode` marca el nodo nuevo y `SetLocal`/`SetParent`
  marcan nodo + descendientes.
- `GSC_IsDirty`, `GSC_ClearDirty` (nodo individual) y `GSC_ClearAllDirty`.
- `GetWorld`/`Walk` no limpian flags; oráculo actual **151/151** y fuzz
  verifican subárbol y limpieza. Puente a la puerta 3 con feature techo cubierta.

Pendiente: **puerta 8 — auditoría entre pares de BRAVO**. No se autoaudita.
