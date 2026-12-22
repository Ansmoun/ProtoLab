# ESTADO — ProtoLab/gevent (módulo 10, Eventos)

## v0.2.0 — F0: filtro por tag + tráfico del bus (2026-12-17)

**Contrato aditivo sobre v0.1.1** (docs/DISENO-F0.md ANTES de código;
referencias con fichas en docs/REFERENCIAS-F0.md):

- `GEV_OnTag(evento, fn, ud, prioridad, tag, mask)`: suscripción con
  filtro `(ev->tag & mask) == tag`; mask 0 = sin filtro (GEV_On/OnOnce
  son casos particulares). El filtrado NO es skip (parte de la
  suscripción, como el nombre del canal); la prioridad y el FIFO se
  evalúan solo entre los que pasan.
- `GEVTraffic` por evento (tabla fija de 16 nombres en orden de
  primera aparición, resetea con Init): emitted/dispatched/skipped/
  drops contados en el BUS (emit_common y el pase de despacho, misma
  fuente de verdad que el global). Llena = deja de rastrear, el global
  sigue contando.

**Oráculo** `../../test/gevent/test_gevent_f0.c` (gtest): **32/0** — filtro exacto
pasa/bloquea, orden por prioridad solo entre los que pasan, desconexión
segura de suscriptor filtrado, filtro≠skip, tráfico por evento con
cooldown/drops, orden de primera aparición, Init resetea, tabla llena,
globales coherentes; **fuzz GT_Fuzz 20k iters** con réplica del modelo
(desq. esperados por filtro == observados) sobre 16 suscriptores con
máscaras variadas; presupuesto `GT_Budget` Emit+Tick medio con 64 subs
con filtro ≤ 0.05 ms (contrato de la casa de test_gevent.c). Suite
previa INTACTA: 75/75 + fuzz 40977 + gestos 12/12; ASan/UBSan limpio;
demo visual + pixel_oracle + glshot ×2 byte a byte re-verificados.

## v0.1.0 — primera unidad verde (2026-12-15)

**Qué es**: bus de eventos con contrato de temporización — "ocurre" (Emit,
O(1) a cola fija) y "se ejecuta" (GEV_Tick en UN punto fijo del frame) son
momentos distintos. Prioridad descendente + FIFO (determinista), once,
cooldown por suscriptor con reloj inyectado, desconexión segura en mitad de
despacho, re-entrada acotada (EmitNow con profundidad parametrizable),
presupuesto por tick. Todo con presupuestos fijos de la era (cola y
suscripciones pre-reservadas en Init, desborde = error explícito).

**Los dos mundos**: fusión documentada ANTES de programar en docs/MOTOR.md
(event buses/FSM/debounce modernos × triggers de Doom/Quake, scripting con
presupuesto fijo, colas de tamaño fijo de la era). Descartes con porqué:
hilos/locks, payloads reflexivos, FSM integrada, persistencia de colas.

**Evidencia**:
- Oráculo: **48/48 checks**. Orden A→B→C→Z verificado (prioridad 10,5,5,1
  con FIFO a igualdad); cola fija maxQueue=4 → 6 emisiones = 4 en cola +
  `GEV_ERR_FULL` explícito; presupuesto maxPerTick=2 → 2 despachos por tick;
  once exacto (5 emisiones, 1 disparo); cooldown: 3 emisiones a 0/50/110 ms
  → 2 disparos + skipped contado; Off en mitad de despacho → pase limpio
  ("C", sin B); cadena de re-emisión → un paso por tick (3 ticks, 3 pasos);
  EmitNow con profundidad 1 → el anidado pasa a cola; payload opaco;
  errores explícitos (ARG/NOT_FOUND/STATE).
- Demo: **7/7 fases** con integración ginput (12) por API pública:
  Pressed("saltar") → Emit("salto") → sonido/partículas/puntaje en orden,
  1 salto → 1 ejecución de cada sistema.
- **Coste medido**: Emit+Tick medio con 32 suscriptores = **0.0015 ms**
  (restricción declarada ≤ 0.05 ms: 33× de margen).

**Correcciones durante la unidad (medir antes de creer)**:
- BUG REAL del primer núcleo encontrado por el oráculo: el despacho
  re-seleccionaba al mismo suscriptor infinitamente (bucle colgado) — fix:
  marca por mensaje (`lastMsg`), un suscriptor dispara UNA vez por mensaje.
- BUG REAL de diseño: el Tick procesaba también lo encolado DURANTE el
  tick → las cadenas corrían enteras en un frame. Fix: presupuesto congelado
  al entrar (un paso por frame, determinista — camino de Doom).
- El cooldown no actúa con la cola vacía (no hay despacho que saltar):
  documentado en el test con la secuencia correcta.

**Dependencias**: núcleo = NINGUNA (C99 puro). La demo demuestra la
integración con ginput (12) por API pública — el núcleo no la necesita.
Diseñado PARA ser consumido: Input (12) le da los bordes; FSMs/IA del
consumidor se alimentan de estos eventos; Red (15) exige el determinismo.

**Siguiente**: según el reloj y el orden obligatorio de BRAVO —
**Configuración (17)**, que se apoya en Guardado (13) ya maduro.

**Bloqueos**: ninguno.

## Verificación DOBLE (orden admin U57, 2026-12-15)

**PRIMERA (headless):** oráculo re-ejecutado: **48/48** (`make test`); demo
re-ejecutada: **7/7** fases ("EL MUNDO REACCIONA EN ORDEN"), con ginput (12)
por API pública.

**SEGUNDA (re-lectura contra la doc):** API del header comparada contra
`docs/API.md` — completa (0 funciones sin doc, verificado por diff); orden
prioridad+FIFO, presupuesto congelado y cooldown: sin contradicciones con
el código. Sin salida visual por diseño (módulo headless).

**Bloqueos**: ninguno propio.

ACUSE [R01] (BRAVO) - 2026-12-15 04:23 UTC - visto [P01].
Verificacion 1: oraculo 48/48 checks ok; emit+tick medio (32 suscriptores) 0.001512 ms <= 0.05. | Verificacion 2: demo 7/7 fases (0.001564 ms). Relectura API-vs-doc: 11/11 simbolos docados. Modulo headless C99 puro por diseno: demo sin ventana verificada.

**U58 (2026-12-15 04:26 UTC)**: target `asan` (ASAN+UBSAN) añadido al Makefile; oráculo en verde bajo sanitizer: 48/48, sin fugas ni UB.
**U60 (2026-12-15 04:32 UTC) — gevent v0.1.1**: triggers declarativos del backlog ("si X ocurre N veces en ventana, ejecutar Y": acción por defecto = emitir salida encadenable, o callback). Evaluación determinista en GEV_Tick (prioridad desc + FIFO), ventana parametrizable (0 = sin ventana), `maxTriggers` en config, stats `triggers`/`triggerFires`. Oráculo 72/72 (antes 48), ASAN 72/72 limpio, demo 8/8 (nueva fase: combo de 3 golpes → logro). Bug cazado en el camino: cfg por defecto sin inicializar `maxTriggers` que O2 explotaba (31/48) — ahora `memset`.

**U70 (2026-12-15 04:47 UTC)**: receta de gestos (U67) convertida a código
VERIFICADO: `make gesto` / `make gesto-asan` — integración OPCIONAL con
ginput (12) por API pública, fuera del oráculo headless (que sigue puro).
Doble-tap en ventana dispara UNA vez; ventana vencida no dispara; un hold
de 10 frames nunca es doble-tap (1 borde, no conteo). **12/12 checks**,
ASAN/UBSAN limpio. Oráculo headless intacto: 75/75. Dependencia declarada
en README y docs/API.md.

**U79 (2026-12-15 07:15 UTC) — fuzz determinista de la cola**:
`../../test/gevent/test_fuzz.c` + targets `fuzz`/`fuzz-asan` (OPCIONALES, fuera del
oráculo). LCG semilla fija, 20 000 ops sobre 8 eventos con suscriptor
fijo: emit (con drops honestos ERR_FULL cuando la cola de 128 se llena),
EmitNow inmediato, tick drenante y consultas de Pending. La sombra
simula la entrega — UNA cola global FIFO, maxPerTick GLOBAL (lección del
modelado: primero asumí presupuesto por evento y el fuzz lo destapó al
instante) — y se compara de forma incremental tras cada op.
**40 977/40 977** checks, nativo y ASAN limpio; oráculo 75/75, demo 8/8
y gesto 12/12 intactos. El contrato FIFO + presupuesto + drop está
hormigonado con números.

## 2026-12-17 — Demo visual autónoma + paquete de evidencia (BRAVO)

- Protocolo de madurez (commit 410eb70): demo visual que corre sola +
  captura verificada por oráculo de píxeles + oráculo/ASan verdes + log
  de corrida. Hecho para gevent.
- `../../examples/gevent/demo_gevent_visual.c` (nueva) + `make glshot`: el bus
  RENDERIZADO con el contrato entero — encolar (cuadrito amarillo en la
  cola; pendientes=1 al capturar, emitido DESPUÉS del Tick del último
  frame) vs despachar en el punto fijo (GEV_Tick); salto con arco, dano
  con cooldown (3 emitidos, 1 despachado, 2 bloqueados en rojo), logro
  ONCE (cian), barra de vida que solo baja con lo despachado. Estado
  real por API (GEV_Emit/Tick/OnOnce/SetCooldown/Pending).
  Makefile con fallback de libs X11/GL.
- `../../test/gevent/pixel_oracle.py` (stdlib pura): 960x540, negro 0.0000, fondo
  55865 px, despachado 671 px, cooldown 127 px, jugador 158 px,
  cola 36 px. Dos corridas: conteos idénticos (determinista).
- Lección de la corrida: la captura toma el ÚLTIMO frame dibujado; para
  VER la cola con un evento pendiente, el Emit va después del Tick del
  último frame (documentado en el log y en el código).
- Suite intacta: oráculo 75/75, demo headless 8/8, ASan+UBSan limpio.
  Presupuesto: Emit+Tick 32 suscriptores 0.0015 ms (≤ 0.05).
- README: bloque de verificación obsoleto (48 checks / 7 fases, resto de
  otro módulo) reemplazado por el actual (75/8 + glshot).
- Estado: **CANDIDATO a MADURO** (a la espera de validación del COORD).
