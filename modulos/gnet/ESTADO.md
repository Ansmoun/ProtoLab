# ESTADO — ProtoLab/gnet (módulo 15, Red y NetCode)

## v0.1.0 — U1+U2: núcleo completo (2026-12-15)

**Qué**: transporte vtable inyectable con loopback de defectos DETERMINISTAS
(latencia, pérdida cada N, corrupción cada N — reproducible al byte, nada de
azar); canal fiable-ordenado (seq/ACK wantSeq, retransmisión por ticks, ACK
acumulado); canal rápido último-gana; eventos con id; CRC32 por paquete con
descarte honesto (contadores de lo perdido/podrido); corte y reconexión del
cable con recaída automática de pendientes y LinkUp por noticias; ping/pong;
lockstep determinista (semilla + xorshift32 `GNET_Rand`, comandos por el canal
fiable con retardo de input, avance cuando TODOS tienen el tick); journal de
sesión (semilla+comandos) para replay; presupuestos fijos parametrizables
(maxPending 64, maxMsg 512, cmdCap 64, maxQueued 64, ackTimeout 8,
linkTimeout 20 — todo 0=defecto).

**Evidencia**:
- Oráculo 213/213 checks (-O2) y limpio bajo ASAN+UBSAN.
- Coste verificado: tick de 2 peers con 64 fiables en vuelo = 0.0006 ms
  (contrato ≤ 0.05 ms), cero malloc por tick.
- Bug cazado y corregido: LSCMD de un tick FUTURO no se reconoce (si no,
  deadlock: el emisor espera un ACK que el receptor nunca dará).

## v0.1.1 — U3: demo de 8 fases + docs (2026-12-15)

**Qué**: demo sin ventana que demuestra TODO el módulo sobre el cable malo:
fiable en orden (12 mensajes con latencia 2 y pérdida 1/3), rápido
último-gana (6 snapshots, el último vivo gana sin retransmisión), integridad
(CRC descarta el paquete podrido), corte de 22 ticks + reconexión (el fiable
pendiente recae SOLO al volver el cable), eventos fiables en orden, lockstep
en dos peers (misma semilla = mismo hash; 3 sesiones), sesión persistente
(journal → bloque de gsave 13 → replay exacto en un peer nuevo SIN red, mismo
hash de estado) y coste dentro del contrato.

**Bugs cazados por la demo (corregidos en el núcleo)**:
1. **Resonancia pérdida-retransmisión**: timeout fijo + pérdida periódica
   determinista = los mismos seqs caen siempre en el slot perdido (medido:
   3/12 entregados en 120 ticks; 12/12→4/12 con backoff por ráfaga, que NO
   decorrelata porque todos los pendings comparten sendTick). Arreglo:
   jitter determinista por seq (`ackTimeout + seq&7`). 9/9 combinaciones
   pérdida×timeout convergen; oráculo sigue 213/213.
2. **Eventos fire-and-forget**: `GNET_SendEvent` no reservaba pending ni
   retransmitía pese a documentarse fiable — con pérdida 1/3 el evento moría.
   Ahora viaja como REL con kind `REL_EVT`: retransmitido, en orden y con
   contrapresión honesta (cola llena = no se reconoce = retransmite).
3. **Off-by-one del body de evento** (cabecera 5 bytes contados como 4): el
   receptor copiaba el payload desplazado; el oráculo no lo veía (validaba
   id/len) pero la demo compara CONTENIDO y sí.

**Evidencia**:
- Oráculo **213/213** (-O2) y demo **8/8**; ASAN+UBSAN limpio CON detección
  de fugas activada (además se corrigió el peer huérfano del propio oráculo).
- El Makefile `asan` ya no desactiva `detect_leaks`.

**Siguiente**: módulo 9 (Físicas) según la lista BRAVO; gnet queda maduro:
núcleo + oráculo + demo + docs, con el transporte de sockets como único
pendiente declarado (el diseño ya lo admite: es otra vtable).

ACUSE [R01] (BRAVO) - 2026-12-15 04:23 UTC - visto [P01].
Verificacion 1: oraculo 213/213; Tick de 2 peers con 64 fiables en vuelo 0.0002 ms <= 0.05. | Verificacion 2: demo 8/8 fases (0.0004 ms), incluye sesion persistente semilla+comandos a gsave con replay exacto. Relectura API-vs-doc: 24/24 simbolos docados (seccion "API publica completa" anadida). Modulo headless C99 puro por diseno (transporte inyectable).

**U73 (2026-12-15 04:57 UTC)**: receta de fragmentación convertida a código
VERIFICADO: `make fragmenta` / `make fragmenta-asan` — payloads de 503,
504 y 1500 bytes troceados a <= 512 (cabecera id/idx/total/len de la capa
de proyecto), reensamblados byte a byte en orden sobre el canal fiable.
**37/37 checks**, ASAN/UBSAN limpio. Oráculo intacto: 219/219. Descubrimiento
de la receta (docado en README): el primer byte del body fiable es del
protocolo (0 = aplicación, 1/2 = lockstep/eventos internos) — un payload
que empiece por 1/2 se interpreta mal y se descarta en silencio; la receta
prefija con 0 (REL_APP).
