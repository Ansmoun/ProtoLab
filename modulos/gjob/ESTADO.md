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
