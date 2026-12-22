# gmotor — ENGINE.md (fusión documentada antes de programar)

P-17: la fachada única `motor_init/tick/draw/shutdown` con loop por
defecto REEMPLAZABLE. Es la pieza de fusión del laboratorio: bases
abajo (módulos), UNA API amable arriba.

## Dos mundos, una decisión

**Moderno (LÖVE L8, Godot G13, Phaser PH6).** El bucle principal es una
ESPECIFICACIÓN, no un detalle: el juego puede sustituirlo por completo.
love.run es un closure devuelto por el motor; Godot reparte el frame en
MainTimerSync (physics_steps + advance con interpolación); Phaser tiene
un TimeStep con smoothDelta y clamps. Los tres coinciden en:

1. Orden rígido por iteración: eventos → dt → update → draw → present.
2. El dt del primer frame se anula (LÖVE: timer.step() tras load) para
   que el arranque no herede un salto gigante.
3. El quit es consultable y con VETO (love.quit devuelve true y veta el
   cierre).
4. Protección contra la espiral de la muerte: máximo de updates por
   frame (Godot: physics_steps max; Phaser: clamp del delta).

**Época (Doom/Quake, T1/T7).** El frame es memoria desechable y una
lista de comandos: el front-end construye, el back-end consume; el
tiempo es acumulado con paso FIJO por determinismo (tics de 1/35 s) y
el presupuesto de cada fase es medible (frontEndMsec/backEndMsec).

**Fusión adoptada.**
- Núcleo determinista de paso FIJO con acumulador (Godot G13) y alpha
  de interpolación para render, pero el host es dueño del dt real
  (LÖVE): el núcleo NO lee relojes. C99 puro, sin dependencias.
- Loop por defecto REEMPLAZABLE en dos niveles, como love.run:
  (a) el juego puede llamar a `GM_Tick`/`GM_Draw` a mano (loop propio);
  (b) `GM_Run` es el closure por defecto con inyección de reloj/sleep
  (punteros de función: nada de plataforma dentro del módulo).
- Quit con veto (`GM_Quit` + callback `quit` que devuelve true y veta),
  mismo contrato que love.quit.
- Primer dt anulable (`cfg.first_dt_zero`, por defecto activo): la
  primera llamada a Tick tras load descarta el dt heredado del arranque.
- Espiral de la muerte acotada: `max_updates_per_frame` (default 5);
  si se supera, callback de error con `GM_ERR_SPIRAL` y se descarta el
  resto del acumulador (el tiempo perdido NO se paga en cadena).
- Presupuesto visible: contadores de updates/draws/dt máximo desde
  init (para telemetry, módulo 12) — el frame se mide, no se supone.

**Descartes documentados.** Bucle con sleep interno fijo (lo decide el
host vía su sleep inyectada); pump de eventos dentro del núcleo (no hay
eventos en C99 puro: el host los despacha en su update o en su loop);
hilos (el lab es single-threaded v1); temporizadores/escalas (eso es
gtime, P-19, otro módulo).

## Contrato (resumen; el detalle en gmotor.h)

- `GM_Init` (config + callbacks) → `load`.
- Loop por defecto `GM_Run(clock, sleep)`: mientras no quit →
  dt=clock → Tick → Draw → sleep opcional; equivale a love.run.
- Manual: `GM_Tick(dt)` (acumula, llama update(hz_step) N veces,
  devuelve alpha en `m->alpha`) + `GM_Draw()` (render(alpha)).
- `GM_Quit(code)`: pide cierre; el callback `quit` puede vetar.

## Golden espejo

`../../../test/gmotor/golden/gmotor_trace.golden` congela la TRAZA completa de un
script determinista (secuencia fija de dts, incluido un frame en
espiral y un veto de quit) — el oráculo compara byte a byte. Es un
espejo del contrato de callbacks.lua: mismo orden observable de
eventos (load → [update*] → render → quit), mismo veto, mismo reset
del primer dt.

## Composición con gtime (gm-time v0.1.0, P17×P19)

El núcleo NO depende de otros módulos (decisión congelada). La composición
con el reloj maestro vive en `src/gmotor_time.h`: capa fina header-only
opcional (mismo patrón que ged_dock en geditor). Una llamada compone las
fases con el orden de LÖVE (concepto citado, fichas L1/L8):
timer.step (gtime consume sus pasos fijos) → update por paso del motor,
ambas con el MISMO dt real, sin doble contabilidad ni deuda encadenada.

- `GM_TickTime(m, w, dt)`: `GTM_Tick(w, dt)` + `GM_Tick(m, dt)`; devuelve
  los updates del motor. Si `first_dt_zero` y es el primer tick, el dt se
  descarta en AMBAS (semántica consistente). Args nulos o `dt <= 0` → 0.
- El HOST es dueño del mundo gtime: lo crea, lo alimenta y lo libera.
- Oráculo: `../../../test/gmotor/test_gmotor_time.c` (dts conocidos, números exactos:
  descarte del primer frame en ambas, techo anti-espiral de 5 en ambos
  lados en un mismo frame, timer de 2 s dispara exacto en el paso 120,
  tween aterriza en 10.0 exacto, pausa por capa congela solo su capa,
  determinismo byte a bit). Makefile: `test_gmotor_time`; ASan/UBSan limpio.
