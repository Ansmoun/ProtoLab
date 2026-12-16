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
- Pendiente (v0.2): serialización de escena (salvar/cargar estado de
  mundo), query por múltiple tipos (intersección), puente con gevent.
