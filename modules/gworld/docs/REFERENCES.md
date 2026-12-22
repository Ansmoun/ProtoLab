# gworld — REFERENCIAS (puerta 1)

Qué se estudió, qué se adopta, qué se descarta. Fichas del cuartel
(`Central-/ordenes/ProtoLab/rescate/fichas/`). Cero código externo.

## Fichas estudiadas

| Fuente | Qué miraba | Qué adopta gworld |
|---|---|---|
| `xash3d/bravo-X1-cvars-edicts.md` (X1, GPL-3, lectura-concepto) | el sucesor vivo del modelo de época: edicts con campos fijos, flag free con freetime, broadphase en arrays estáticos | EL CORAZÓN DEL MÓDULO: tabla plana de entidades con reuso de ranura y LÁPIDA (el serial/generación sube al liberar — el handle viejo nunca resucita). Cero malloc por frame, iteración por índice determinista. |
| `godot/bravo-G18-objectdb-instanceid.md` (G18, MIT) | ObjectID de 64 bits en tres partes (índice 24 + validador 39 + bit refcount); resolver es comparar validador, mismatch = nullptr, nunca puntero colgante | La semántica del handle VALIDADO: `(gen<<16\|index)` es la versión 32-bit de la misma idea. ADOPTA la validación O(1) por comparación; DESCARTA el validador de 39 bits y el bit de refcount (16 bits de generación bastan para la casa y el formato GWLD es 32-bit estable). |
| `defold/bravo-D11-factory-spawn.md` (D11, lectura-concepto) | factory con pool de índices de capacidad fija, spawn diferido, carga perezosa del prototipo | ADOPTA el pool de índices con TECHO explícito (GW_ERR_FULL al agotarse, jamás crecer silencioso). DESCARTA el spawn diferido y la carga perezosa: aquí no hay IO ni prototipos — spawn es O(1) sobre la tabla. |
| `godot/bravo-G30-node.md` (G30, MIT) | la jerarquía moderna: enter/ready/exit PROPAGAN por el subárbol con órdenes distintos, guardia blocked, ready en orden invertido | ADOPTA el CONCEPTO de jerarquía (un padre, hijos en orden de índice, destrucción en cascada hijos-primero con lápidas contables). DESCARTA la propagación de callbacks (enter/ready/señales): el mundo de la casa es DATOS puros — el consumidor itera y decide; sin orden de ready invertido que domesticar. |
| `ai/alfa-AB-ai.md` (A/B contra Godot/bgfx/Filament/id Tech/DOOM-3) | IA como pieza de motor vs game code | VEREDICTO CONSERVAR de la ficha: la IA vive encima del mundo como CONSUMIDOR de queries (agentes por prioridades iteran entidades con componentes). gworld le da la superficie: Query por tipo, Query2 (intersección) y QueryMask (máscara de hasta 32 tipos), todas en índice ascendente. |
| `handmade-hero/bravo-H2-replay-determinismo.md` (H2) | replay bit-exacto (la misma disciplina que gmotor ya materializó) | Save/Load GWLD bit-exacto: el mundo entero (celdas gen/flags + componentes + jerarquía) vuelve EXACTO; la exigencia de mundo recién iniciado con tipos en el mismo orden hace el snapshot auto-validante. |

## Qué se descarta y por qué

- **Archetypes y schedules ECS (DOTS/Bevy)**: fuera de v1 — un slot por
  entidad y tipo basta para la casa; la iteración por índice ya es
  determinista sin sistema de scheduling.
- **Señales y propagación de callbacks (Godot)**: el mundo no ejecuta
  código de juego; expone datos y orden. El tick por fases lo posee el
  consumidor (docs/ENGINE.md).
- **Validador de 39 bits / handles de 64 bits (Godot G18)**: el formato
  GWLD y los handles de 32 bits son ESTABLES y suficientes; agrandar el
  handle rompería la serialización sin ganancia medible.
- **Spawn diferido / carga perezosa (Defold D11)**: sin IO en el módulo;
  el techo explícito con error es el contrato honesto de la casa.
- **Broadphase areanodes (Xash3D sv_world)**: dominio de colisiones, no
  de ciclo de vida — otro módulo lo tomará si el roadmap lo abre.

## Coste de la decisión (para puerta 5)

- Handle 32-bit con 16 bits de generación: lápida por ranura a partir
  de 65536 reusos — con 4096 entidades y reuso FIFO son ~16 ciclos
  completos del mundo; suficiente para la casa, documentado como límite.
- Query sin archetypes: iterar N entidades por tipo es O(N) con salto
  de bits por celda — el presupuesto duro (puerta 5) mide el caso lleno
  (4096 entidades) en lugar de esconderlo tras un índice.
