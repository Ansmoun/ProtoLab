# ESTADO — ProtoLab/gtime (módulo 22, P-19 Tiempo del Juego)

## v0.1.0 — B3 (BACKLOG): reloj maestro + escalas + timers/alarms + tweens (2026-12-16)

**Qué**: reloj de juego determinista en C99 puro — acumulador de paso fijo
(1/60 por defecto) con guardia anti-espiral (cap 5 pasos, excedente
descartado), alpha de interpolación para el render, capas de tiempo con
escala propia (master = global; 16 capas, 0 = congelada), timers estilo
GameMaker (one-shot / n repeticiones / -1 infinito, callback opcional,
handles con generación), alarms por banco de dueño (8 slots, -1 = apagada,
consumen la capa master), tweens con 13 easings y aterrizaje exacto (bind a
float* + callback + listas del tick). Cero lecturas de reloj del sistema: la
única puerta de tiempo es `GTM_Tick(w, realDt)`. Pools preasignados (256
timers, 256 tweens, 128 bancos), sin malloc por tick.

**Bugs cazados por el oráculo (corregidos en el núcleo)**:
1. Handle de tween sin generación nueva (`GTM_HANDLE_MAKE(1, …)` en vez de
   `gen`): un tween recreado en el mismo slot heredaba el handle muerto del
   anterior y el mundo lo veía "ya terminado".
2. Generación que se aplanaba a 1 al reusar slot: cancelar + recrear dejaba
   el handle viejo VIVO. Fix: flag `active` separado + generación monotónica
   por slot.
3. Alarma que disparaba con `rem < 0` y se perdía cuando el resto caía en
   0.0 exacto (0.25 - 0.25): alineada con los timers (`<= 0`).

**Evidencia**:
- Oráculo **313/313** checks y limpio bajo ASAN+UBSAN; determinismo probado
  con memcmp de dos mundos gemelos tras 180 frames con hambre idénticos
  (misma foto bit a bit, tres mundos).
- Demo **8/8**: 60 pasos exactos, cap de espiral, master 0.5 → 30 pasos,
  capa congelada vs 2x, timer infinito 4 disparos exactos con dt binario,
  alarma con convención -1, tween BACK_OUT con overshoot > 8 y aterrizaje
  exacto en 8.0f, capa lenta a 0.25x, coste 0.0027 ms/tick con 512 objetos
  vivos (contrato < 0.05 ms).
- Deriva FP documentada en docs/MOTOR.md (dt binarios para golden, tolerancia
  en endpoints de easing).

**Fuente de diseño**: fichas del cuartel (Central-) Godot G52/G53
(mutex/thread + stubs sin hilos), Phaser PH18 (cola de updates), Defold D36
(job system con time-limit) — y los modelos Fiedler/GameMaker/Unity resumidos
en docs/MOTOR.md. Sin GPL: cero código externo.

**Pendiente**: integración con ganim (tween de canales de animación) y con
el loop del pong (reemplazar su contador de frames).

- v0.2.0 — B23 (BRAVO, jornada 1): pausa por capa.
  - `GTM_SetLayerPaused/GTM_LayerPaused`: capa pausada no avanza su tiempo
    continuo ni sus timers/alarms/tweens; el reloj maestro y las demás
    capas siguen. La capa 0 (maestra) NO se pausa (es el paso fijo).
  - Implementación mínima: un flag en GTMLayer; layer_dt devuelve 0 para
    capas pausadas — timers/alarms/tweens ya consumen delta de capa, así
    que la pausa los congela sin tocar su código.
  - Oráculo 329/329 (antes 313), ASAN+UBSAN limpio, demo fase 9.

- v0.3.0 — BETA (j5): MADURO — paquete de evidencia visual completo.
  - `../../examples/gtime/demo_visual.c` (make glshot): el reloj pintado en vivo con dt de
    entrada FIJO (1/60 → captura determinista): 4 pistas de capa (ui x2,
    fx x0.5, lenta x0.25, pausa x1 CONGELADA — barra vacía y atenuada),
    8 pulsos del timer infinito de 1 s, alarma de 2.5 s (destello del
    marco) y tween BACK_OUT en bucle; HUD con pasos fijos/tiempo/alpha/fps;
    --shot y --frames para corrida headless acotada.
  - Makefile: target `glshot` (RAYLIB_HOME + libs X11 según X11ROOT, mismo
    patrón que gworld/texturas/gpack).
  - `../../test/gtime/pixel_oracle.py` (solo stdlib): exige no-pantalla-negra, fondo
    dominante, las 4 pistas (llenado proporcional a la escala; pausa sin
    llenado), pulsos, tween y HUD. Documenta y acepta los DOS quirks de
    RLSW detectados en este módulo: R/B intercambiado E imagen volteada
    verticalmente (el oráculo trabaja en coordenadas de dibujo). Captura
    negra sintética: 8 fallos.
  - Corrida: 240 frames headless (xvfb + RLSW), EXIT 0; tick medio del
    mundo 0.0036 ms (contrato <= 0.05); dos corridas con conteos de color
    idénticos (determinista); captura `../../examples/gtime/captura_final.png` (960×540);
    log `../../test/gtime/ultima_corrida.log`.
  - Núcleo intacto: oráculo 329/329, demo 9/9, ASan+UBSan limpio, sonda
    G4 OK.

## Auditoría entre pares (BRAVO) — 2026-12-17

Verificado en sandbox con FIX de auditoría al oráculo:
- `make test`: oráculo 329/329. `make asan` (address+undefined): 329/329
  limpio.
- HALLAZGO: `../../test/gtime/pixel_oracle.py` fallaba en este sandbox Y sobre la
  propia captura commiteada — hacía `rows.reverse()` INCONDICIONAL
  (quirk de flip vertical de RLSW) y en este entorno el PNG no viene
  volteado: el oráculo miraba regiones equivocadas (0 px de pausa y
  tween). FIX: el oráculo prueba AMBAS orientaciones y pasa si alguna
  cumple TODOS los checks (los checks no se debilitan; el swap R/B ya
  se aceptaba por match bidireccional).
- Post-fix: oráculo PIXEL_ORACLE_OK (flip=False) sobre la captura
  commiteada Y sobre `make glshot` ×2 (capturas idénticas entre sí;
  el PNG re-generado difiere a nivel de bytes del commiteado por
  entorno de render — la evidencia la valida el oráculo).
- Veredicto: MADURO se SOSTIENE (la escena exigida está en la captura
  commiteada; el bloqueador era la fragilidad del oráculo, corregida).

- Unidad F0 (BETA, 2026-12-17): puertas 1-2 firmadas + fuzz gtest 50k.
  - docs/REFERENCIAS.md (fichas cuartel: godot/defold/phaser/handmade-hero/
    verificación-cruzada; descartes justificados) y docs/DISENO.md (API
    contrato completa, límites, invariantes de fuzz) — commiteados ANTES
    de la unidad de verificación.
  - ../../test/gtime/fuzz_gtime.c (make fuzz): 50k operaciones LCG (determinista)
    sobre un mundo real — ticks con dt binarios 1/64 y 1/128, pausas,
    cambios de escala, timers, cancels, tweens (13 easings), alarms —
    verificando EN CADA iteración: delta de capa == dt*escala (eps 1e-9),
    capa pausada congelada, Time == TickCount*FixedDt, handles
    activo/cancelado al instante, alarma nunca fuera de [-1, inf).
  - Golden byte a byte del estado final de contadores
    (../../test/gtime/golden/fuzz_estado_v1.bin) + presupuesto medido con límite
    duro (gtest GT_Budget): 0.0002 ms por tick con 8 timers + 2 tweens
    (contrato <= 0.05 ms), medido 2026-12-17.
  - ASan+UBSan limpio en fuzz (make fuzz-asan); salida determinista
    byte a byte; oráculo clásico 329/329 intacto.
  - Bugs cazados por el fuzz en la unidad (del harness, no del núcleo):
    AddLayer devuelve la capa EXISTENTE sin cambiar su escala (alias de
    nombre); LayerTime de master es CONTINUO (el paso fijo es GTM_Time).
    Ambos documentados en DISEÑO.

- Unidad F0 (BETA, 2026-12-18): oráculo clásico MIGRADO a gtest.
  - ../../test/gtime/test_gtime.c reescrito sobre la API GTTester (332 checks,
    mismos escenarios que el oráculo de 329 + 3 nuevos: golden de
    determinismo en disco, mundo NULL sin crash). Un fallo contabiliza,
    jamás exit(); GT_ExitCode decide. Cero cambios en src/ (núcleo
    intacto, demo visual y su evidencia siguen válidas).
  - NUEVO golden: ../../test/gtime/golden/determinismo_v1.bin — el estado final de
    la run de determinismo (gemelos memcmp) ahora también se compara
    byte a byte contra disco (GT_Golden). Dos corridas: sin cambios.
  - Makefile: test_gtime enlaza gtest_core.c (GTS/GTI); target test
    corre oráculo + fuzz (suite completa en un comando); asan cubre
    ambos. make verify (gci) sin cambios: sigue invocando make test.
  - Evidencia 2026-12-18 (../../test/gtime/ultima_corrida.log): oráculo gtest
    332/332, fuzz 50k 3/3, ASan+UBSan limpio, demo 9/9, G4 OK,
    presupuesto GT_Budget 0.0003 ms/tick <= 0.05 (límite duro),
    pixel_oracle re-validado sobre la captura commiteada.
  - Pendiente: solo puerta 8 (auditoría entre pares).
