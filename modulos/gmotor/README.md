# gmotor — P-17: fachada única del motor (módulo 22)

`motor_init/tick/draw/shutdown` con loop por defecto REEMPLAZABLE:
las bases externas abajo, UNA API amable arriba.

## Contrato (gamarra en src/gmotor.h)

- `GM_Init(m, cfg, cbs, ud)` — congela config (60 Hz, techo 5,
  primer dt anulado) y llama a `load`.
- `GM_Tick(m, dt)` — acumula dt del host y ejecuta `update` N veces con
  paso fijo `1/hz`; devuelve N y deja `m->alpha` (interpolación).
- `GM_Draw(m)` — ejecuta `render(m->alpha)`.
- `GM_Quit(m, code)` — pide cierre; el callback `quit` puede VETAR
  (devuelve true), mismo contrato que love.quit de LÖVE.
- `GM_Run(m, clock, sleep, min_frame_ms)` — el loop por defecto (el
  "love.run" del lab): dt = clock() - last → Tick → Draw → sleep
  opcional. Reemplazable: el juego puede llamar Tick/Draw a mano.
- `GM_ShouldExit(m)` — consulta del host.

## Decisiones de diseño (docs/MOTOR.md tiene la fusión completa)

1. El núcleo NO lee relojes: el host es dueño del dt (determinismo;
   reloj/sleep inyectados por puntero de función en GM_Run).
2. Orden rígido por frame: load → update*(paso fijo) → render(alpha) →
   quit(vetável). Espejo de callbacks.lua (fichas L1/L8).
3. Primer dt anulable (`first_dt_zero`): el arranque no hereda salto.
4. Espiral de la muerte acotada: si update supera el techo por frame,
   callback de error y el resto del acumulador se DESCARTA.
5. Contadores de presupuesto (updates/draws/dt_max) listos para
   telemetry (módulo 12).

## Uso mínimo

```c
GMCfg cfg = GM_DefaultCfg();
GMCbs cbs = { .load=load, .update=update, .render=render };
GMotor m;
GM_Init(&m, &cfg, &cbs, NULL);
GM_Run(&m, mi_reloj, NULL, mi_sleep, NULL, 1.0);
```

## Estado

- Oráculo en verde (13 pass, 0 fail, también bajo ASan/UBSan) con
  GOLDEN ESPEJO: la traza completa del contrato congelada en
  `tests/golden/gmotor_trace.golden`.
- Demo headless determinista (`make demo`): bola rebotando con
  interpolación por alpha.
- Pendiente v0.2: integrar el pump de eventos del host como callback
  (`pump`) entre dt y update; presupuesto de memoria de frame (T7)
  cuando exista gmem (P-18).
