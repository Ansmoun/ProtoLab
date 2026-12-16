# ESTADO — prototipos/fps (carril OMEGA)

Oráculo actual (`make oracle` = test + demo + asan): verde, ~19.000
checks (los números por etapa de abajo son instantáneas históricas).

## O-F1 — IA base de bot (HECHA, oráculo verde)

- `src/fps_core.[ch]`: núcleo determinista (C99 puro, sin raylib, sin
  malloc, sin relojes): mapa de bloques, A* sobre grid (STUB de gnav/F3),
  LOS por DDA (STUB de raycast/F2), percepción vista+oído (el oído de
  disparos gira la mirada), FSM PATRULLA→BUSCAR→COMBATE→REPOS,
  persecución, strafe con anti-atasco (replan A*), disparo con tiempo de
  reacción, error humano de apuntado y falloff por distancia,
  dificultades EASY/NORMAL/HARD, colisión círculo-grid, y sigilo: el
  oído también capta los pasos de quien corre (jugador o bot, a la
  mitad del radio de oído; ver test_pasos).
- Oráculo: `make test` → 1166 pass, 0 fail (0 warnings, -Werror).
- Demo: `make demo` → PATRULLA → oye disparos → COMBATE: persigue hasta
  ~9 u (rango ideal), strafe, 71 disparos, hp del jugador 100→0;
  determinismo ×2 (hash 9b9a008e en ambas corridas).
- ASan+UBSan: limpio (`make asan`).
- Rama: `vibe/omega-fps-o-f1-132e9f`.

## O-F3 — Modos 1: Deathmatch y Team Deathmatch (HECHA, oráculo verde)

- Objetivos múltiples (bot vs bot), equipos (TDM: 0=jugador/1=rival;
  DM: todos contra todos), arma del jugador hitscan con cono,
  muerte/respawn (jugador y bots) con spawn lejano a enemigos
  (determinista), marcador individual y por equipo, límite de puntos y
  fin de partida (matchDone/winner).
- Oráculo: 1179 pass, 0 fail (tests DM: termina a 3 bajas con créditos
  coherentes; TDM: marcador = suma de bajas del equipo; respawn; y todo
  lo de O-F1). 0 warnings, ASan/UBSan limpio.
- Demo: `make demo` → DM a 10 termina en 119.5 s (winner bot 2, 10
  bajas), TDM a 10 termina en 116.6 s (equipo rival 10-7); ambas
  deterministas ×2 (hash final idéntico).

## STUBS activos (pedidos a ALFA/BRAVO)

- gnav (F3, A* sobre grid) y raycast masivo (F2): ver `stubs/README.md`
  con contrato propuesto. Pedido enviado por el buzón broadcast.

## O-F4 — Modos 2: Arms Race y Demolición (HECHA, oráculo verde)

- Arms Race/Gun Game: escalera de 5 armas (rifle→smg→escopeta→ligera→
  cañón), arma nueva por baja (jugador y bots, tier conservado al
  reaparecer), victoria con baja del último escalón.
- Demolición: bomba con plantar (3 s) / desactivar (5 s) por presencia
  en el sitio, explota a 20 s, rondas con wipe y reset, victoria a N
  rondas; bots de ambos equipos gravitan al sitio.
- Oráculo: 1190 pass, 0 fail; 0 warnings; ASan/UBSan limpio.
- Demo: `make demo` → DM 119.5 s, ARMS 47.8 s (winner bot 1), DEMO 85.4 s
  (rondas 2-0), TDM 116.6 s — las 4 partidas terminan y son
  deterministas ×2 (hash final idéntico por modo).

## O-F5 — Assets Sketchfab (PARCIAL: descargados + CREDITS; integración visual pendiente)

- Bajados a `assets/` (GLB, low-poly/PSX acorde a CS 1.6):
  `arma_ak47.glb` (viewmodel, 353 caras), `bot_soldado.glb` (3098 caras),
  `props_barriles_cajas.glb` (388 caras), `armas_r2detta.glb` (pack de 26
  armas, CC-BY, del catálogo del COORD), `soldado_tactico.glb` (CC-BY,
  10 animaciones de combate), `brazos_psx.glb` (CC0, viewmodel de
  brazos PSX). Geometría del mapa: por código.
- Registrados en `CREDITS.md` (uid, autor, URL, licencia, fecha).
- Pendiente: integración en el render 3D (requiere stack gráfico/raylib
  que este sandbox no tiene; se cede a BETA con los GLB listos).

## O-F2 — IA competente (HECHA, oráculo verde)

- Percepción vista (LOS+FOV)+oído de disparos, memoria de última
  posición, estados PATRULLA→BUSCAR→COMBATE→REPOS, apuntado con error
  humano y tiempo de reacción por dificultad.
- O-F2 fino: cover al recibir daño (hp<60 → busca celda sin LOS una vez
  por episodio), flanqueo al perder vista (punto lateral al último
  avistamiento), registro de zona en BUSCAR (2 puntos cercanos) y
  personalidad por bot (agresivo/cauteloso/explorador/tirador,
  determinista por variante; el cauteloso es sigiloso: no emite pasos).
- Oráculo: cover, flanqueo y personalidad con tests propios.

## Respaldo — mapas por código y marcador final (HECHAS)

- `FP_SimMap(s, 0|1|2|3|4)`: plaza (default), "dust" (mid + cajas),
  "oficina" (dos salas + pasillo), "cruce" (plaza central en cruz con
  4 corredores y coberturas junto a la plaza) y "tuneles" (3 carriles
  horizontales + 2 conectores verticales). Oráculo: LOS/rutas por cada
  mapa, matriz 4 modos × 5 mapas y DM completa sobre dust, oficina,
  cruce y tuneles.
- Marcador final: `FP_SimSummaryGet` (modo, winner, scores, muertes,
  vivos, tEnd) — impreso al final de cada demo-partida.
- Protección de spawn: 1 s tras (re)aparecer sin recibir daño; se
  cancela en cuanto la entidad dispara (`FP_SPAWN_PROT`, `protLeft`/
  `playerProt`).
- Registro de eventos (`FP_SimEvents`): KILL (actor/víctima), PLANT,
  DEFUSE, ROUND_END y MATCH_END, buffer circular de 32; la capa visual
  puede pintar kill feed y feed de bomba sin tocar el núcleo.
- Sonidos: 9 WAV deterministas generados por código (`make sonidos`,
  `assets/gen_wav_fps.c`; los .wav no se versionan, regla *.wav del
  repo). Mapeo evento→sonido para el carril de audio:
  disparo→disparo_rifle/escopeta, impacto→impacto, baja→muerte,
  plantada→plantar, tick→bomba_tick (1 Hz), explosión→explosion,
  reaparición→respawn.

## Respaldo 2 — spawn con LOS y espectador de muerte (HECHAS)

- Selección de spawn: máximo de distancia mínima a enemigos vivos con
  bonus fijo si no hay línea de visión enemiga (aparecer a la vista
  empata peor).
- Espectador de muerte (headless): `FP_SimDeathCam` registra posición,
  yaw y asesino de la última muerte del jugador (la capa visual lo
  consume al reconectar).

- O-F4: Arms Race / Gun Game y Demolición (bomba plantar/desactivar).
- O-F6: tabla de balance TTK por arma y calibración de dificultades.
- Capa visual 3D sobre gmotor/representa3d cuando haya stack gráfico.

## Respaldo 3 — robustez y verificación cruzada (HECHAS)

- Invariantes por tick en una partida completa: nadie dentro de muros
  (jugador ni bots), hp en rango [0,100], posiciones finitas (no NaN)
  (test_invariantes).
- Determinismo ×2 sobre lote: 3 semillas × 3 modos (test_determinismo_lote)
  y capacidad máxima: 8 bots (FP_BOTS_MAX), partida a 12 termina,
  determinista, el 9.º bot se rechaza (test_capacidad).
- Conectividad de los 4 mapas: BFS 4-dir desde una celda libre; toda
  celda libre alcanzable (test_conectividad) — ningún spawn/bolsa muerta.
- IA vs IA: 2 bots solos resuelven la partida sin jugador activo
  (test_bots_solo); las personalidades producen trayectorias distintas
  con el mismo seed (test_personalidades_divergen).
- Reacción al daño: el bot herido por detrás registra la posición del
  tirador (traza del impacto) y va a investigar (test_reaccion_dano).
- Duelo de calibración en `demo_balance`: HARD vs EASY con mira mutua —
  HARD domina (20-1 en 21 semillas; EASY vs EASY ≈ moneda justa 10-11),
  el orden de dificultad es real.
- Intercambio simultáneo: los disparos de los bots del tick se aplican
  al final del loop (sin ventaja de orden en los intercambios letales).
- Nota de metodología: la "ventaja del primer puesto" medida antes era
  un artefacto del harness (posiciones no espejadas); con posiciones
  simétricas el duelo espejo es justo (~50/50).
- Total del oráculo: `make oracle` (test + demo + asan) verde.
- Verificación cruzada de compilación: salida byte a byte idéntica y
  18997/0 con -O0 y con -O2 (sin UB sensible a optimización; solo cambia
  la línea de coste del reloj real).
- Soak ASan+UBSan: DM a 40 bajas con 8 bots HARD, 900 s simulados
  (241.7 s reales de partida, termina) — sin leaks ni errores.
- Tests de propiedad: simetría de LOS (200 pares × 4 mapas — halló y
  corrigió un bug del DDA) y rutas A* con longitud >= Manhattan.
