# ROADMAP — IA (11)

## Cerrado

- [x] Núcleo agente-como-dato: instintos HUIR > PERSEGUIR > ERRAR > idle,
      decisión por prioridades, steering con giro limitado + arrive.
- [x] Percepción pura `RL_AI_CanSee` (rango + cono FOV).
- [x] Errar con ruido determinista de 3 senos (amplitud/frecuencia).
- [x] Calidad 0-3 (decidir cada 1/2/4/8 Ticks; steering siempre).
- [x] 2D y 3D con el mismo núcleo (`RL_AI_PLANE_2D/3D`).
- [x] Oráculo 24/24 con números; ghost compile-out; presupuesto verificado.
- [x] Demo "la cacería" (presas + cazador, WASD, F2-F4) verificada por
      píxeles bajo RLSW/Xvfb (presas errando, huyendo, cazador persiguiendo).

## Pendiente (siguientes unidades, en orden)

1. ~~**Percepción de múltiples objetivos**~~ — **HECHO (2026-12-15)**:
   `RL_AI_NearestVisible(id, posiciones, n)` — el índice de la candidata
   MÁS CERCANA que el agente ve (su rango y su FOV); -1 si ninguna.
   O(n) lineal honesto, sin malloc; 32 candidatas = 0.001 ms.
2. ~~**Separación local**~~ — **HECHO (2026-12-15)**:
   `RL_AI_Separate(id, otherIds, n, radius, strength)` — empuje de
   repulsión (kernel 1-d/radius, solapamiento exacto resuelto con
   dirección determinista) aplicado en el Tick como velocidad extra
   acotada a strength·maxSpeed. O(n) por agente, sin malloc; 31
   vecinos = 0.006 ms.
3. ~~**Alarma propagada**~~ — **HECHO (2026-12-15)**:
   `RL_AI_SetAlarm(originId, hearerIds, n, radius, seconds)` — el origin
   (en pánico REAL) grita; los hearers dentro de radius que lo ven
   (CanSee propio) huyen de SU amenaza durante seconds, bypassando su
   panicRange. O(n), sin malloc; origin+31 hearers = 0.00016 ms.
4. **Hook de pathfinding** — CUBIERTO POR EL PUENTE (2026-12-15): el
   oráculo-puente `../../../test/ai/test_bridge_route.c` ya demuestra el patrón:
   la ruta la genera Procedural (rejilla → RLR3, API pública) y IA la
   consume como waypoints (steering local intacto). A* no se reimplementa
   aquí; cuando exista un módulo de mundo/rejilla dedicado, la consulta
   de camino entra por su API y el consumo IA no cambia.
5. ~~**Roles de manada**~~ — **HECHO (2026-12-15)**: demo v0.4.0 (tecla G
   / `--pack`): líder persigue un punto itinerante, seguidores persiguen
   al líder; roles = composición de instintos sobre el MISMO núcleo
   (`RL_AI_SetParams` + `RL_AI_SetTarget`), cero código nuevo en el core.

## Fuera de alcance deliberado (ver ENGINE.md §4)

- Árboles de conducta con nodos dinámicos, decoradores, memoria.
- Sumas ponderadas de fuerzas (steering combinado).
- Aprendizaje, redes, cualquier forma de entrenamiento.
