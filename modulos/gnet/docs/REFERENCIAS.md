# gnet — REFERENCIAS.md (puerta 1: referencias consultadas)

Unidad F0 de la cola del roadmap §3.1 sobre el módulo 15 (MADURO,
commit 0e98e42). Cero cambios en `src/`: la F0 añade la unidad de
verificación de la casa (oráculo gtest, fuzz, golden, presupuesto)
sobre el código existente.

## Fichas del cuartel consultadas

| Ficha | Qué miraba | Qué adopta gnet |
|---|---|---|
| `gnet/bravo-S2-sintesis-gnet.md` (BRAVO, síntesis de X10+X12+D19+D22) | El contrato de las 3 capas de red del engine: transporte, fiabilidad sobre datagramas, mensajería interna — y sus cinco formas replicables. | El contrato verificado en F0 sale de aquí: **enum Result propio** en la frontera (nunca errno — GNET_ERR_ARG/FULL/LINK/STATE/NOMEM), **loopback en memoria** como transporte por defecto (X12 net_ws.c:53-59, anillo; single-player no abre puerto), **fiabilidad mínima con UN canal seq/ack y reenvío** (X10 net_chan.c:1510-1534), **fakelag determinista** (X12 net_ws.c:1126-1215 — aquí `GNETWireCfg` con pérdidas por CONTADOR, jamás azar, para que el oráculo reproduzca cada pérdida). |
| `xash3d/bravo-X10-net-chan.md` (GPL-3, solo concepto) | Cómo endurece Xash el netchan de Quake: seq 30 bits + flags, un fiable en vuelo, cookie anti-spoof, rate. | Se verifica el lado QUE SÍ se adoptó (seq+ack con retransmisión por ticks, presupuesto de pendientes) y el que se DESCARTÓ por diseño propio: cookie anti-spoof y rate por cleartime son herencia Quake — gnet diseña presupuesto (`maxPending`, `maxMsg`, `ackTimeout`) y CRC32 por datagrama, sin copiar el formato del header (límite NO COPIAR de la ficha). |
| `handmade-hero/bravo-H2-replay-determinismo.md` | El replay bit-exacto como prueba de determinismo del motor (input grabado = sesión reconstruida). | El contrato lockstep de gnet (semilla + comandos = mismo estado; `GNET_LockstepSeed/Recorded/CmdAt` para grabar con gsave) se verifica en F0 contra este principio: la sesión grabada debe reproducir los comandos EXACTOS en orden, y dos gemelos con el mismo guion deben divergir en CERO bytes. |

No hay ficha específica de lockstep/snapshot delta en el cuartel
(buscado: netcode, reliable, lockstep, snapshot, udp). La fusión
moderno/época (ENet dos canales, Quake snapshot+delta, lockstep RTS,
GGPO input delay, CRC por paquete vs presupuestos 56k) ya está
documentada en `docs/MOTOR.md` §2-4 de la ronda de madurez; la F0 no
la reabre.

## Base vendored

Ninguna. gnet es implementación propia (C99 puro, 989 líneas); no se
incorpora código de terceros en esta unidad.

## Práctica del repo que se verifica

- Determinismo total: el tiempo es el TICK del juego (`GNET_PeerTick`),
  el cable de loopback tiene defectos por contador (`loseEvery`,
  `corruptEvery`, `latencyTicks`) — nunca rand, nunca reloj en la
  lógica. La F0 lo convierte en fuzz con pérdidas/corrupción
  deterministas y en golden byte a byte.
- Presupuestos fijos: cero malloc por tick tras `GNET_PeerNew`; FULL
  cabe en un datagrama o la config se rechaza (11 + 6*maxIds <= maxMsg).
- Presupuesto de coste ya medido en la madurez (tick de 2 peers con 64
  fiables = 0.0002 ms <= 0.05): la F0 lo convierte en `GT_Budget`.

## Qué se descarta y por qué

- Cookie anti-spoof y rate-limit de X10: formato del protocolo Quake —
  rediseño propio ya hecho; la F0 no lo reabre.
- Sockets/DNS/hilos (D19/X12): fuera del núcleo por diseño (vtable
  inyectable); el transporte real vive en la capa de proyecto.
- Rollback (GGPO completo): solo se adoptó input delay; rollback exige
  snapshot+restore del estado del juego, fuera de escala F0.

## Licencias

gnet: código propio del repo (C99). Fichas: notas internas de
auditoría, sin código copiado. Xash3D X10: GPL-3, SOLO
lectura-concepto (cero líneas). Defold D19/D22: Defold License 1.0,
lectura-concepto. Handmade Hero: notas de vídeo, lectura-concepto.
