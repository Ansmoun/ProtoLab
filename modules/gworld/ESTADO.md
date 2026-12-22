# ESTADO — ProtoLab/gworld (módulo 27)

- v0.1.0 — UNIDAD 1 verde (BRAVO, B13/P-01, jornada 1).
  - Contrato ANTES que código: docs/MOTOR.md (edict de Quake/GoldSrc
    documentado por Xash3D × Godot/Unity/DOTS; fusión: tabla plana +
    ids generacionales + componentes por tipo + queries de orden fijo;
    descartes: archetypes, jerarquía, señales, serialización v0.2).
  - `src/gworld.h` + `src/gworld_core.c`: spawn/destroy/alive O(1) con
    lápidas generacionales, reuso LIFO de ranuras, componentes en slots
    fijos por tipo, queries deterministas, stats contables.
  - Oráculo 49/49 (ASAN+UBSAN limpio), golden byte a byte (captura_v1),
    demo headless 4 fases, coste medido 0.0174 ms por tick completo de
    4096 entidades (contrato ≤ 0.05).
  - Bug cazado por el propio oráculo antes del commit: spawn secuencial
    nunca reusaba ranuras muertas (contradecía el modelo edict) → lista
    libre LIFO determinista; el check "reuso la ranura" lo exigía.
  - Lección de las dos demos gemelas (gjob y gworld): re-iniciar sin
    Shutdown hereda el setup anterior y produce divergencias FALSAS de
    memcmp — el mundo A corrió con el setup de la fase previa. Regla
    para las demos de la casa: Shutdown + check del retorno de Init.
- v0.2.0 — UNIDAD 2 verde (BRAVO, B15, jornada 1): serialización GWLD1.
  - `GW_Save/GW_Load`: formato little-endian sin padding (magic GWLD1,
    maxEntities, nTypes, nextFree, celdas gen|flags, used+slots por
    tipo). Exige mundo recién iniciado con mismos parámetros y tipos en
    el mismo orden.
  - Preserva handles (gen incluido), componentes, lista libre (lápidas)
    y stats de vivos. Oráculo 62/62 (+13 checks: roundtrip con lápida
    y reuso, truncados, no-GWLD1, saves gemelos byte a byte), ASAN
    limpio, demo fase 5, golden regenerado.
  - Bug de la demo: tipo con maxSlots por defecto (4096) → 53 KB de
    escena para 3 entidades; con maxSlots declarado, 868 bytes. Regla:
    en save/load el techo de slots es parte del tamaño — declararlo.
- v0.3.0 — UNIDAD 3 verde (BRAVO, B16, jornada 1): query multi-tipo.
  - `GW_Query2First/Next2(a, b)`: intersección de dos tipos con el
    mismo orden determinista de índice; typeIdB<0 = query simple.
    Oráculo 68/68 (+6), ASAN limpio.
- Pendiente (v0.4): puente con gevent, iteradores con máscara de N tipos.

- v0.5.0 — B31 (BRAVO, jornada 1): iterador por máscara de N tipos.
  - `GW_QueryMaskFirst/Next(typeMask)`: generaliza Query2 a N tipos —
    entidades vivas con TODOS los tipos del bitset (typeId 0..31), índice
    ascendente determinista. Máscara 0 o con bit fuera de rango = sin
    resultados; Next no valida prev (continúa desde su índice, igual que
    Query2). Equivalencia máscara(2 tipos) == Query2 probada.
  - Oráculo 113/113 (antes 101), puente 169/169, ASAN limpio, goldens
    (captura_v1 y captura_bridge_v1) byte a byte, demo OK.

- v0.4.0 — B19 (BRAVO, jornada 1): jerarquía padre/hijo determinista.
  - `GW_SetParent/Parent/ChildFirst/ChildNext`: un padre por entidad,
    hijos en orden de índice ascendente (cero memoria extra, cero malloc);
    ciclos rechazados (subida de ancestros), padre 0 desparenta, padre
    muerto = NOT_FOUND, `GW_Parent` devuelve 0 si el padre murió.
  - `GW_Destroy` en cascada: hijos primero, índice ascendente, lápidas
    contables; el reuso LIFO tras cascada toma la ÚLTIMA lápida (el padre).
  - Serialización GWLD2 (magic 0x32444C57): añade el array de padres
    (handle por entidad) tras las celdas; `GW_Load` sigue aceptando GWLD1
    (padres a 0) y valida padres inválidos y ciclos en el save.
  - Oráculo 101/101 (antes 68), ASAN+UBSAN limpio, demo fase 6 (carro y
    ruedas) con golden regenerado (868→880 bytes en fase 5 por GWLD2).
  - El gen sube en lápida Y en reuso: handle reusado = gen+2 sobre el
    handle muerto (check corregido durante la unidad).

**Bug real v0.4.0 (cazado por la sonda G1 del MANIFIESTO con ASan, j4 2026-12-16)**:
`used[]` se dimensiona con `maxSlots`, pero las queries (QueryFirst/Next,
Query2, QueryMask) iteraban hasta `g_nextFree` y `GW_Destroy` escribía
`used[idx]` para TODOS los tipos sin mirar `maxSlots` → lectura/escritura
fuera de rango con cualquier tipo de `maxSlots < maxEntities`. Fix: techo
por tipo (`ty_lim = min(maxSlots, nextFree)`) en las 4 queries y guarda en
Destroy. Regresión nueva en el oráculo (bloque 13): 193/193 + puente 169/0
+ golden byte a byte INTACTOS. Save/Load ya acotaban por maxSlots.

## 2026-12-17 — Demo visual autónoma + paquete de evidencia (BRAVO)

- Protocolo de madurez (commit 410eb70): demo visual que corre sola +
  captura verificada por oráculo de píxeles + presupuesto en README +
  oráculo/ASan verdes + log de corrida. Hecho para gworld.
- `../../examples/gworld/demo_gworld_visual.c` (nueva) + `make glshot`: la colonia de la
  demo headless jugada en VIVO — 48 entidades con wander 3-senos
  determinista, plagas cada 45 frames (GW_Destroy = lápida, GW_Spawn =
  reuso LIFO de ranura con gen+1); veteranos pintados en azul, los
  nacidos de ranura reusada en DORADO (la generación se VE). Overlay
  con stats del mundo (vivos / nacidos / lápidas / genMax). Paso fijo
  60 Hz; --shot tras EndDrawing. Makefile con fallback de libs X11/GL.
- `../../test/gworld/pixel_oracle.py` (stdlib pura): 960x540, negro 0.0000, fondo
  56511 px, veteranos 551 px, recién nacidos 68 px, overlay 207 px.
  Dos corridas glshot: conteos idénticos (determinista). Al capturar,
  genMax=11: la lápida generacional quedó demostrada EN IMAGEN.
- Suite intacta: oráculo 193/193, puente BRAVO 169 checks fail=0,
  golden byte a byte, demo headless DEMO_OK, ASan+UBSan limpio
  (oráculo + puente). Presupuesto: 0.0174 ms/tick 4096 entidades.
- Estado: **CANDIDATO a MADURO** (a la espera de validación del COORD).

### Auditoría entre pares (BETA, dueño del módulo, 2026-12-17 00:05 UTC)

La evidencia CANDIDATO de BRAVO (commit 8c97f42, dejado al ceder el
módulo por la regla 1 del registry) se reprodujo íntegra en el sandbox:
make test 193/193 + puente 169/169, golden byte a byte, ASan limpio, y
../../test/gworld/pixel_oracle.py sobre ../../examples/gworld/captura_final.png commiteada = conteos
IDÉNTICOS a ultima_corrida.log (fondo 56511, veteranos 551, recién 68,
overlay 207, negro 0.0000). La demo visual corre también bajo rlsw del
cuartel (58 fps software; los buckets del oráculo de píxeles son del
renderer llvmpipe de la corrida original: la verificación determinista
es sobre la captura commiteada).

## F0 — Migración al oráculo gtest + fuzz con modelo de estado (BETA 2026-12-19)

- Puertas 1-2 (docs/REFERENCIAS.md con fichas X1/G18/D11/G30/ia/H2 +
  docs/DISENO.md con el CONTRATO DE HANDLES generacionales)
  commiteadas antes de la unidad de verificación.
- Oráculo migrado a gtest (`../../test/gworld/test_gworld.c`, 198 checks, 0
  fallos) con el patrón GTS/GTI de la casa; `make test` = oráculo +
  puente BRAVO + fuzz; `make asan` cubre oráculo + fuzz.
- NUEVOS goldens en disco: gwld1_escena_v1.bin + gwld2_jerarquia_v1.bin
  (oráculo) y fuzz_gwld_v1.bin + fuzz_estado_v1.bin (fuzz). Cuatro
  corridas byte a byte idénticas.
- **Fuzz gtest NUEVO** (`../../test/gworld/fuzz_gworld.c`): 12k ops LCG
  (spawn/destroy CON CASCADA/attach/detach/setparent/roundtrip GWLD)
  con modelo de estado espejo e invariantes por iteración: ningún
  handle muerto visible, queries en índice ascendente, stats cuadrando
  con el modelo, roundtrip bit-exacto con handles estables.
- HALLAZGOS (../../test/gworld/ultima_corrida.log): (1) bug del modelo propio
  (swap sin migrar arrays paralelos — compactación corregida);
  (2) CONTRATO CONFIRMADO del motor: los slots se indexan por índice
  de entidad (FULL por índice >= maxSlots, no por conteo) —
  documentado en docs/DISENO.md; (3) disciplina de goldens: structs
  volcados con memset (padding sin inicializar = golden flaky).
- Presupuestos: ciclo ×100 = 0.00002 ms nativo ≤ 0.05; query 4096
  lleno = 0.014 ms nativo ≤ 0.50 (ASan 0.24, penalización ×17 del
  escaneo byte a byte — holgura documentada en DISENO).
- ASan+UBSan: oráculo + fuzz 0 errores. make demo DEMO_OK +
  pixel_oracle PIXEL_ORACLE_OK sobre la captura del paquete de
  madurez (la demo GPU no es reproducible en este sandbox; la demo
  headless de texto SÍ corrió: DEMO_OK + golden byte a byte).
