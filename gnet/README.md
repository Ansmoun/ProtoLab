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
src/gnet.h             API pública (ciclo, canales, eventos, lockstep, wire)
src/gnet_core.c        núcleo: transporte vtable + loopback determinista,
                       canales fiable/rápido, CRC32, lockstep, journal
demo/demo_gnet.c       demo de 8 fases (sin ventana; la red no es visual)
tests/test_gnet.c      ORÁCULO: 213 checks (transporte, canales, defectos,
                       lockstep, sesión, coste)
docs/MOTOR.md          fusión de los dos mundos + hallazgos de implementación
ESTADO.md              log por versión (qué / por qué / evidencia)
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

Diseño y fusión de los dos mundos: [docs/MOTOR.md](docs/MOTOR.md).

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
Coste: tick de 2 peers con 64 fiables en vuelo 0.0002 ms (<= 0.05).
ASAN+UBSAN limpio, sin fugas (U3/U58).

## Límites honestos (v0.1)

Sin hilos: el tiempo es el tick del juego (`GNET_PeerTick`, una llamada por
frame). Integridad por CRC, no seguridad: sin encriptación ni firma (tarea
de la capa del proyecto). Transporte socket/NAT/descubrimiento de peers:
tarea del proyecto vía `GNET_SetTransport` (la vtable no toca el núcleo).
Mensajes de hasta `maxMsg` bytes (0 = 512): payloads mayores se fragmentan
en la capa del proyecto (`make fragmenta` lo verifica; OJO: el PRIMER byte
del body fiable es del protocolo — `0` = aplicación, `1`/`2` = lockstep/
eventos internos; un payload de aplicación que empiece por 1 o 2 se
interpreta mal. Prefija siempre con 0). Loopback simétrico por defecto; un
transporte de verdad necesita su propia cola de sockets. Detalles:
docs/MOTOR.md.
