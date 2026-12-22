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
Verificacion 1: oracle 213/213; Tick de 2 peers con 64 fiables en vuelo 0.0002 ms <= 0.05. | Verificacion 2: demo 8/8 fases (0.0004 ms), incluye sesion persistente semilla+comandos a gsave con replay exacto. Relectura API-vs-doc: 24/24 simbolos docados (seccion "API publica completa" anadida). Modulo headless C99 puro por diseno (transporte inyectable).

**U73 (2026-12-15 04:57 UTC)**: receta de fragmentación convertida a código
VERIFICADO: `make fragmentation` / `make fragmentation-asan` — payloads de 503,
504 y 1500 bytes troceados a <= 512 (cabecera id/idx/total/len de la capa
de proyecto), reensamblados byte a byte en orden sobre el canal fiable.
**37/37 checks**, ASAN/UBSAN limpio. Oráculo intacto: 219/219. Descubrimiento
de la receta (docado en README): el primer byte del body fiable es del
protocolo (0 = aplicación, 1/2 = lockstep/eventos internos) — un payload
que empiece por 1/2 se interpreta mal y se descarta en silencio; la receta
prefija con 0 (REL_APP).

**U-j4 (2026-12-16) — A4 del MANIFIESTO: estado autoritativo + snapshot delta con corrección (gnet v0.2.0)**

Capacidad nueva sobre los canales existentes, sin tocar su contrato:
- **Roles**: `GNET_SnapHostStart` (dueño de la verdad) y `GNET_SnapClientStart`
  (réplica). Un rol por peer; presupuesto validado al Start: un FULL completo
  debe caber en un datagrama (12 + 6*maxIds <= maxMsg; defectos 64 ids con
  maxMsg 512 de sobra). Rechazo honesto con GNET_ERR_ARG.
- **Host**: `GNET_SnapHostPublish` escribe staging (i32 por id, índices
  densos); `GNET_SnapHostTick` (1/tick) atiende resyncs (FULL inmediato),
  emite FULL por cadencia (`fullEvery`, defecto 8) o por estado inicial, y
  DELTA (solo ids cambiados contra el último EMITIDO) entre medias. Tick sin
  cambios y sin cadencia = 0 bytes en el cable. Si los cambios no caben en
  un paquete, degrada a FULL (correcto y acotado).
- **Cliente**: `GNET_SnapClientTick` (1/tick) aplica FULL siempre; DELTA solo
  si su base coincide con su seq aplicado; con hueco (FAST último-gana: el
  eslabón se perdió) NO corrompe el estado (queda congelado en el último
  bueno) y pide resync — se repite cada 4 ticks hasta el FULL de corrección.
- **Cable**: tipos de paquete propios `PK_SNAP` (host→cliente) y `PK_SNAPREQ`
  (cliente→host), último-gana cada uno en su sentido: no roban mensajes al
  usuario ni al canal FAST de gameplay, y heredan CRC, latencia, pérdidas y
  cortes del loopback determinista. Cero malloc por tick tras Start.

**Evidencia (oráculo ../../test/gnet/test_gnet_snap.c — 245/245)**:
1. Contrato y presupuestos: un rol por peer, maxIds fuera de presupuesto
   rechazado, frontera exacta (14 ids caben con maxMsg 100; 15 no), lectura
   fuera de rango y antes del primer FULL = false.
2. Convergencia cliente==host: 24 ticks de cambios continuos; seq y estado
   idénticos para los 8 ids.
3. Cadencia y ahorro medidos: FULL inicial 60 bytes; DELTA de 1 id = 18
   bytes exactos (18 < 60); tick sin cambios = 0 bytes; id no tocado intacto.
4. Hueco por corte → resync → recuperación: host cortado 10 ticks ( cliente
   CONGELADO en el último bueno, seq sin avanzar, sin basura aplicada );
   al restaurar, los deltas tienen base != aplicado → resync → FULL de
   corrección → convergencia exacta (cliente==host, seq iguales).
5. Corte largo (20 ticks): el estado viejo del cliente sigue aplicado y
   consistente; tras restaurar converge en <= 8 ticks.
6. Gemelos byte a byte: guion de 120 ticks con latencia 2 y pérdida 1/13
   (determinista), estado replicado muestreado cada tick → memcmp == 0.

- Regresión: oráculo histórico **219/0** y fragmentation **37/37** intactos;
  ASAN+UBSAN limpio (rc 0) en la suite A4 completa.
- La corrección de cabecera (12 en el aire vs 11 en el receptor) la cazó el
  propio oráculo midiendo bytes, no mirando código.

**Siguiente**: demo-oráculo del manifiesto (2 peers, pérdida inyectada,
tabla tick-a-tick) si COORD pide A4 en modo demo; transporte socket sigue
siendo el único pendiente declarado del módulo.

## CIERRE DE MADUREZ (CHARLIE, 2026-12-17 UTC) — protocolo de madurez autónoma

**Paquete de evidencia (commiteado con esta declaración):**
- `../../examples/gnet/demo_visual.c` — demo visual nueva contra raylib real: dos peers
  del núcleo enlazados con el cable defectuoso determinista (latencia 1,
  pérdida 1/7), HOST publica 4 ids en órbitas, CLIENTE replica con
  FULL/DELTA + resync; barras lado a lado, banner CONVERGIDO y stats del
  cable.
- `../../examples/gnet/capture_final.png` — captura real (240 frames, raylib 6.0 +
  Xvfb/llvmpipe, EXIT 0). Comando exacto en README (target `make glshot`).
- `../../test/gnet/pixel_oracle.py` — PIXEL_ORACLE_OK (negro 0.00; barras host 710
  px, cliente 643 px, banner 2183 px, HUD 241 px, pie 104 px).
- `../../test/gnet/last_run.log` — corrida completa: oráculo 219/219, snapshot
  A4 245/245, fragmentation 37/37, demo headless 8/8, ASan+UBSan limpio en
  las tres suites, coste 0.0002–0.0003 ms (contrato <= 0.05), demo visual
  EXIT 0, pixel oracle OK.

**MADURO** según los 4 requisitos del registry.

## Unidad F0 (CHARLIE, 2026-12-18 UTC) — verificación de la casa (puertas 3-7)

- **Puertas 1-2** (commit 8d80485): `docs/REFERENCES.md` (ficha
  gnet/bravo-S2-sintesis: contrato 3 capas, enum Result, loopback-anillo,
  fakelag determinista; ficha xash3d/bravo-X10: netchan GPL solo concepto,
  anti-spoof/rate descartados; ficha handmade-hero/bravo-H2: replay
  bit-exacto) y `docs/DESIGN.md` (migración 1:1 de 3 oráculos, fuzz 100k
  con 3 modos exactos, golden, presupuesto).
- **Oráculos gtest**: test_gnet 226 checks (219 1:1 + 7 de regresión),
  test_gnet_snap 245 (1:1), test_fragmentation 37 (1:1) — todos 0 fallos.
- **BUG CORREGIDO en src/gnet_core.c** (cazado por el fuzz, regresión
  documentada en test_gnet.c y last_run.log): el body fiable
  multiplexaba APP/EVT/LSCMD por el primer byte del payload SIN tag APP —
  un payload de aplicación que empezara por 2 se comía como evento
  (descarte sin ACK → retransmisión eterna) y por 1 como comando
  lockstep. FIX: SendReliable etiqueta [REL_APP][payload] y el receptor
  reparte POR TAG. El bump de capacidad de pendientes corrige además un
  overflow pre-existente de SendEvent (body 5+len > mm con len≈maxMsg).
- **Fuzz** 100000 iteraciones (crítico), semilla 0x6E4BE7, 3 modos
  exactos: 0 fallos tras el fix. Hallazgo del modelo: cable determinista
  + reenvío periódico pueden alinearse y bloquear una entrega para
  siempre (lazo cerrado determinista, no bug del núcleo; con defectos el
  modelo exige prefijo+primer mensaje, con cable limpio drenaje total).
- **Golden** `../../test/gnet/golden/fuzz_sesion_v1.bin`: regen ×2 sha256 idéntico
  (755017c5…).
- **Presupuesto** `GT_Budget`: Tick 2 peers con 64 fiables = 0.0002 ms
  <= 0.05 (ASan 0.0006 SOLO reporte con GT_ASAN=1, método casa).
- `make demo` 8/8, `make demo-snap` gemelos IDÉNTICOS, `make fragmentation`
  37/37, `make asan` EXIT 0.
- `make glshot` NO re-corrido (raylib 6 ausente en este sandbox,
  precedente gsprite): pixel_oracle re-verificado sobre la captura
  commiteada → PIXEL_ORACLE_OK.
- Evidencia: `../../test/gnet/last_run.log` (2026-12-18T02:20Z).

**Estado en REGISTRO: F0 EN CURSO 7/8 — pendiente puerta 8 (auditoría
de par). NO se re-declara MADURO desde esta unidad.**
