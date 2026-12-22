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
- `../../examples/gjob/demo_visual.c` — demo visual nueva contra raylib real: el
  scheduler real con 8 trabajos y presupuesto 8/frame; tabla en orden de
  declaración con dependencia real (fisica→ia), estados EJECUTADO/APLAZADO
  con contador acumulado, barra de presupuesto y reducción en orden de
  declaración.
- `../../examples/gjob/captura_final.png` — captura real (240 frames, raylib 6.0 +
  Xvfb/llvmpipe, EXIT 0; ran=3 deferred=5 coste=8 — el presupuesto muerde).
  Comando exacto en README (target `make glshot`).
- `../../test/gjob/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; filas 8357 px,
  banner 2113 px, verdes 901 px, aplazados 929 px, presupuesto 838 px).
- `../../test/gjob/ultima_corrida.log` — corrida completa: oráculo 37/37, golden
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
  la `../../examples/gjob/captura_final.png` commiteada (`cmp`).
- Veredicto: MADURO se SOSTIENE (bloqueador solo de enlazado, corregido).

## Unidad F0 (8 puertas, testamento v1.0) — CHARLIE 2026-12-18

**U-F0.1 — puertas 1-2 en formato nuevo.** `docs/REFERENCIAS.md` (fichas
cuartel D36/D20 de Defold jobs — presupuesto por frame, callbacks en
main, handles con generación; G39/G14 de Godot WorkerThreadPool; H2 de
handmade-hero — determinismo; práctica de verificación de la casa;
adopta/descarta con citas; enkiTS zlib vendored como contraste) y
`docs/DISENO.md` (API completa 20 símbolos, máquina de estados del
frame, errores, límites, determinismo por contrato, presupuesto, plan de
verificación) ANTES del código.

**U-F0.2 — oráculo migrado a gtest + fuzz + BUG cazado.**
`../../test/gjob/test_gjob.c` reescrito sobre GTTester: los 37 checks del oráculo
clásico migrados 1:1 + fuzz determinista 20k ops LCG con modelo exacto
del scheduler verificado por frame (stats exactas, orden de ejecución =
declaración, prereq satisfecho antes que el hijo, reduce solo ejecutados
en orden de declaración, deferredTotal delta exacto por trabajo y GLOBAL
= suma por-trabajo, define-dentro-del-frame = ARG, re-Init sin estado
rancio) + golden byte a byte `../../test/gjob/golden/fuzz_estado_v1.bin` (regen
×2 idéntica, sha256 b924e7e4...) + presupuesto GT_Budget duro: RunAll de
256 trabajos = 0.0006 ms ≤ 0.05 (0.0024 ASan), medido 2026-12-18.

**BUG (puerta 4, regresión en fuzz invariantes 59/60):**
`GJStats.deferredTotal` documentado pero nunca actualizado (campo muerto
que telemetry consumiría) + `Init` sin limpiar `g_stats` (rancio entre
re-Init). Fix en `gjob_core.c` (acumular aplazamiento global; Init a
cero). Sin cambios de API ni de formato de estado.

Evidencia `../../test/gjob/ultima_corrida.log` (2026-12-18): oráculo gtest 298/298
(37 clásicos 1:1 + fuzz + golden + presupuesto + banco), ASan+UBSan
limpio, demo headless DEMO_OK (gemelos memcmp), golden de captura byte a
byte, pixel_oracle PIXEL_ORACLE_OK sobre la captura commiteada.
Pendiente: puerta 8 (auditoría entre pares).
