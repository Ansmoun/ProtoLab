# ProtoLab — gtime (módulo 22: Tiempo del Juego, P-19)

El **reloj maestro determinista** del motor: acumulador de paso fijo con
interpolación (alpha) para el render, escalas de tiempo por capa (slowmo,
menús congelados, UI acelerada), timers/alarms estilo GameMaker y tweens con
biblioteca de easing. C99 puro, sin raylib, sin malloc por tick. DETERMINISTA:
nunca lee el reloj del sistema — el dueño del loop alimenta el dt real y la
misma secuencia produce el mismo estado bit a bit (contrato con gnet/gsave).

```
src/gtime.h          API pública (config, tick, capas, timers, alarms, tweens)
src/gtime_core.c     núcleo: acumulador fijo, capas, pools de timers/tweens,
                     bancos de alarmas, 13 easings
../../examples/gtime/demo_gtime.c    demo de 8 fases (sin ventana: el reloj corre y se mide)
../../test/gtime/test_gtime.c   ORÁCULO gtest: 332 checks (determinismo memcmp + golden incluidos)
docs/MOTOR.md        fusión de los dos mundos + hallazgos de implementación
ESTADO.md            log por versión (qué / por qué / evidencia)
```

## En 10 líneas

```c
GTMWorld* w = GTM_New(NULL);          // 1/60 fijo, cap 5 pasos, escala 1

GTM_AddLayer(w, "ui", 1.0);           // capas con escala propia
GTM_AddLayer(w, "fx", 0.5);           //   (0 = congelada)

for (;;) {                            // por frame
    GTM_Tick(w, GetFrameTime());      // dt REAL entra aquí (única entrada)
    double alpha = GTM_Alpha(w);      // interpolación del render
    for (uint32_t i = 0; i < GTM_TimersFiredCount(w); i++)
        /* GTM_TimersFiredAt(w, i) disparó este frame */;
    if (GTM_AlarmFired(w, enemigo, ALARM_ATACAR)) { /* ... */ }
}
GTM_Free(w);
```

Decisión de diseño: timers/alarms/tweens consumen el **delta de su capa**
(continuo), no los pasos fijos — la simulación dura va en pasos fijos; los
efectos y la UI siguen la escala de su capa sin cuantizar.

## Compilar y verificar

```sh
make test      # oráculo gtest: 332 checks + fuzz 50k (debe estar verde)
make demo      # demo de 9 fases; sale 0 solo si TODO pasó
make asan      # oráculo + fuzz bajo ASAN+UBSAN
make g4        # sonda G4: 2 escalas simultáneas + pausa por capa
make glshot    # demo visual + captura + oráculo de píxeles (ver abajo)
```

## Demo visual (protocolo de madurez)

`../../examples/gtime/demo_visual.c` pinta el reloj en vivo con dt de entrada FIJO
(1/60, captura determinista): 4 pistas de capa (ui x2, fx x0.5, lenta
x0.25 y pausa x1 CONGELADA — su barra queda vacía y atenuada), 8
pulsos del timer infinito de 1 s, alarma de 2.5 s que destella el
marco y un tween BACK_OUT en bucle en la pista inferior. HUD con
pasos fijos, tiempo de juego, alpha y fps.

```sh
make glshot  # o, a mano:
cc -O2 -std=c99 -D_GNU_SOURCE -Isrc -I$(RAYLIB_HOME)/src \
    ../../examples/gtime/demo_visual.c src/gtime_core.c -o build/demo_visual \
    -L$(RAYLIB_HOME)/src -lraylib $(RLIBS)
build/demo_visual --shot ../../examples/gtime/captura_final.png --frames 240
python3 ../../test/gtime/pixel_oracle.py ../../examples/gtime/captura_final.png
```

El oráculo (`../../test/gtime/pixel_oracle.py`, solo stdlib) decodifica el PNG y
exige: no-pantalla-negra, fondo dominante, las 4 pistas (llenado
proporcional a la escala de cada capa; la capa pausada SIN llenado),
pulsos del timer, bloque del tween y HUD. Acepta los dos quirks del
rasterizador software (RLSW) documentados: R/B intercambiado e imagen
volteada verticalmente. Evidencia de la última corrida:
`../../test/gtime/ultima_corrida.log`.

## Estado

v0.2.0 — ver `ESTADO.md`.
