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
