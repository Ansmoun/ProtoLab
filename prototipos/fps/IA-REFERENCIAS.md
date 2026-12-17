# IA de shooters — referencias obligatorias antes de escribir código

**Regla del cuartel (orden del admin, ronda 6):** nada se fabrica desde cero.
Toda mejora de IA parte de una referencia real (paper, charla GDC o código
abierto); se porta la TÉCNICA con atribución, no se pega código sin revisar
su licencia.

## Referencias maestras

| Fuente | Qué tomar | Licencia / acceso |
|---|---|---|
| **The Quake III Arena Bot** — J.M.P. van Waveren, tesis TU Delft 2001 (trabajó en id Software) | La biblia de bots FPS: mundo cognitivo, lógica difusa de objetivos, pesos por arma, memoria de enemigos, AAS de navegación | [PDF (TU Delft)](http://www.kbs.twi.tudelft.nl/docs/MSc/2001/Waveren_Jean-Paul_van/thesis.pdf) · [espejo](https://www.cs.rochester.edu/users/faculty/brown/242/docs/QuakeIII.pdf) |
| **ioquake3 / Quake III Arena (código GPL)** | Implementación real de esa tesis: `code/botlib/be_ai_goal.c` (objetos ponderados), `be_ai_move.c` (movimiento/evitación), `code/game/ai_main.c` (cerebro) | [github.com/id-Software/Quake-III-Arena](https://github.com/id-Software/Quake-III-Arena/blob/master/code/game/ai_main.c) · [github.com/ioquake/ioq3](https://github.com/ioquake/ioq3) (GPLv2) |
| **Three States and a Plan: The AI of F.E.A.R.** — Jeff Orkin, GDC 2006 | FSM mínima de 3 estados (Goto / Animate / UseSmartObject) + GOAP: el agente PLANEA acciones en vez de reaccionar | [PDF (gamedevs.org)](https://www.gamedevs.org/uploads/three-states-plan-ai-of-fear.pdf) · [artículo](https://www.gamedeveloper.com/design/building-the-ai-of-f-e-a-r-with-goal-oriented-action-planning) |
| **Half-Life 1 SDK** — Valve | Sistema de CONDICIONES + AGENDAS: `bits_COND_SEE_ENEMY`, `bits_COND_HEAR_SOUND`, schedules = secuencia de tareas. Es exactamente nuestro modelo alerta/last-known, formalizado | [github.com/ValveSoftware/halflife](https://github.com/ValveSoftware/halflife/blob/master/dlls/schedule.h) (licencia SDK propia: SOLO técnica, no copiar código) |
| **The AI Systems of Left 4 Dead** — Mike Booth, Valve 2009 | AI Director: popula enemigos según la "intensidad emocional" del equipo; spawns fuera de vista, pacing dramático | [PDF (Valve)](https://steamcdn-a.akamaihd.net/apps/valve/2009/ai_systems_of_l4d_mike_booth.pdf) |
| **Steering Behaviors For Autonomous Characters** — Craig Reynolds, GDC 1999 | pursuit (apuntar ADELANTE del objetivo), evasion, arrival, obstacle avoidance: base del combate y strafe | [red3d.com/cwr/steer/gdc99](https://www.red3d.com/cwr/steer/gdc99/) |
| **AssaultCube** (bots en C++) | Bots de arena con waypoints, selección de arma por situación y teamwork por mensaje: código pequeño y legible, el más cercano a nuestra escala | [github.com/assaultcube/AC — source/src/bot/bot_ai.cpp](https://github.com/assaultcube/AC/blob/master/source/src/bot/bot_ai.cpp) |
| **DeepWiki ioquake3 — Bot AI System** | Resumen arquitectónico navegable del botlib (objetos, pesos, chat, AAS) | [deepwiki.com/ioquake/ioq3/4.3-bot-ai-system](https://deepwiki.com/ioquake/ioq3/4.3-bot-ai-system) |

## Mapa a nuestro código (`prototipos/fps/src/fps_bots.c`)

Lo que YA hacemos y de dónde venía (a veces sin saberlo):

| Nuestro sistema | Referencia que lo respalda |
|---|---|
| Percepción: LOS + ruido → last-known | Half-Life `COND_SEE_ENEMY`/`COND_HEAR_SOUND`; Q3 "cognitive world model" |
| Reacción humana al primer avistamiento (`reacc_t`) | Q3 bot: nivel de habilidad retrasa reacción/precisión |
| Caza por last-known, caduca al llegar | Q3: enemy memory con timestamp; HL: agenda de búsqueda |
| Ráfagas + cadencia + spread por genoma evolutivo | Q3: pesos difusos por arma; el genoma de `evoluciona_bots` = esos pesos, ajustados por evolución en vez de a mano |
| Strafe en rango ideal | Reynolds: pursuit + strafe orbit |
| Flanqueo por BFS alrededor de muros | Q3 AAS reachabilities (versión pobre); AssaultCube waypoints |
| Spawn lejos del jugador + protección | L4D Director: nunca spawnear a la vista; pacing |
| Dificultad por ronda (`fps_bots_dificultad`) | L4D Director: intensidad modulada, no lineal |

## Cola de mejoras (cada una con su referencia, en orden)

1. **Memoria de enemigo estructurada** (`bot_memory_t`: pos, vel, t_visto,
   nivel de amenaza) — portar el patrón de `bot_state_t` de Q3
   (`code/game/ai_main.c`). Sustituye nuestros floats sueltos
   `last_x/last_z/alerta`.
2. **Condición bits + agenda** — portar el patrón de `schedule.h` de
   Half-Life: un byte de condiciones (VE_ENEMY, OYE_RUIDO, SIN_MUNICION,
   BAJO_ATAKE) y agendas pequeñas en vez de la cadena if/else actual.
3. **Predicción de disparo (pursuit)** — Reynolds pursuit: apuntar a
   `pos + vel * t_estimado` con error por habilidad (ya hay genoma para
   el error). Q3 lo hace en `be_ai_move.c::BotPredictVisiblePosition`.
4. **A* con costes sobre la rejilla** — BFS actual → A* (distancia +
   penalización por celdas expuestas al jugador: "cover-aware pathfinding",
   patrón usado en Q3 AAS y AssaultCube).
5. **Director de rondas (L4D)** — módulo pequeño que decide CUÁNTOS bots y
   dónde según presión del jugador (vida, kills/seg, tiempo sin combate),
   sustituyendo la curva fija `0.85 + 0.08*(n-1)`.
6. **Trabajo en equipo entre bots** — patrón AssaultCube: el bot que ve al
   jugador lo reporta a los demás (broadcast de last-known a la banda),
   flanqueo coordinado (uno presiona, dos rodean).

## Regla de ejecución

Antes de tocar `fps_bots.c`/`fps_core.c` por una mejora de IA:
1. Nombrar la referencia de este documento que la respalda.
2. Leer el archivo/capítulo citado.
3. Portar la técnica con atribución (comentario: `/* ref: Q3 bot, be_ai_move.c */`).
4. Si la referencia es código GPL (ioq3), portar solo la técnica/documento,
   no texto literal, y anotarlo en CREDITS.md.

## Análisis profundo (leído del código real)

El HOW de estos bots —algoritmos y números exactos extraídos leyendo
ioq3 y hlsdk-portable— está en **[modulos/ia/docs/ANALISIS-BOTS-Q3-HL.md](../../modulos/ia/docs/ANALISIS-BOTS-Q3-HL.md)**:
visibilidad 3-puntos, memoria de enemigo congelada a 0.5 s, reactiontime
y firethrottle, strafe por attack_skill, AAS con cachés Dijkstra
inversas, pesos difusos normalizados por traveltime, condiciones-bitmask
de HL, oído contextual y escuadrón con líder.
