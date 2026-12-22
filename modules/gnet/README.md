# ProtoLab — gnet (módulo 15: Red y NetCode)

Transferencia de datos ESTABLE y SEGURA entre instancias del juego, con el
transporte como una **vtable intercambiable**: el módulo no sabe si los bytes
viajan por memoria (loopback con defectos deterministas), por socket o por el
bus de otro motor. Canal fiable-ordenado con ACK y retransmisión, canal rápido
"último gana", eventos fiables en orden, CRC32 por paquete, corte/reconexión y
sesiones **lockstep deterministas** (misma semilla + mismos comandos = mismo
estado, grabable como replay).

C99 puro, **sin raylib ni hilos**: todo avanza con el tick del dueño del bucle.
Reciclable = extraíble: copia la carpeta y usa `src/gnet.h`.

```
src/gnet.h             API pública (ciclo, canales, eventos, lockstep, wire, snapshot)
src/gnet_core.c        núcleo: transporte vtable + loopback determinista,
                       canales fiable/rápido, CRC32, lockstep, journal
../../examples/gnet/demo_gnet.c       demo de 8 fases (sin ventana; la red no es visual)
../../test/gnet/test_gnet.c      ORÁCULO: 213 checks (transporte, canales, defectos,
                       lockstep, sesión, coste)
docs/ENGINE.md          fusión de los dos mundos + hallazgos de implementación
STATUS.md              log por versión (qué / por qué / evidencia)
```

## En 10 líneas

```c
GNETPeer* yo = GNET_PeerNew(NULL);        // presupuestos por defecto
GNETPeer* el = GNET_PeerNew(NULL);
GNETWireCfg w = { .latencyTicks = 2, .loseEvery = 3 };  // cable malo
GNET_Link(yo, el, &w);                    // loopback determinista

GNET_SendReliable(yo, "importante", 10);  // fiable, en orden, retransmite
GNET_SendFast(yo, &estado, sizeof estado); // último gana, sin ACK
GNET_SendEvent(yo, EVT_LOGRO, "x", 1);    // fiable, en orden, con id

for (;;) {                                // por frame del juego
    GNET_PeerTick(yo); GNET_PeerTick(el);
    while (GNET_ReceiveReliable(el, buf, sizeof buf) > 0) { /* ... */ }
}
GNET_PeerFree(yo); GNET_PeerFree(el);
```

Lockstep: `GNET_LockstepStart(peer, semilla, jugadores, yo, retardo)` → cada
tick `GNET_Rand` + `GNET_LockstepSubmit` de tu comando →
`GNET_LockstepCanAdvance` / `GNET_LockstepAdvance`. El journal
(semilla+comandos) se graba con **gsave (13)** por su API pública y ES el
replay: la demo reconstruye la sesión en un peer nuevo sin red, mismo hash.

## Compilar y verificar

```sh
make test      # oráculo: 213 checks (debe estar verde)
make demo      # demo de 8 fases; sale 0 solo si TODO pasó
make asan      # oráculo bajo ASAN+UBSAN, fugas incluidas
```

Diseño y fusión de los dos mundos: [docs/ENGINE.md](docs/ENGINE.md).

## API pública completa

El flujo principal (PeerNew → Link → Send → PeerTick → Receive → PeerFree)
está en "En 10 líneas". Resto de la superficie (referencia canónica:
`src/gnet.h`):

| Símbolo | Papel |
| --- | --- |
| `GNET_SetTransport` | transporte inyectable por vtable (socket propio sin tocar el núcleo) |
| `GNET_Unlink` | desenchufa el peer de su transporte |
| `GNET_Inject` | entrada de un datagrama desde un transporte externo (integra por CRC) |
| `GNET_WireCut` / `GNET_WireRestore` | corte y reconexión del cable; los fiables pendientes se retransmiten solos |
| `GNET_LinkUp` | ¿hay noticias recientes del otro lado? (linkTimeout) |
| `GNET_ReceiveFast` | poll del canal rápido "último gana" |
| `GNET_ReceiveEvent` | poll de eventos fiables con `eventId` (en orden, retransmitidos) |
| `GNET_LockstepSeed` / `GNET_LockstepRecorded` | semilla de la sesión y comandos grabados (replay con gsave) |
| `GNET_LockstepCmdAt` | comando grabado i-ésimo (jugador, bytes, len) para el replay |

### Snapshot: estado autoritativo (v0.2.0, A4 del MANIFIESTO)

| Símbolo | Papel |
| --- | --- |
| `GNET_SnapHostStart` / `GNET_SnapClientStart` | rol de cada peer; valida el presupuesto (un FULL cabe en un datagrama) |
| `GNET_SnapStop` | libera el estado del rol |
| `GNET_SnapHostPublish` / `GNET_SnapHostGet` | staging del host (i32 por id) y lectura |
| `GNET_SnapHostTick` | 1/tick: atiende resyncs (FULL inmediato), emite FULL por cadencia o DELTA de cambiados; sin cambios = 0 bytes |
| `GNET_SnapClientTick` | 1/tick: aplica FULL siempre, DELTA solo con base==seq aplicado; con hueco se congela y pide resync (repite cada 4 ticks) |
| `GNET_SnapClientReady` / `GNET_SnapClientSeq` / `GNET_SnapHostSeq` | estado de la réplica para el oráculo y el juego |
| `GNET_SnapClientGet` | lectura del estado replicado |

## Garantías (verificadas por el oráculo)

FIABILIDAD: canal fiable-ordenado con ACK por ticks y retransmisión con
jitter determinista por seq (sin resonancia de pérdidas); canal rápido
"último gana" con contrapresión; eventos fiables (kind=2) retransmitidos y
EN ORDEN. INTEGRIDAD: CRC en cada datagrama; corrupto = descartado con
conteo. RECONEXIÓN: `WireCut`/`WireRestore` — los fiables pendientes se
retransmiten solos cuando el cable vuelve; `LinkUp` detecta el peer
muerto. DETERMINISMO: lockstep semilla+comandos con input delay (GGPO) y
PRNG xorshift32 de sesión; la sesión grabada (seed + comandos en orden) da
replay EXACTO vía gsave. Cable de defectos DETERMINISTAS (latencia,
pérdida cada N, corrupción cada N: el oráculo reproduce cada pérdida).
Coste: tick de 2 peers con 64 fiables en vuelo 0.0002 ms (<= 0.05,
`GT_Budget` 2026-12-18). ASAN+UBSAN limpio, sin fugas (U3/U58 y F0).

Verificación F0 (gtest, 2026-12-18): oráculo 226 checks + snapshot A4
245 + fragmentation 37, todos en verde; FUZZ 100000 iteraciones (semilla
0x6E4BE7) con 3 modos exactos (fiable bajo defectos = prefijo en orden
byte a byte; rápido último-gana con wire calculado; lockstep con replay
grabado exacto) y golden `../../test/gnet/golden/fuzz_sesion_v1.bin` (regen ×2
sha256 idéntico 755017c5…). El fuzz CAZÓ un bug real de protocolo
(payload APP confundido con evento/lockstep por su primer byte) —
corregido con tag explícito y regresión en el oráculo. Detalles en
`../../test/gnet/last_run.log`.

Snapshot delta (v0.2.0): los snapshots viajan por tipos de paquete PROPIOS
(PK_SNAP/PK_SNAPREQ, último-gana cada sentido) — no roban mensajes al canal
FAST de gameplay ni a los eventos del usuario. El cliente NUNCA mezcla
estados: con hueco queda congelado en el último bueno hasta el FULL de
corrección. Un FULL cabe en un datagrama o el Start lo rechaza
(12 + 6*maxIds <= maxMsg).

## Límites honestos (v0.2)

Sin hilos: el tiempo es el tick del juego (`GNET_PeerTick`, una llamada por
frame). Integridad por CRC, no seguridad: sin encriptación ni firma (tarea
de la capa del proyecto). Transporte socket/NAT/descubrimiento de peers:
tarea del proyecto vía `GNET_SetTransport` (la vtable no toca el núcleo).
Mensajes de hasta `maxMsg` bytes (0 = 512): payloads mayores se fragmentan
en la capa del proyecto (`make fragmentation` lo verifica). El body fiable
viaja ETIQUETADO por el módulo (`0` = aplicación, `1`/`2` = lockstep/
eventos internos): el payload de aplicación puede EMPEZAR por cualquier
byte y jamás se interpreta (fix F0 2026-12-18, antes se comía un payload
que empezara por 1 o 2). Loopback simétrico por defecto; un
transporte de verdad necesita su propia cola de sockets. Detalles:
docs/ENGINE.md.

## Demo visual (madurez autónoma)

Dos peers reales del núcleo enlazados con el cable de defectos
deterministas (latencia 1, pérdida 1/7): el HOST publica 4 ids en órbitas,
el CLIENTE replica con FULL/DELTA + resync por `GNET_SnapClientTick`. La
ventana dibuja ambos estados lado a lado (barras verdes = verdad del host,
azules = réplica del cliente), el banner CONVERGIDO (los 4 ids iguales y
seq sincronizadas) y los contadores del cable (`GNET_Stats`).

```sh
make glshot   # corre 240 ticks deterministas, deja ../../examples/gnet/capture_final.png
              # y pasa ../../test/gnet/pixel_oracle.py (oráculo de píxeles, stdlib)
```

## Presupuesto de rendimiento

Tick de 2 peers con 64 fiables en vuelo: 0.0002–0.0004 ms a -O2 nativo
(contrato <= 0.05 ms). Cero malloc por tick tras `New`/`Start`. Bajo
ASan/UBSan (-O1 instrumentado) el mismo tick mide ~0.0006 ms: los
contratos se certifican a -O2 nativo (precedente gconf/gphys).

## Madurez autónoma

Paquete de evidencia: `../../examples/gnet/capture_final.png` (corrida real raylib 6 con
`make glshot`), `../../test/gnet/pixel_oracle.py` (falla si pantalla negra o falta
el render esperado), `../../test/gnet/last_run.log` (oráculo 219 + snapshot
245 + fragmentation 37/37 + demo 8/8 + ASan limpio + coste, con fecha).
