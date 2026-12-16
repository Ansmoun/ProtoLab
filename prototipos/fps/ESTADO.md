# ESTADO — prototipos/fps (carril OMEGA)

## O-F1 — IA base de bot (HECHA, oráculo verde)

- `src/fps_core.[ch]`: núcleo determinista (C99 puro, sin raylib, sin
  malloc, sin relojes): mapa de bloques, A* sobre grid (STUB de gnav/F3),
  LOS por DDA (STUB de raycast/F2), percepción vista+oído (el oído de
  disparos gira la mirada), FSM PATRULLA→BUSCAR→COMBATE→REPOS,
  persecución, strafe con anti-atasco (replan A*), disparo con tiempo de
  reacción, error humano de apuntado y falloff por distancia,
  dificultades EASY/NORMAL/HARD, colisión círculo-grid.
- Oráculo: `make test` → 1166 pass, 0 fail (0 warnings, -Werror).
- Demo: `make demo` → PATRULLA → oye disparos → COMBATE: persigue hasta
  ~9 u (rango ideal), strafe, 71 disparos, hp del jugador 100→0;
  determinismo ×2 (hash 9b9a008e en ambas corridas).
- ASan+UBSan: limpio (`make asan`).
- Rama: `vibe/omega-fps-o-f1-132e9f`.

## STUBS activos (pedidos a ALFA/BRAVO)

- gnav (F3, A* sobre grid) y raycast masivo (F2): ver `stubs/README.md`
  con contrato propuesto. Pedido enviado por el buzón broadcast.

## Próximo (cola OMEGA)

- O-F2 fino: memoria robusta + reposición/cover ya esbozado (REPOS).
- O-F3: modos Deathmatch / Team Deathmatch sobre este núcleo.
- Capa visual 3D sobre gmotor/representa3d cuando haya stack gráfico.
