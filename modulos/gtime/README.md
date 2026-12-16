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
demo/demo_gtime.c    demo de 8 fases (sin ventana: el reloj corre y se mide)
tests/test_gtime.c   ORÁCULO: 313 checks (determinismo memcmp incluido)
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
make test      # oráculo: 313 checks (debe estar verde)
make demo      # demo de 8 fases; sale 0 solo si TODO pasó
make asan      # mismo oráculo bajo ASAN+UBSAN
```

## Estado

v0.1.0 — ver `ESTADO.md`.
