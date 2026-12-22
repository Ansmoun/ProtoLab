# ESTADO — ProtoLab/gconsole (catálogo §6.10 F0 #9)

- v0.1.0 (OMEGA, 2026-12-18, unidad U-6): F0 completo — cvars + comandos
  + despachador único + log ring (puertas 1-7; puerta 8 = auditoría de
  par PENDIENTE).
  - Puertas 1-2 (commit 1f1e9c2, ANTES de código): docs/REFERENCIAS.md
    (ficha T1 cvar-consola de id Tech 3: despachador único, buffer
    estático, flags de semántica; descarta userinfo/latch/
    autocompletado/historial/exec de .cfg) y docs/DISENO.md (API
    completa, tokenizador sin locale, presupuesto).
  - `src/gconsole.h` + `src/gconsole_core.c`: GCN_Init, registro de
    cvars (flags GCN_F_READONLY/GCN_F_CHEAT) y comandos (con rechazo de
    colisión cvar/comando), GCN_Set/Get + parseo propio int/float/bool
    SIN locale, callbacks OnChange por cvar, modified contable,
    GCN_Execute (despachador único cvar→comando→err con log SIEMPRE),
    log ring FIFO de 128×96 con descarte contable de la más vieja,
    stats contables.
  - Oráculo F0 (gtest) 73 checks, 0 fallos + golden gcn_digest_v1.txt +
    fuzz 20k con modelo espejo de techos + gemelos memcmp del ring
    completo. Ghost test -DGCN_DISABLED: 8 checks. Demo f0demo 6/6
    DEMO_OK. ASan+UBSan limpio en 3 binarios.
  - Presupuesto 2026-12-18 (GT_Budget, gcc -O2, 2000 muestras): 9
    Execute + 1 Log por frame = 0.0014 ms ≤ 0.10 (límite ×4 bajo
    sanitizers).
  - BUGS cazados por el propio oráculo antes del commit: (1) el flag
    `cheats` solo se actualizaba en el camino de Execute y NO en
    GCN_Set por API (un cheat quedaba bloqueado tras "cheats 1" por
    API) — fix: GCN_Set es el ÚNICO punto que actualiza c->cheats;
    (2) el check del token del comando dentro del callback daba por
    sentado args "orco" y mordía a otras llamadas — fix: el callback
    marca y el oráculo verifica en su sitio.
- Pendiente (F1): capa raylib (`~`, render del ring, autocompletado),
  puente a gconf SOLO por API pública (GC_Id/GC_OnChange), latch con
  aplicación diferida (T1), exec de .cfg vía gsave/gassets; puerta 8
  auditoría de par.
