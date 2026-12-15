# ROADMAP — IA (11)

## Cerrado

- [x] Núcleo agente-como-dato: instintos HUIR > PERSEGUIR > ERRAR > idle,
      decisión por prioridades, steering con giro limitado + arrive.
- [x] Percepción pura `RLIA_CanSee` (rango + cono FOV).
- [x] Errar con ruido determinista de 3 senos (amplitud/frecuencia).
- [x] Calidad 0-3 (decidir cada 1/2/4/8 Ticks; steering siempre).
- [x] 2D y 3D con el mismo núcleo (`RLIA_PLANE_2D/3D`).
- [x] Oráculo 24/24 con números; ghost compile-out; presupuesto verificado.
- [x] Demo "la cacería" (presas + cazador, WASD, F2-F4) verificada por
      píxeles bajo RLSW/Xvfb (presas errando, huyendo, cazador persiguiendo).

## Pendiente (siguientes unidades, en orden)

1. **Percepción de múltiples objetivos**: elegir la amenaza/objetivo MÁS
   CERCANO de un conjunto (`RLIA_SetNearestThreatOf(n, lista)` o similar)
   — manadas contra manadas.
2. **Separación local** (módulo Físicas no existe): evitar solaparse entre
   agentes del mismo módulo, barato O(n²) acotado por presupuesto.
3. **Alarma propagada**: un agente que huye "grita" y contagia pánico a
   los que lo ven (grafo de percepción, presupuesto acotado).
4. **Hook de pathfinding**: cuando exista un módulo de mundo/rejilla, el
   steering local se mantiene y se añade una consulta de camino por API
   (documentado en MOTOR.md §5, sin reimplementar A* aquí).
5. **Roles de manada** (líder/perseguidor): composición de instintos por
   agente ya lo permite; falta la demo que lo muestre.

## Fuera de alcance deliberado (ver MOTOR.md §4)

- Árboles de conducta con nodos dinámicos, decoradores, memoria.
- Sumas ponderadas de fuerzas (steering combinado).
- Aprendizaje, redes, cualquier forma de entrenamiento.
