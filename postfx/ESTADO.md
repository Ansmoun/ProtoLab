# ESTADO — ProtoLab/postfx (módulo 18)

- Sesión ALFA 2026-12-15 (inicio 02:51 UTC). Anteriores: Telemetría (14)
  completa, Audio (16) completa — ambas pendientes solo de validación con
  GPU/device real en el laboratorio.
- v0.1.0 — UNIDAD 1 verde: núcleo de decisión de la cadena.
  - `src/rlp.h` + `rlp_core.c`: efectos como datos (intensidad 0..1, peso
    declarado), ORDEN CANÓNICO (el Add inserta en su sitio; un efecto por
    tipo, duplicado = actualización), presupuesto con degradación automática
    (cae primero el de prioridad LOW; a igual prioridad, el de mayor peso —
    apagar uno caro ahorra más), presets de calidad 0-3, compile-out
    `-DRLP_DISABLED`.
  - Peso por defecto por tipo (DECLARADO, verificación en GPU = Fase 3):
    paleta 0.02, cuantizar 0.02, dither 0.03, scanline 0.01, viñeta 0.01.
  - `tests/test_core.c`: **18/18 checks** (detectó en diseño: el enum tenía
    que existir también en modo fantasma — lección ya aprendida en rlt).
  - **Coste medido: 0.000022 ms/Tick** (restricción ≤ 0.01 ms; ~450× de
    margen). Cero malloc. docs/MOTOR.md (dos mundos) ANTES de programar.
  - Pendiente (siguiente unidad): capa fina raylib `rlp_raylib.h` (RT
    ping-pong + shaders GLSL con uniforme de intensidad: paleta/cuantizar,
    dither Bayer 4x4, scanline, viñeta) + demo conmutando en vivo.
