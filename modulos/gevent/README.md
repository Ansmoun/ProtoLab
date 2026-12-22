# ProtoLab — gevent (módulo 10: Motor de Eventos)

Bus de eventos "si X ocurre, ejecutar Y" para raylib y para cualquier
proyecto del ecosistema: **"ocurre" y "se ejecuta" son momentos distintos** —
el emisor encola (O(1)), el bus despacha en UN punto fijo del frame
(`GEV_Tick`), con prioridad descendente + FIFO (determinista, lo exige el
NetCode del módulo 15). Presupuestos de la era: cola y suscripciones de
tamaño fijo, cero malloc en el camino caliente; garantías modernas: `once`,
cooldown por suscriptor, desconexión segura en mitad de despacho, re-entrada
acotada (`EmitNow` con profundidad parametrizable).

C99 puro, **sin dependencias** (la integración de gestos con ginput, 12,
es OPCIONAL: `make gesto` la compila y verifica por API pública, fuera del
oráculo headless). Reciclable = extraíble: copia la carpeta y
usa `src/gevent.h`.

```
src/gevent.h            API pública (suscripción, emisión, tick, stats)
src/gevent_core.c       núcleo: cola fija, despacho por prioridad, cooldown
../../examples/gevent/demo_eventos.c     demo "si saltas, el mundo reacciona" (8 fases, con
                        integración ginput por API pública)
../../test/gevent/test_gevent.c     ORÁCULO: 75 checks
../../test/gevent/test_gestos.c     integración de gestos con ginput (opcional, make gesto)
docs/MOTOR.md           qué ES un evento aquí: fusión de los dos mundos
docs/API.md             referencia completa + receta + errores comunes
ESTADO.md               log por versión (qué / por qué / evidencia)
```

## En 8 líneas

```c
GEV_Init(NULL);
GEV_On("jugador_muere", respawn, &jugador, 10);
GEV_OnOnce("primer_enemigo", dar_logro, NULL, 5);
GEV_SetCooldown(id_danio, 500.0f);          // el daño no spamea

GEV_Emit("jugador_muere", &info, TAG_JUEGO); // desde cualquier sistema
GEV_Tick(frameTime * 1000.0f);               // punto fijo del frame
```

Referencia completa: [docs/API.md](docs/API.md). Diseño y fusión:
[docs/MOTOR.md](docs/MOTOR.md).

## F0: filtro por tag + tráfico del bus (v0.2.0)

**Suscripción con filtro** — el suscriptor declara qué tags acepta
(parte de la suscripción, no un if del callback):

```c
/* solo golpes del jugador: (tag & 0xF) == 1 */
int id = GEV_OnTag("danio", fn, ud, prioridad, 1, 0xF);
/* mask == 0 = sin filtro (GEV_On es exactamente esto) */
```

Un evento filtrado NO cuenta como skip; la prioridad se evalúa solo
entre los que pasan. **Tráfico por evento** — tabla fija de 16 nombres
en orden de primera aparición, contada en el bus (no en los clientes):

```c
for (uint32_t i = 0; i < GEV_TrafficCount(); i++) {
    const GEVTraffic* tr = GEV_TrafficAt(i);
    /* tr->nombre + emitted/dispatched/skipped/drops */
}
```

`Init` resetea el tráfico; tabla llena = deja de rastrear (el global
sigue contando todo). Diseño: `docs/DISENO-F0.md` + referencias en
`docs/REFERENCIAS-F0.md`.

## Compilar y verificar

```sh
make test      # oráculo: 75 checks
make demo      # 8 fases; sale 0 solo si TODO pasó
make glshot    # demo visual autónoma: el bus renderizado (cola visible,
               # cooldown, once), 240 frames headless (xvfb+llvmpipe)
               # + oráculo de píxeles
```

La captura de evidencia es `../../examples/gevent/captura_final.png` (producida por
`make glshot`, verificada por `../../test/gevent/pixel_oracle.py` — stdlib pura:
0% negro, cola + despachados + cooldown + jugador); resumen en
`../../test/gevent/ultima_corrida.log`.

## Garantías (verificadas por el oráculo)

- **Determinismo**: misma emisión → mismo orden (prioridad desc., FIFO a
  igualdad); lo encolado DURANTE el tick espera al siguiente (cadena de
  Doom: un paso por frame).
- **Presupuesto**: `maxPerTick` acota el despacho; cola llena = `GEV_ERR_FULL`
  explícito; desbordar nunca hace malloc por sorpresa.
- **Cooldown por suscriptor** con reloj inyectado (deltaMs del juego):
  determinista.
- **Desconexión segura** en mitad de despacho; `once` exacto.
- **Coste medido**: Emit+Tick con 32 suscriptores = 0.0015 ms (contrato
  ≤ 0.05 ms).

## Triggers declarativos (v0.1.1)

Además del bus, triggers del estilo "si ENTRADA ocurre VECES en una ventana
de tiempo, disparar la acción por defecto (EMITIR salida, encadenable) y/o
un callback":

```c
GEVTriggerDef t = {.entrada="golpe", .salida="combo", .veces=3, .ventanaMs=200};
GEV_Trigger(&t);
```

Evaluación determinista en el punto fijo del frame; la salida entra en cola
y se despacha en el tick siguiente (un paso por frame, cadenas Doom).

## Límites honestos (v0.1)

Un hilo, un bus (singleton); coincidencia exacta de nombres (sin filtros);
la cola vive un frame (persistencia es trabajo de gsave/13); callbacks
planos con user-data (sin closures); reloj = deltaMs del juego.
Detalles: docs/MOTOR.md §6.
- Fuzz determinista de la cola: `make fuzz` / `make fuzz-asan` (OPCIONAL,
  fuera del oráculo) — 20k ops con semilla fija, cola global FIFO,
  maxPerTick global y drops honestos, verificados contra sombra. 40 977
  checks en verde.
