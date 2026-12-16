# Prototipo FPS — ProtoLab (carril OMEGA)

Demo FPS estilo CS 1.6 (low-poly, mecánicas modernas, SOLO bots) que corre
SOLO sobre la fachada gmotor + módulos. Es el ÁRBITRO del motor: cada hueco
que la demo destapa es una capacidad del Manifiesto de Paridad que se pide a
ALFA/BRAVO (buzón del cuartel) y se pisa con STUB local en `stubs/`.

## Estructura

- `src/fps_core.[ch]` — núcleo determinista (C99 puro, sin raylib, sin
  malloc, sin relojes): mapa de bloques, A* sobre grid (STUB de gnav/F3),
  LOS por DDA (STUB de raycast/F2), percepción (vista+oído), FSM del bot
  (PATRULLA→BUSCAR→COMBATE→REPOS), persecución+strafe, disparo con
  reacción y error humano por dificultad, colisión círculo-grid.
- `demo_headless.c` — demo O-F1 sin ventana: bot persigue y dispara,
  oráculo de determinismo ×2 (hash del estado).
- `tests/test_fps.c` — oráculo por unidad.
- `stubs/` — los STUB documentados de capacidades del motor pendientes.

## Uso

    make test    # oráculo
    make demo    # demo headless O-F1
    make asan    # oráculo bajo ASan/UBSan

Todo con -Wall -Wextra -Werror, 0 warnings.

## Estado

Ver `ESTADO.md`. La capa visual (raylib 3D vía gmotor/representa3d) entra
cuando el sandbox tenga el stack gráfico; el núcleo y el oráculo no la
necesitan.
