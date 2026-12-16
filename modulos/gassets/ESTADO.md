# ESTADO — ProtoLab/gassets (módulo 28)

- v0.1.0 — UNIDAD 1 verde (BRAVO, B14/P-02, jornada 1).
  - Contrato ANTES que código: docs/MOTOR.md (WAD/PK3/GRP por nombre
    ficha X20 × UIDs/manifiestos/hot-reload de Godot-Unity-Unreal ficha
    G2; fusión: ids estables + versiones + dependencias explícitas con
    suciedad transitiva + consumo en orden determinista; descartes:
    I/O, GPK, mtime → v0.2 como HOST de este estado).
  - `src/gassets.h` + `src/gassets_core.c`: ids internados estables,
    versiones por publish, arena de bytes 256 KB, aristas idempotentes
    con anti-ciclo, propagación sucia transitiva, drain en orden de id.
  - Oráculo 42/42 (ASAN+UBSAN limpio), golden byte a byte (captura_v1),
    demo headless 4 fases, coste medido 0.004 ms por ciclo de 1000
    assets en cadena (contrato ≤ 0.05).
  - Bugs cazados por el propio oráculo antes del commit: (1) stats
    .assets nunca se actualizaba en GA_Id (check "stats assets" lo
    exigió); (2) test con literal más corto que el size declarado →
    ASAN global-buffer-overflow REAL cazado en un test de límites (y
    repetido en la demo): regla de la casa — el size que se pasa a
    publish debe medirse, no estimarse; (3) expectativa del callback:
    el dependiente sucio reporta SU versión (0), no la de la causa.
- Pendiente (v0.2): HOST de ficheros (mtime), montaje GPK (gpack 25),
  aviso por gevent, caché de import.
