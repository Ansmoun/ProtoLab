# MOTOR — gtime: cómo se hace el tiempo en los motores, y qué fusionamos

## Los dos mundos

**Era clásica (GameMaker 6-8, Flash).** El tiempo era UNA variable: el reloj
avanza el dt del frame y todo (alarms, timelines) resta de él. Ventaja:
simplicidad total — `alarm[0] -= 1` por step, `-1` significa apagada, y el
disparo es "llegó a 0". Tweens (flasheo con mx/transitions) eran interpolación
sobre frames. Nada de pasos fijos: la física vivía al ritmo del render.

**Moderno (Glenn Fiedler "Fix Your Timestep", Godot, Unity).** El tiempo se
parte en dos relojes: la SIMULACIÓN corre en pasos fijos (acumulador: el dt
real entra, salen N pasos de exactly fixedDt, con cap para no morir en
espiral) y el RENDER interpola entre el estado anterior y el actual con
`alpha = resto/fixedDt`. Unity añade `timeScale` global (slowmo) y una pila
de escalas; Godot tiene `Engine.time_scale` y `SceneTreeTimer`.

## Qué fusionamos (y qué descartamos)

1. **Acumulador de paso fijo con cap + descarte** (Fiedler). El excedente se
   descarta cuando se rompe el cap: preferimos ralentizar la simulación a
   entrar en espiral de la muerte. Descartamos el "time smoothing" de Fiedler
   (error bounds con media móvil): complejidad sin beneficio para un motor
   determinista de laboratorio.
2. **Escalas por CAPAS, no una sola** (idea Unity con arquitectura nuestra).
   La capa 0 es `master` y su escala ES la global. Cada capa lleva tiempo
   continuo propio: los menús pueden vivir congelados (`scale 0`) mientras el
   mundo corre a 0.3. GameMaker no tenía nada de esto; Unity solo tenía uno
   global.
3. **Timers y alarms estilo GameMaker** con la convención literal: `repeats
   -1` = infinito, alarma apagada = `-1`, disparo al llegar a 0. Pero
   alimentados por el delta de su CAPA (no por steps): así un timer de UI no
   se cuantiza a los pasos fijos de la física y sigue siendo determinista.
4. **Tweens con biblioteca de easing** (13 curvas: las estándar sine/quad/
   cubic + back/elastic/bounce de la familia Penner simplificada). El
   aterrizaje es EXACTO (`v = to` cuando t >= 1): el determinismo no tolera
   un 7.999999999 al final de un tween. GameMaker no tenía easing nativo;
   Flash tenía las curvas — tomamos las curvas.
5. **Sin reloj del sistema.** La diferencia definitiva frente a todos: el
   módulo no tiene noción de "ahora". `GTM_Tick(w, dt)` es la única puerta de
   entrada del tiempo, así dos mundos alimentados con la misma secuencia son
   bit a bit iguales (F7 del oráculo lo demuestra con memcmp). Es el contrato
   que gnet (estado replicado) y gsave (replays) necesitan.

## Hallazgos de implementación (cazados por el oráculo)

1. **Igualdad exacta en easing es una trampa.** `BACK_OUT` en t=0 evalúa
   `1 - c3 + c1`, que en FP da un residuo de ~1e-16: los endpoints se
   verifican con tolerancia, no con `==`. En cambio el aterrizaje del tween
   sí es `==` porque lo forzamos (`v = to`).
2. **Los dt no binarios derivan.** Sumar 60 veces `1/60` da `0.99999999…`:
   un timer de 1 s no dispara en el frame 60 sino en el 61. Con dt binario
   exacto (1/64) y duración potencia de dos (1/4), los disparos caen en el
   frame exacto. Regla documentada: los golden tests usan dt binarios; el
   juego real no nota la deriva de medio microsegundo.
3. **Generación de handles.** Un handle `gen<<16|index` con generación
   incrementada en CADA reasignación de slot (no al liberar): cancelar un
   timer y crear otro en el mismo slot invalida el handle viejo en el mismo
   frame. El flag `active` separa "libre" de "generación".
4. **Las listas del tick se capturan al disparar.** Los ids de disparados/
   terminados se guardan como handle completo en el momento del evento: si el
   slot se libera en el mismo tick, la lista sigue siendo válida para el
   consumidor que lee después de `GTM_Tick`.
5. **Alarma por bancos abiertos.** Un banco lineal por dueño (owner → 8
   slots, la firma de GameMaker) con sondeo lineal: 128 dueños por mundo sin
   malloc. Las alarmas consumen SIEMPRE la capa master: son lógica de juego,
   no de presentación.
6. **Coste.** 256 timers + 256 tweens vivos: 0.0027 ms/tick (contrato
   < 0.05 ms). Los pools completos son 256+256+128*8 slots: presupuesto de
   memoria fijo de ~30 KB por mundo.

## Qué NO es gtime

No cronometra el mundo real (eso lo hace el dueño del loop con raylib), no
dibuja, no toca la física: entrega el tiempo ya domado — pasos, alpha, capas,
disparos y curvas — a quien lo pida.
