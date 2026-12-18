# REFERENCIAS — ia (pase F0, 2026-12-18, BRAVO)

Puerta 1 del testamento. Fichas del cuartel leídas con citas verificadas.

## Fichas leídas

| Ficha | Sistema | Veredicto |
|---|---|---|
| `ia/alfa-AB-ia.md` | A/B contra Godot/bgfx/Irrlicht/Filament/id Tech/DOOM-3 (lectura-concepto) | **BASE**: "en NINGUNA de las referencias leídas existe IA como pieza aislada — vive como game code (DOOM-3 game/, Q3 game/ai.*)". CONSERVAR: prioridades + determinismo/semilla + núcleo sin malloc son nuestros; los bots de Q3 (`code/game/ai_*.c`) son el concepto de época pero del juego, no del motor |
| `defold/bravo-D11-factory-spawn.md` | Factory: spawn desde prototipo | **ADOPTAR**: pool de índices con tope (`comp_factory.cpp:173-192`, `max_component_count` fijo, sin índice → error tipado `CREATE_RESULT_TOO_MANY_COMPONENTS`); destroy devuelve el índice al pool (:212-219) — reciclaje sin realloc; spawn por mensaje DEFERIDO al update; rollback explícito en cada punto de fallo (:98-135) |
| `defold/bravo-D13-message-sockets.md` | dmMessage: bus de sockets | **ADOPTAR CONCEPTO, DESCARTAR MECÁNICA**: el oído es un MENSAJE que se percibe (payload copiado, receptor decide), pero no un bus con mutex/páginas: nuestro núcleo es single-thread determinista; la alarma v0.4 (`RLIA_SetAlarm`) ya es ese mensaje |
| `gnav/src/gnav.h` (módulo propio, F0 en curso por CHARLIE) | A* octil con presupuesto | **ADOPTAR CONTRATO**: `GNAV_Path` escribe waypoints `int16` sin origen y con destino, costes enteros (10/14), presupuesto de expansión — ia CONSUME waypoints, no recalcula A* (misma separación decidir/aplicar del laboratorio) |
| `ia/docs/MOTOR.md` (propio) | decisión de época | BASE absorbida: percepción cono FOV desde el rumbo, arrive, giro limitado Pacman |
| `ia/docs/ANALISIS-BOTS-Q3-HL.md` (propio) | bots Q3/HL leídos | BASE: la IA de época es máquina de estados + navegación por waypoints + sentidos (vista/oído) — sin árboles de conducta generales |

## ADOPTA (con cita)

1. **GOAP/utilidad como extensión de las prioridades (ficha catálogo §1.1)** —
   la ficha propia (AB) fija que la época es máquina de estados + sentidos;
   el salto de la época tardía (F.E.A.R. 2005, lectura-concepto, sin ficha)
   es planificar sobre ACCIONES como dato: precondiciones/efectos como
   máscaras de hechos y coste. En ProtoLab eso es una capa que DECIDE el
   instinto (el plan dice qué hecho perseguir) y deja el steering intacto:
   misma jerarquía HUIR > PERSEGUIR > ERRAR, ahora con objetivos compuestos.
   Determinista: empates del planificador por id de acción, profundidad
   acotada, cero malloc (arrays fijos).
2. **Pathfinding como waypoints consumidos (ficha catálogo §1.1)** — gnav
   entrega los waypoints; ia añade el SEGUIMIENTO: persecución del waypoint
   actual con el steering de la casa (giro limitado + arrive), avance de
   waypoint al llegar, fin de camino → decisión normal. El A* no se
   duplica (cita D11 al revés: cada pieza una responsabilidad).
3. **Oído = percepción sin cono (ficha catálogo §1.1)** — la vista ya
   existe (`RLIA_CanSee`, cono FOV desde el rumbo); el oído de la época es
   radial: distancia <= radio, SIN FOV y sin oclusión (las paredes no
   cortan el sonido en 1998). Consulta pura usable sin Tick, misma familia
   que CanSee; el canal de reacción sigue siendo la alarma v0.4.
4. **Spawns con pool de índices y tope (ficha catálogo §1.1)** — D11:
   capacidad fija declarada, índice adquirido ANTES de resolver, error
   tipado si lleno, índice reciclado al morir. En ia: cola FIFO de spawns
   pendientes que el Tick drena (spawn deferido al tick, como el mensaje
   de Defold), tope = RLIA_MAX_AGENTS, despawn devuelve el slot.

## DESCARTA (y por qué)

1. **GOAP completo con costes flotantes y replanificación por frame** —
   F.E.A.R. replanea con colas de prioridad y reservas; en el Celeron 847
   y con determinismo byte a byte como contrato, el planificador es A*
   sobre máscaras de hechos con costes ENTEROS y profundidad acotada;
   replanificar cada frame es política del juego, no del núcleo.
2. **Árboles de conducta / HTN** — fuera de la época del módulo (la
   ficha AB no los registra en ninguna referencia leída); las prioridades
   ya cubren el contrato medido.
3. **Bus de mensajes con sockets/mutex (D13 tal cual)** — single-thread
   determinista; el contagio de pánico ya viaja por llamada directa.
4. **A* propio dentro de ia** — gnav ya decide rutas (F0 en curso);
   duplicarlo rompe la separación decidir/aplicar y el presupuesto.
