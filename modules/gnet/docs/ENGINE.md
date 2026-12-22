# ENGINE.md — gnet (módulo 15): Red y NetCode

## 1. Qué ES aquí

Un módulo genérico para transferir datos de forma ESTABLE y SEGURA entre
proyectos: transporte INTERCAMBIABLE (el módulo no sabe si los bytes viajan
por memoria, por socket o por el bus de otro motor), canal fiable con
retransmisión e integridad, eventos y sesiones lockstep deterministas (misma
semilla + mismos inputs = mismo estado). C99 puro, presupuestos fijos, sin
hilos: TODO avanza con `GNET_Tick` del dueño del bucle — el tiempo es el
tick del juego, no el reloj del sistema (determinismo primero).

## 2. Mundo moderno — motores maduros

- **ENet/RakNet (canal doble):** fiable-ordenado para lo importante, rápido
  sin ACK para el estado que caduca. Dos canales, no uno.
- **Quake/Unreal (snapshot + delta):** el estado que caduca nunca se
  retransmite; lo fiable solo lleva eventos y control.
- **Lockstep de RTS (Age of Empires, StarCraft):** los jugadores intercambian
  solo COMANDOS; cada máquina simula lo mismo con la misma semilla. Barato
  en ancho de banda, determinista por diseño.
- **GGPO (input delay / rollback):** el retardo de input deliberado como
  moneda de cambio de la estabilidad.
- **Integridad:** checksum por paquete (CRC32) antes de confiar en los bytes.

Se toma: los dos canales (fiable-ordenado + rápido), lockstep de comandos
con semilla, retardo de input parametrizable, CRC32 por paquete.

## 3. Mundo de época — hardware limitado

- **Módems de 56k y LAN parties (Doom/Quake serial, 90s):** paquetes
  PEQUEÑOS y de tamaño acotado; el ancho de banda es un presupuesto, no un
  detalle. Retransmitir solo lo no reconocido, con contador de intentos.
- **Consolas y arcade (era 16-bit, link cable):** sin hilos y sin reloj
  compartido: las dos máquinas avanzan cuando AMBAS tienen los datos del
  tick. El "tiempo" es el tick lógico.
- **Replays deterministas (rts de los 90):** la sesión entera cabe en
  semilla + lista de comandos. Grabar la sesión ES poder reconstruirla.

Se toma: presupuestos de paquete y de pendientes, ACK explícito con
retransmisión por ticks, lockstep estricto "cuando todos tienen el tick",
y la sesión como semilla+comandos (grabable con gsave, módulo 13).

## 4. La FUSIÓN — qué se toma de cada lado y por qué

| Decisión | De dónde | Por qué |
|---|---|---|
| Transporte intercambiable (vtable) | moderno (ENet sobre sockets) | loopback primero, socket después; el módulo no se casa con nadie |
| Canal fiable-ordenado con ACK en ticks | ambos | sin hilos (época), con contadores y timeout (moderno) |
| Canal rápido "último gana" | moderno (snapshot) | el estado que caduca no merece retransmisión |
| CRC32 por paquete, descarte corrupto | ambos | integridad antes que velocidad |
| Lockstep: semilla + comandos, avance cuando todos llegan | época (RTS) | determinismo verificable: mismo estado = mismo hash |
| Retardo de input parametrizable | moderno (GGPO) | tolera latencia sin romper el determinismo |
| Presupuestos: pendientes, cmd, evento, MTU | época | desborde = error honesto, nunca crecer |
| Eventos fiables con callback/poll | moderno | la capa de juego no quiere saber de paquetes |
| Jitter determinista por seq en la retransmisión (ackTimeout + seq&7) | U3, hallazgo propio | con pérdidas PERIÓDICAS deterministas, un timeout fijo por ráfaga entra en resonancia: los mismos seqs caen siempre en el slot perdido (medido: 3/12 entregados en 120 ticks). El jitter decorrela los relojes por paquete sin romper el determinismo (9/9 combinaciones pérdida×timeout convergen) |

Descartes explícitos: socket real (siguiente transporte; el sandbox no tiene
red y el diseño no lo necesita), encriptación TLS (capa encima, no núcleo),
rollback completo de GGPO (replay determinista ya cubre la sesión), ups de
compresión de snapshot (módulo 9 la da por API si existe).

## 5. Composición por capas

- gnet NO reimplementa persistencia: la sesión (semilla + comandos) se
  graba con la API pública de **gsave (13)** — `GSv_Init`/`GSv_PutBlock`/
  `GSv_GetBlock` — y eso ES el replay y la reconstrucción de una
  reconexión. La demo lo demuestra: sesión lockstep → bloque de gsave →
  replay exacto en un peer nuevo SIN red, mismo hash de estado.
  Dependencia declarada: gsave. Nada de gsave se copia.
- Los motores del ecosistema solo necesitan `GNET_Send*/Receive*` por peer.
- **Snapshot delta (A4, v0.2.0)**: capa de estado autoritativo sobre los
  mismos datagramas — Quake/Unreal en miniatura. Host publica i32 por id;
  emite FULL cada `fullEvery` ticks y DELTA (ids cambiados contra el último
  emitido) entre medias; tick sin cambios = 0 bytes. Los snapshots viajan
  por tipos de paquete propios (`PK_SNAP`/`PK_SNAPREQ`, último-gana cada
  sentido): no roban canal al usuario y heredan CRC/latencia/pérdidas del
  loopback. El cliente aplica DELTA solo si su base coincide con su estado;
  con hueco se queda CONGELADO (nunca mezcla estados) y pide resync cada 4
  ticks hasta el FULL de corrección. Presupuesto de datagrama validado en
  Start (12 + 6*maxIds <= maxMsg); si los cambios no caben, el host emite
  FULL. Sin malloc por tick tras Start.

## 6. Coste declarado (contrato, verificado en el oráculo)

- `GNET_PeerTick` O(pendientes + llegadas), sin malloc por tick (buffers
  fijos de presupuesto).
- Tick de 2 peers con 64 mensajes fiables en vuelo ≤ 0.05 ms.
- Lockstep: sincronizar un tick O(comandos), cero asignaciones.

## 7. Lecciones de las bases del ecosistema (revisadas, NO copiadas)

## 8. Hallazgos de la U3 (bugs cazados con la demo determinista)

1. **Resonancia pérdida-retransmisión:** timeout fijo global + pérdida
   periódica = livelock parcial (los mismos seqs recaen en el slot caído).
   Mitigado con jitter determinista por seq (ver §4). Lección: la
   determinidad del cable de pruebas ES una condición de laboratorio que
   encuentra fallos que una red aleatoria escondería durante meses.
2. **Eventos no fiables de verdad:** `GNET_SendEvent` enviaba un datagrama
   único sin pending ni retransmisión aunque su doc prometía canal fiable:
   con pérdida 1/3 el evento moría para siempre (la demo lo cazó). Ahora
   los eventos viajan como REL con kind propio (REL_EVT), retransmitidos
   y EN ORDEN, con contrapresión honesta (sin hueco en la cola = no se
   reconoce = el emisor retransmite).
3. **Un byte de menos:** el body del evento contaba 4 de cabecera cuando
   lleva 5 (kind+id+len): el receptor copiaba el payload desplazado y el
   primer byte del mensaje era basura. El oráculo lo validaba por id/len
   y no lo veía; la demo, que compara el CONTENIDO, sí.

open-aurum porta un protocolo con el bloque de red OMITIDO (setSendSaveData,
makeDataPacket, handleReadData esperan un transporte): lección inversa — el
transporte debe ser UNA vtable inyectada, no una suposición de sockets. La
capa de fiabilidad de gnet se construye para que ESE hueco se llene aquí.
