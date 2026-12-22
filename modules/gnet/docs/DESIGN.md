# gnet — DESIGN.md (puerta 2: diseño verificado antes del código F0)

Unidad F0 (cola roadmap §3.1) sobre el módulo 15, MADURO (commit
0e98e42): añadir la unidad de verificación de la casa SIN tocar
`src/` (cero cambios salvo bug con regresión documentada).

## Alcance de la migración

Tres oráculos clásicos migran 1:1 a gtest (cada check contabilizado,
jamás exit()):

1. `../../../test/gnet/test_gnet.c` — ciclo de vida, presupuesto de pendientes,
   fiable con ACK/retransmisión, rápido último-gana, integridad CRC,
   corte/reconexión, eventos, lockstep determinista, transporte
   custom, coste. 219 checks actuales.
2. `../../../test/gnet/test_gnet_snap.c` — snapshot A4: convergencia
   cliente==host, cadencia FULL/DELTA con bytes, hueco→resync→
   recuperación con estado viejo intacto, gemelos byte a byte.
   245 checks actuales.
3. `../../../test/gnet/test_fragmentation.c` — fragmentación como receta de capa de
   proyecto. 37 checks.

## Fuzz con modelo (../../../test/gnet/fuzz_gnet.c, NUEVO)

gnet es módulo CRÍTICO (gsave/gscript/gnet): fuzz al techo **100000
iteraciones**, semilla fija, LCG de gtest. Cada iteración elige modo
con `caso % 3` y monta un mundo fresco de 2 peers:

- **Modo 0 — fiable bajo cable defectuoso (modelo EXACTO de
  contenido y orden, eventual en tiempo):** wire con `latencyTicks`
  (0-3), `loseEvery` (0-5), `corruptEvery` (0-7) del LCG; se envían
  K mensajes (1-16) con payloads generados; se avanza T ticks
  (T = latency + pendientes * ackTimeout * holgura, acotado). El
  modelo exige: los mensajes recibidos son un PREFIJO EN ORDEN de
  los enviados (fiable-ordenado), byte a byte idénticos (CRC
  descarta la corrupción: jamás sale basura), y al agotar los ticks
  de holgura TODO mensaje llegó exactamente una vez (retransmisión
  lo salva de pérdida y corrupción). Duplicados = fallo (modelo
  cuenta entregas).
- **Modo 1 — rápido último-gana (modelo EXACTO):** se envían una
  ráfaga de datagramas fast con valores crecientes; tras los ticks
  de latencia, lo recibido es O el último valor enviado O nada
  (pendiente de llegar), NUNCA un valor viejo. Corrupción → cae por
  CRC (sigue siendo "nada o el último").
- **Modo 2 — lockstep determinista (modelo EXACTO):** dos peers
  arrancan sesión (semilla del LCG, players 2, delay 0-2), envían
  comandos aleatorios por jugador y avanzan juntos. El modelo exige:
  CanAdvance/Advance sincronizados (mismo tick ejecutado), el comando
  del tick igual en ambos peers byte a byte, la secuencia `GNET_Rand`
  IDÉNTICA en ambos, y la sesión grabada (`LockstepCmdAt`) reproduce
  los comandos EXACTOS en orden (replay bit-exacto, ficha H2).

Digest FNV-1a 64 acumulado por iteración (modo, resultado, entregas,
último recibido, seq lockstep) → golden
`../../../test/gnet/golden/fuzz_sesion_v1.bin`, regen ×2 con sha256 idéntico.

## Presupuesto (GT_Budget)

- `GNET_PeerTick` de 2 peers con 64 fiables en vuelo: contrato
  <= 0.05 ms (ya medido 0.0002 en la madurez). Se mide a -O2 en el
  oráculo con `GT_Budget`; bajo ASan SOLO reporte con `GT_ASAN=1`
  exportado por el target asan (método casa, cf. gsprite/telemetry).

## Invariantes que ya eran checks y siguen siéndolo

Errores ARG/FULL/LINK honestos; ACK por ticks con retransmisión;
último-gana en fast; CRC descarta corrupción; corte/reconexión
retransmite pendientes solos; eventos fiables con id; snapshot A4
converge y corrige por resync; gemelos byte a byte; coste acotado.

## Límites y no-objetivos

- No se cambia la API ni el protocolo: la F0 verifica, no rediseña.
- El fuzz modela el transporte loopback inyectado; un socket real es
  capa de proyecto y queda fuera.
- No se añade rollback ni cifrado (descartes documentados en
  REFERENCIAS).

## Verificación de la unidad

- `make test` — oráculo gtest + snap gtest + fuzz 100k.
- `make fragmentation` — receta migrada a gtest (37 checks).
- `make demo` / `make demo-snap` — intactos.
- `make asan` — oráculo + snap + fuzz + demo bajo ASan/UBSan.
- `../../../test/gnet/last_run.log` con fecha UTC y números reales.

Estado en REGISTRO: `F0 EN CURSO 7/8` (pendiente puerta 8 = auditoría
de par). NUNCA se declara MADURO desde esta unidad.
