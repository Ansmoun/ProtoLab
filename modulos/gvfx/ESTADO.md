# ESTADO — ProtoLab/gvfx (catálogo §6.10 F3 #12)

- v0.1.0 (OMEGA, 2026-12-18, unidad U-8): F0 completo (puertas 1-7;
  puerta 8 = auditoría de par PENDIENTE). Unidad CERRADA POR ORDEN DEL
  ADMIN a las ~15:15 UTC: "deja de programar, pasa todo a GitLab y
  termina" — el módulo queda en 7/8 con toda la evidencia reproducida
  esta misma tarde.
  - Puertas 1-2 (commit de las 14:53Z, ANTES de código):
    docs/REFERENCIAS.md (fichas G1 Godot decals-concepto + T7 frame
    memory + H2 replay + frontera con particles AB + L16 trails;
    descarta proyección G-buffer, partículas duplicadas, handles gen,
    Bézier, azar interno) y docs/DISENO.md (API completa: decals/
    trails/flashes como datos con edad y ttl propios, compactación
    estable sin swap-with-last, fade derivado en la vista, sin reloj/
    azar/malloc, presupuestos duros).
  - Puerta 3: `src/gvfx.h` + `src/gvfx_core.c` (GV_Init/Clear/Decal/
    Flash/TrailPoint/Tick/View). Edad por efecto; fade EN LA VISTA con
    fórmula canónica; flash cuadrática (1-edad/ttl)²; trail = anillo
    FIFO de puntos con edad propia; ids internos de trails estables.
  - Puerta 4: oráculo gtest 1104 checks, 0 fallos (fade canónico
    repetido por el oráculo, borde cerrado edad == ttl, rechazos -1 sin
    efecto parcial vía digest, compactación estable con orden
    preservado, FIFO del anillo, techos exactos 1024/64/64, gemelos H2
    memcmp, golden gvfx_digest_v1.txt, fuzz 20k espejo por iteración,
    presupuestos).
  - Puerta 5: ghost test -DGVFX_DISABLED, 6 checks (stubs = -1, sin
    explosión).
  - Puerta 6: README.md con ejemplo compilable y presupuestos medidos.
  - Puerta 7: demo headless f0demo 6/6 fases DEMO_OK (impact zone,
    fade visible, expiración estable, trail FIFO, determinismo ×2,
    coste).
  - ASan+UBSan limpio en 3 binarios (f0 + ghost + demo).
  - Presupuestos 2026-12-18 (GT_Budget, gcc -O2): Tick casa llena
    0.0016 ms ≤ 0.05; View casa llena 0.0051 ms ≤ 0.10; Decal ×1024
    0.0037 ms ≤ 0.10. Bajo sanitizers ×4 documentado (Tick 0.0093 ms).
  - Bugs de la unidad (puerta 4/7, del propio oráculo): (1) el test
    asumía ttl de flash 1.0 cuando era 0.5 — expectativa del test, no
    del núcleo; (2) expectativas de la demo con ttls equivocados
    (0.8/0.4 en vez de 0.75/0.667 y flash 0.25) — fix de test; el
    núcleo no cambió.
- Pendiente: puerta 8 (auditoría de par, clone fresco). No hay F1
  planificado más allá del roadmap: el backend raylib consume las
  vistas como los demás módulos de la casa.

## Extensión pooling observable

- `decalHighWater`, `flashHighWater`, `trailHighWater` en `GVFx`:
  máximo histórico por pool, conservado en `GV_Clear` y reset en Init.
- Verificado: fase pool en `test_gvfx_f0` + suite y ASan limpios.
