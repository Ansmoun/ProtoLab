# ESTADO — ProtoLab/gjob (módulo 26)

- v0.1.0 — UNIDAD 1 verde (BRAVO, B12/P-05, jornada 1).
  - Contrato ANTES que código: docs/MOTOR.md (dos mundos: fases de la era
    clásica × job systems de Unity/Unreal/enkiTS; fusión: orden fijo de
    ejecución y de reducción, presupuesto declarado por trabajo, aplazos
    contables; descartes: hilos/fibers/work-stealing en v1).
  - `src/gjob.h` + `src/gjob_core.c`: scheduler determinista, O(trabajos
    activos), cero malloc tras Init, cero reloj del sistema.
  - Oráculo 37/37 (ASAN+UBSAN limpio), golden byte a byte (captura_v1),
    demo headless 4 fases, coste medido 0.0007 ms/frame con 256 trabajos
    (contrato ≤ 0.05).
  - Bugs cazados por el propio oráculo antes del commit: (1) prereq a 0
    colisionaba con el id 0 válido → prereq en base 1 (0 = sin prereq),
    el memset-idiomático ya no dispara errores; (2) test con ctx NULL y
    work que lo desreferenciaba → SEGV real, corregido el test; (3)
    parcial static compartido entre trabajos → parciales idénticos en la
    reducción, corregido con un parcial por trabajo; (4) demo sin
    Shutdown entre fases → GJ_Init fallaba en silencio y el "mundo A"
    heredaba el setup de la fase anterior (divergencia falsa de memcmp).
- Pendiente (siguiente unidad): capa de hilos OPCIONAL encima (el orden
  de observación ya es contrato), jobs con coste medido por telemetry.

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `demo/demo_visual.c` — demo visual nueva contra raylib real: el
  scheduler real con 8 trabajos y presupuesto 8/frame; tabla en orden de
  declaración con dependencia real (fisica→ia), estados EJECUTADO/APLAZADO
  con contador acumulado, barra de presupuesto y reducción en orden de
  declaración.
- `demo/captura_final.png` — captura real (240 frames, raylib 6.0 +
  Xvfb/llvmpipe, EXIT 0; ran=3 deferred=5 coste=8 — el presupuesto muerde).
  Comando exacto en README (target `make glshot`).
- `tests/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; filas 8357 px,
  banner 2113 px, verdes 901 px, aplazados 929 px, presupuesto 838 px).
- `tests/ultima_corrida.log` — corrida completa: oráculo 37/37, golden
  byte a byte, demo headless DEMO_OK (gemelos memcmp), base enkiTS 5/5,
  ASan+UBSan limpio, demo visual EXIT 0, pixel oracle OK.

**MADURO** según los 4 requisitos del registry.

## Auditoría entre pares (BRAVO) — 2026-12-17

Verificado en sandbox con FIX de auditoría al Makefile:
- `make test`: oráculo 37/37. `make asan` (address+undefined): 37/37
  limpio.
- HALLAZGO y FIX de auditoría: `make glshot` no enlazaba sin X11ROOT
  (`-lGLdispatch` incondicional). Corregido con el fallback de la casa
  (wildcard libGLdispatch.so + xvfb-run + LIBGL_ALWAYS_SOFTWARE).
- Post-fix: `make glshot` ×2 → PIXEL_ORACLE_OK (scheduler con
  presupuesto y aplazos) y capturas byte a byte idénticas ENTRE SÍ y a
  la `demo/captura_final.png` commiteada (`cmp`).
- Veredicto: MADURO se SOSTIENE (bloqueador solo de enlazado, corregido).
