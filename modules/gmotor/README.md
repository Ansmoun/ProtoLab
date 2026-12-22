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

## Decisiones de diseño (docs/ENGINE.md tiene la fusión completa)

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

## F0: servicios declarativos + snapshot/restore (v0.2.0)

**Servicios** (orden = declaración, como el plan GMF): se declaran
ANTES del primer Tick, corren 1×/Tick tras los updates (también con 0
updates), máximo 16, duplicado/NULL/nombre ≥32 = `GM_ERR_ARG`,
congelados tras el primer Tick. Cada servicio recibe los updates del
Tick; `stats.services` los cuenta.

```c
GMServiceDef svcs[2] = { { "telemetria", fn_tel }, { "guardia", fn_grd } };
GM_SetServices(&m, svcs, 2);   /* antes del primer GM_Tick */
```

**Snapshot/Restore** (handmade-hero H2, bit-exacto): 104 bytes de
layout fijo little-endian (`GMSN` + versión u32 + bytes + doubles como
sus bits + hash FNV-1a de los nombres de servicios). El motor NO
serializa callbacks ni ud: el host guarda su propio estado y restaura
con `GM_Init` previo. Si la lista de servicios declarada no coincide
con la del snapshot, `GM_Restore` devuelve `GM_ERR_ARG` (fail-visible).

```c
unsigned char snap[GM_SnapshotSize()];
GM_Snapshot(&m, snap, sizeof snap);        /* punto de retorno */
/* ... el juego avanza ... */
GM_Restore(&m, snap, sizeof snap);         /* vuelta bit-exacta */
```

Oráculo F0 (`make test` → `build/test_gmotor_f0`, gtest de la casa):
38 checks — gemelas A/B memcmp tras 20 Ticks con dt variable,
idempotencia `snapshot(restore(s)) == s`, rechazo de
magic/versión/cap/hash, y presupuestos con `GT_Budget`.

## Estado

- Oráculo en verde (13 pass, 0 fail, también bajo ASan/UBSan) con
  GOLDEN ESPEJO: la traza completa del contrato congelada en
  `../../test/gmotor/golden/gmotor_trace.golden`.
- Demo headless determinista (`make demo`): bola rebotando con
  interpolación por alpha.
- Pendiente v0.2: integrar el pump de eventos del host como callback
  (`pump`) entre dt y update; presupuesto de memoria de frame (T7)
  cuando exista gmem (P-18).

## Demo visual + glshot (madurez BRAVO)

`make glshot` — corre la demo visual bajo xvfb+llvmpipe (raylib 6 real,
GL 3.3 software) y valida la captura con `../../test/gmotor/pixel_oracle.py`
(stdlib pura). La demo (`../../examples/gmotor/demo_gmotor_visual.c`) usa SOLO la API
pública del motor real:

- `GM_Tick` con dt del host guionizado (loop por defecto REEMPLAZADO a
  mano) y `GM_Draw` con alpha; el frame se compone con el plan
  declarativo `GMF_Run` (capas juego/hud/log en orden de declaración,
  `GMF_OrdenFiel` en verde).
- Tira de los 240 frames: altura = updates con paso fijo; multi-update
  (dt=4.5 pasos, f40-42) en columnas altas; espiral cortada en el
  techo 5 con deuda descartada (f80) en rojo.
- Bola rebotando interpolada por alpha + marcador amarillo del
  acumulador.
- `GM_Quit` VETADO dos veces (f150, f180) — contado, el motor sigue.
- Registro de eventos permanente: todo el guion queda en la captura.

Determinista: paso fijo 60 Hz, dt guionizado, capturas idénticas byte
a byte en corridas repetidas (verificado con `cmp`).

## Presupuesto de rendimiento

Medido 2026-12-17 (cc -O2, sandbox; probe 10000 iteraciones ×5,
mediana; oráculo `build/test_gmotor_f0` con GT_Budget en verde):

- Par `GM_Snapshot`+`GM_Restore` (104 B): **0.0001 ms** mediano
  (presupuesto ≤ 0.05 ms — margen ~500×).
- `GM_Tick` con 8 servicios vacíos: **0.000014 ms** mediano
  (presupuesto ≤ 0.01 ms por Tick — margen ~700×).
- dt_max observado = 1/60 exacto (0.016667 s): el acumulador nunca
  hereda deuda salvo corte de espiral explícito y visible.
- Headless 120 frames: updates=118 (primer dt anulado), draws=120.
- 240 frames visuales: 253 updates, 240 draws, 2 vetos de quit,
  480 llamadas a servicios (2 × 240 Ticks) — coste por frame acotado
  por el techo anti-espiral (5 updates max).
