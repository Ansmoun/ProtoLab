# Prototipo FPS — ProtoLab (carril OMEGA)

Demo FPS estilo CS 1.6 (low-poly, mecánicas modernas, SOLO bots) que corre
SOLO sobre la fachada gmotor + módulos. Es el ÁRBITRO del motor: cada hueco
que la demo destapa es una capacidad del Manifiesto de Paridad que se pide a
ALFA/BRAVO (buzón del cuartel) y se pisa con STUB local en `stubs/`.

## Estructura

- `src/fps_core.[ch]` — núcleo determinista (C99 puro, sin raylib, sin
  malloc, sin relojes): mapas por código (plaza/dust/oficina/cruce/tuneles), A* sobre
  grid (STUB de gnav/F3), LOS por DDA (STUB de raycast/F2), percepción
  (vista+oído: disparos y pasos de quien corre), FSM del bot (PATRULLA→BUSCAR→COMBATE→REPOS) con cover
  al ser herido, flanqueo y personalidad por bot, persecución+strafe,
  disparo con reacción y error humano por dificultad, colisión
  círculo-grid. 4 modos: DM, TDM, Arms Race (escalera de 5 armas) y
  Demolición (rondas con bomba). Protección de spawn (1 s, se cancela
  al disparar). Marcador final (`FP_SimSummaryGet`) y
  registro de eventos para la capa visual (kill feed: `FP_SimEvents`).
- `demo_headless.c` — demo O-F1 sin ventana: bot persigue y dispara,
  oráculo de determinismo ×2, A/B de percepción (ON: mata; OFF: 0
  disparos) y A/B de sigilo (correr alerta al bot ciego; caminar, no).
- `demo_match.c` — las 6 partidas (DM, ARMS, DEMO, TDM, DM-cruce, TDM-cruce) de inicio a fin con marcador final,
  deterministas ×2.
- `demo_balance.c` — TTK por arma y por dificultad (`BALANCE.md`).
- `tests/test_fps.c` — oráculo por unidad.
- `stubs/` — los STUB documentados de capacidades del motor pendientes.

## Uso

    make test     # oráculo (1243 checks)
    make demo     # demo O-F1 + 6 partidas + balance
    make sonidos  # regenera los 9 WAV (no versionados: regla *.wav)
    make asan     # oráculo bajo ASan/UBSan

Todo con -Wall -Wextra -Werror, 0 warnings.

## Estado

Ver `ESTADO.md`. La capa visual (raylib 3D vía gmotor/representa3d) entra
cuando el sandbox tenga el stack gráfico; el núcleo y el oráculo no la
necesitan.
