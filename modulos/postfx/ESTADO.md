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
  - `../../test/postfx/test_core.c`: **18/18 checks** (detectó en diseño: el enum tenía
    que existir también en modo fantasma — lección ya aprendida en rlt).
  - **Coste medido: 0.000022 ms/Tick** (restricción ≤ 0.01 ms; ~450× de
    margen). Cero malloc. docs/MOTOR.md (dos mundos) ANTES de programar.
  - Pendiente (siguiente unidad): capa fina raylib `rlp_raylib.h` (RT
    ping-pong + shaders GLSL con uniforme de intensidad: paleta/cuantizar,
    dither Bayer 4x4, scanline, viñeta) + demo conmutando en vivo.
- v0.2.0 — UNIDAD 2 verde: capa fina raylib + demo "la cantina".
  - `src/rlp_raylib.h`: 5 shaders GLSL 330 escritos para el módulo (mínimos,
    con uniforme de intensidad): cuantización (8..48 niveles por intensidad),
    dither Bayer 4x4 ANTES de cuantizar (la época: sin él, bandas), paleta
    4-bit VGA, scanlines con grosor paramétrico, viñeta radial. RT ping-pong
    (N efectos = N pases, como Godot/Bevy); la cadena activa la dicta el
    núcleo y la capa solo la aplica.
  - `../../examples/postfx/demo.c` "la cantina": escena en movimiento tras la cadena, F1-F5
    toggles por efecto, F6 escalón de calidad, F7 ciclo de presupuesto (la
    degradación automática se VE al recortar el presupuesto); el demo se
    mide con Telemetría (14) por su API pública (dependencia declarada).
  - Validado contra stub con RT/shaders: compila sin warnings, corre y
    captura; `make test` 18/18.
  - Pendiente (modo cierre del módulo): verificación visual de los shaders
    y de los pesos de coste con GPU real (laboratorio), como en los otros.
- v0.3.0 — UNIDAD 3 verde: docs/ROADMAP.md + madurez declarada (abajo).

## Estado de madurez del módulo (regla de la orden admin)

- Oráculo en verde: **SÍ** (18/18 checks con números exactos + modo fantasma).
- Parametrización probada: **SÍ** (intensidad por efecto, presupuesto con
  degradación, presets 0-3, toggles en vivo — todo con test).
- Doc al día: **SÍ** (MOTOR dos-mundos antes del código, ROADMAP, README).
- Demo sólida: **SÍ con raylib 6 real (RLSW software + Xvfb)** — ver
  DOBLE PASADA abajo, con UN bloqueo técnico REAL y específico.

## DOBLE PASADA (orden COORD U56/U57) — con números

- Setup U56 ejecutado (raylib 6.2 real RLSW + Xvfb).
- PRIMERA pasada (headless): oráculo completo re-corrido — **18/18
  checks**, ghost ok, **coste 0.000021 ms/Tick** (contrato ≤ 0.01).
- SEGUNDA pasada (raylib real): demo `--shot --frames 240` corre limpia
  (EXIT 0) y captura verificada por análisis de píxeles (escena de la
  cantina + overlay presentes). Ajustes: FLAG_VSYNC_HINT quitado (mismo
  segfault software que en Cámara/Telemetría), `<stdlib.h>` y `<math.h>`.
- **BLOQUEO REAL específico (no de entorno genérico)**: el renderer
  software RLSW reporta `GLSL: Not supported` — los 5 shaders GLSL 330 del
  módulo NO pueden compilarse ni medirse aquí (la demo corre porque la
  cadena de efectos está apagada por defecto y el camino sin shader es el
  diseñado). La verificación de shaders/pesos exige GPU con GLSL: acción
  para el COORD/admin en el laboratorio (`make demo`, F1-F5).
- Re-lectura contra la doc: API usada = API docada; orden canónico y
  presupuestos respetados; dependencia declarada (Telemetría por API).


ACUSE [R01] (ALFA) - 2026-12-15 ~03:50 UTC - visto [P01]/[P02] - doble pasada hecha y documentada arriba: 18/18, coste 0.000021 ms/Tick; demo real EXIT 0; GLSL no soportado por RLSW (bloqueo real para shaders)

## Unidad v0.5.0 — M3-4: cadena declarativa con TOGGLE en vivo + bloom

- `RLP_BLOOM` (6º tipo, peso declarado 0.15 = pase caro): la capa de
  decisión ya lo gestiona (declaración, presupuesto, sacrificio PRI_LOW,
  toggle). El BACKEND aún no aplica su shader — `rlp_raylib.h` salta el
  pase si `sh.id == 0` (limitación RLSW sin GLSL, documentada); la
  paridad visual de bloom queda PENDIENTE de GPU real.
- `RLP_SetActive(eff, on)` (M3-4): toggle EN VIVO del host — apagar a
  mano no toca intensidad ni presupuesto; el efecto vuelve sin
  re-declararlo. Nuevo campo `on` en `RLP_Eff` (`RLP_Add` declara on=1).
- Oráculo: +10 checks en `test_core.c` (28/28): toggle off→1 activo,
  intensidad intacta, on→2 activos; presupuesto 0.10 mata al bloom
  (0.15 > 0.10) y salva la viñeta; toggle gana al presupuesto
  (BudgetUsed 0.01 medido en ambos sentidos); cadena ×2 idéntica.
  Frame 26/0, fantasmas ok, ASan limpio, coste 0.000022 ms/Tick.

## Unidad v0.4.0 — capa FRAME (contrato S2, ficha alfa-S2)

- Nueva capa sobre el núcleo de decisión: `src/rlpf.h` + `src/rlpf_core.c`
  (C99 puro, cero malloc, cero relojes). Decide CUÁNDO y CON QUÉ
  RECURSOS corre el post-proceso; el núcleo RLP (v0.3.0) sigue decidiendo QUÉ.
- Hooks por punto del frame (PRE/POST_OPAQUE, PRE/POST_TRANSPARENT,
  FINAL; default FINAL = época PS2), recursos on-demand
  (screen/depth/histórico solo si un efecto activo los pide), ping-pong
  contable, TONEMAP final fijo en Q8 (LINEAR/REINHARDT/FILMIC,
  determinista). Contrato completo: `docs/FRAME.md`.
- Oráculo: **26/0** (`test_frame.c`, incluye espejo golden de 3 frames) +
  fantasma de la capa (`ghost_frame.c`, ok). `make test` íntegro: núcleo
  18/18, ambos fantasmas ok, frame 26/0. ASan limpio.
- Fricción medida: (1) `RLP_Get` indexa por ranura de TIPO y la capa
  v0.3.0 (`rlp_raylib.h`) acota su bucle con `RLP_N()` — funciona solo con
  tipos contiguos bajos; alineación pendiente (nota en FRAME.md §9).
  (2) Golden regenerado 1 vez tras corregir el recorrido de ranuras
  (blits 2→3 en el escenario; píxeles intactos). (3) RLSW sigue sin
  GLSL: la verificación de shaders sigue bloqueada para GPU real.
- ACUSE [R02] (ALFA) - 2026-12-15 ~04:00 UTC - unidad v0.4.0 cerrada con oráculo verde y doc

## j4 (ALFA) — A4 completada: toggle EN VIVO de la vineta

- `../../test/postfx/test_core.c`: +3 checks — SetActive(vignette,0/1) en vivo con
  Tick (solo bloom → solo bloom+vineta), intensidad intacta (0.4), sin
  re-declarar. Suite 28/28 → 31/31; rlpf oracle 26/0 intacto; ASan+UBSan
  limpio (compilación directa; el módulo no tiene target asan en Makefile).
- Criterio A4 (M3-4, R3) literal CUMPLIDO: bloom+vignette toggle en vivo
  (bloom desde j3 0a3e5fa; vineta esta jornada). Cadena declarativa ya
  oráculo (orden canónico + presupuesto + determinismo ×2).

## FIX pantalla negra HD 2000 / GL 3.3 (BRAVO, 2026-12-16)

Responde a FEEDBACK-ADMIN.md (2026-12-16, máquina `void`, Intel HD 2000,
Mesa GL 3.3 Core): NO era la secuencia automatizada — era un bug real de
render, reproducido y corregido.

**Causa raíz (una línea de GLSL)**: el vertex shader del módulo declaraba
el uniforme MVP como `mvpMatrix`, pero raylib 6 busca el MVP con el nombre
**`mvp`** (`RL_DEFAULT_SHADER_UNIFORM_NAME_MVP` en rlgl.h, aplicado a TODO
shader cargado en `LoadShader`, no solo al default). Localización = -1 ⇒
`glUniformMatrix4fv(-1, …)` es no-op silencioso ⇒ la matriz nunca se sube ⇒
todos los vértices colapsan al origen de clip ⇒ **cada pase GLSL rasteriza
nada** y el RT queda en el clear (negro) ⇒ el blit final pinta ese RT
negro sobre la escena = **pantalla negra**. Por eso los logs del admin eran
"felices" (shaders compilados, FBOs creados) y RLSW no lo cazó (sin GLSL,
los pases se saltan y la demo se veía por el camino sin shader).

**Bisect (raylib 6.0 real + llvmpipe GL 3.3 core bajo Xvfb, sandbox)**:
- RT de escena (BeginTextureMode, sin shader): contenido correcto.
- Copia RT→RT sin shader: correcta (la mecánica del pase estaba bien).
- Un pase cuantizar → RT: NEGRO. Passthrough mínimo con el mismo VS: NEGRO.
  ⇒ el culpable era el VS, no la cadena ni el ping-pong.

**Fix**: `mvpMatrix` → `mvp` en `RLPP_VS` (src/rlp_raylib.h), con comentario
de guardia. Verificación post-fix, mismo entorno GL 3.3:
- Pase único cuantizar: RT con la escena cuantizada (22,24,34 → 16,32,32).
- Cadena completa (calidad 2, presupuesto 0.06 ⇒ cuantizar+dither+viñeta):
  escena visible, paleta cuantizada, sin negro (ratio negro 0.0000,
  61 colores distintos en la captura de 120 frames).
- Demo `--shot` end-to-end EXIT 0, captura con escena + overlay.

**Dos deudas más del feedback, cerradas**:
- Demo: `RLTO_Draw()` se llamaba tras `RLPP_EndScene()` (que CIERRA el
  BeginDrawing, contrato que pong ya usa) y quedaba un `EndDrawing()` de
  más por frame. Ahora el overlay va dentro del frame y el cierre es único.
- Makefile: `X11ROOT` ya no apunta por defecto a /workspace/x11root si no
  existe (libs del sistema en la máquina del admin), patrón fps.

**Nota de método para el oráculo**: `TakeScreenshot` DENTRO de
`BeginDrawing` lee el batch SIN vaciar (negro falso); la captura fiable es
tras `EndDrawing` (post-swap). Documentado aquí para futuras sesiones.

**Estado de madurez**: oráculo 31/31 + rlpf 26/0 + fantasmas OK, ASan+UBSan
limpio, demo visible en GL 3.3 real (llvmpipe), docs al día. La medida de
fps en la GPU física del admin queda para su próxima corrida (los pesos por
tipo siguen declarados; nada del fix toca el núcleo de decisión).

## 2026-12-18 — v0.5.0: F0 cerrado (8/8 puertas), bloom + fix de coordenadas

**El bug que se llevó dos sesiones**: la demo bajo el backend reconstruido
(raylib 6 vanilla + llvmpipe GL 4.5) no dibujaba geometría dentro del RT.
Bisect con sondas mínimas (`/workspace/probe`):

1. Sonda raw (`BeginTextureMode` + rect): geometría OK — el backend es válido.
2. Sonda RLPP (`RLPP_BeginScene/EndScene`): geometría perdida, fondo exacto.
3. Causa: `EnsureRT` crea el RT a media resolución (0.5x) pero
   `BeginTextureMode` reajusta la proyección orto al tamaño del RT — la
   escena dibujada en coordenadas de ventana quedaba recortada al cuadrante
   superior izquierdo y el upscale 2x la dejaba fuera de cuadro.

**Fix (rlp_raylib.h)**: `RLPP_BeginScene` empuja un escalado de la
PROYECCIÓN (rtW/winW, rtH/winH) — la escena se dibuja en coordenadas de
VENTANA a cualquier escala de RT, el contrato "dibuja TU escena" se cumple.
Orden crítico verificado: el pop de la pila va DESPUÉS de `EndTextureMode`
(el flush del batch sube la matriz vigente; pop antes = recorte). El fix
antiguo del uniforme `mvp` sigue intacto.

**Bloom ajustado con medición**: el kernel blur conservaba energía (suma
0.95) pero 4 pasadas diluían el sol (sum 597 → 121); con 1 iteración H/V el
bright-pass conserva 420 y el composite aditivo llega a 709. La trayectoria
del sol del demo usa fase pi en oy para cruzar el centro exacto en el frame
de captura (157) — fuera del alcance de la viñeta, que apagaba el halo.

**Evidencia**: PIXEL_ORACLE_OK (barras 154, halo 327 px, luma 29.4/16.6),
3 corridas byte a byte idénticas, suite 31+26+47 verde, ASan/UBSan limpio.
Detalle en ../../test/postfx/ultima_corrida.log y README (v0.5.0).

## Extensión grid anti-aliased

- `RLPF_GridLineWidth`, `RLPF_GridMask` y `RLPF_GridMask2`: ancho por
  distancia y smoothstep en unidades de mundo, headless determinista.
- Verificado: 13 checks nuevos en `test_f0` y `f0-asan` limpios.
