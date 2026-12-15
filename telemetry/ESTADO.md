# ESTADO — ProtoLab/telemetry (módulo 14)

- **Sesión iniciada 2026-12-15 02:51 UTC** (jornada 5 h; cierre 06:51 UTC).
- v0.1.0 — UNIDAD 1 verde: núcleo + oráculo + modo fantasma.
  - `src/rlt.h` API pública (contrato antes que implementación): scopes
    anidables (pila fija 16), contadores, gauges, presupuestos global y por
    canal, historia en anillo 128, lectura O(1), captura determinista +
    checksum FNV-1a, reloj INYECTABLE, compile-out con `-DRLT_DISABLED`.
  - `tests/test_core.c`: **30/30 checks ok** (reloj inyectado; detectó 2 bugs
    reales antes del commit: scopes colgados se descartaban en FrameEnd en
    vez de cerrarse con su tiempo, e índices del anillo).
  - Oráculo: `tests/oracle.c` guion fijo de 8 frames → `tests/golden/
    captura_v1.txt`, diff byte a byte verificado 2×.
  - **Coste medido: 0.0035 ms/frame con 16 canales** (restricción declarada
    ≤ 0.05 ms; 14× de margen; 2000 frames en sandbox). Zero malloc.
  - Modo fantasma: mismo consumidor compila y corre con `-DRLT_DISABLED`
    (0 canales, 0 checksum) — verificado también compilando el propio núcleo.
  - docs/MOTOR.md: dos mundos (Tracy/Remotery/Unity-Unreal/ImGui ×
    r_speeds/showturtle/contadores de época) con la tabla de fusión, lo
    adoptado/descartado y límites honestos. Escrita ANTES de programar.
- Pendiente (siguiente unidad): capa fina raylib (`rlt_raylib.h` overlay con
  escalones de calidad 0-3) + demo "la fábrica" + captura PNG del demo.
- v0.2.0 — UNIDAD 2 verde: capa fina raylib + demo "la fábrica".
  - `src/rlt_raylib.h`: overlay solo-lectura del núcleo con escalones de
    calidad 0-3 (parametrizado), barras de presupuesto en rojo al pasarse
    (stat de Unreal) y sparklines de historia (ImGui), F1 cicla en vivo.
    Validado contra stub de raylib: compila, enlaza y corre headless.
  - `demo/demo.c` "la fábrica": 4 subsistemas con trabajo real de CPU
    (spin calibrado), curvas de carga, F1 escalon / F2 pico de IA (over
    en vivo) / F3 pausa / F4 captura CSV / F5 física ligera; `--shot` para
    captura PNG. Compilación verificada contra stub (el binario real exige
    el entorno raylib del laboratorio, como rlight).
  - docs/API.md: referencia completa con convenciones de coste, formato de
    captura, errores comunes y las 6 decisiones de diseño con su porqué.

