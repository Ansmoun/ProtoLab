# gnav — REFERENCES.md (puerta 1: referencias consultadas)

Unidad F0 de la cola del roadmap §3.1. La puerta 1 exige leer las fichas
del cuartel (`Central-/ordenes/ProtoLab/rescate/fichas/`) antes de
tocar código. gnav YA está MADURO con demo visual y oráculo de píxeles
(commit 49e7bc0): esta unidad añade la verificación F0 (oráculo gtest,
fuzz, golden, presupuesto) sobre el código existente — cero cambios en
`src/` salvo bug con regresión documentada.

## Fichas del cuartel consultadas

| Ficha | Qué miraba | Qué adopta gnav |
|---|---|---|
| `ai/alfa-AB-ai.md` (A/B ai, ALFA, orden CONTINUIDAD-ALFA-V3) | ¿Existe "IA de motor" reutilizable en las referencias? Contrato medido: agentes que persiguen/huyen/erran, núcleo puro determinista sin malloc. | El veredicto CONSERVAR confirma el hueco: en ninguna referencia (DOOM-3 `game/`, Q3 `code/game/ai_*`) existe IA como pieza de motor — viven en el game code GPL. Adopto sus dos invariantes como contrato del módulo: **núcleo puro determinista** y **cero malloc** (workspace 100% del host, `GNAV_WORK_BYTES`). También su advertencia de determinismo: la IA de Q3 usa random no sembrado por sistema — gnav no lleva ninguna aleatoriedad, la misma consulta devuelve SIEMPRE el mismo camino bit a bit. |
| `godot/bravo-G3-tilemap.md` (Godot TileMapLayer) | Cómo organiza Godot los datos por celda para batching de render/físicas/**navegación**. | Modelo de celda índice lineal (`y*w+x`) sobre bitmap de sólidos del host: el bitmap NUNCA es propiedad del módulo (igual que el `TileMapCell` referencia sources, no los posee). El workspace plano de arrays paralelos (g/f/closed/heap/came_from) sigue el espíritu de cuadrantes por dominio: navegación separada del render, sin objetos por celda. |

No hay ficha específica de A*/navmesh en el cuartel (buscado: navmesh,
pathfind, a* en todas las fichas — solo la G3 toca navegación por
celdas). La base conceptual de A* con heap binario y heurística octil
ya está documentada en `docs/ENGINE.md` (fusión moderno/época) de la
ronda de madurez; esta F0 no la cambia.

## Base vendored

Ninguna. gnav es implementación propia (C99 puro, 170 líneas); no se
incorpora código de terceros en esta unidad.

## Práctica del repo que se verifica

- Contrato de determinismo duro (docs/ENGINE.md, gnav.h:66-68): desempate
  FIJO (F asc, luego H asc, luego índice asc) → la misma consulta
  devuelve el mismo camino bit a bit. La F0 lo convierte en test
  golden byte a byte, no solo en el memcmp ×2 del oráculo actual.
- Presupuesto de nodos expandidos (`GNAV_SetBudget`, fail visible con
  `hit_budget`): herencia de la época aplicada al A* moderno. La F0 lo
  mide con `GT_Budget` (presupuesto GNAV_Path sobre grid 24×13 del
  demo: techo 0.05 ms de GPU-side equivalent — es puro cómputo entero).
- Sin malloc, sin relojes, sin floats en la ruta (costes enteros 10/14).

## Qué se descarta y por qué

- Navmesh con polígonos y jerarquías (moderno avanzado, Godot/Recast):
  fuera de escala del motor ProtoLab; el grid 8-dir con presupuesto
  cubre el perseguidor del laboratorio. Documentado en ENGINE.md, no se
  reabre.
- Costes en coma flotante o `sqrt` en la heurística: romperían el
  determinismo bit a bit exigido por gsave/gnet/replay.
- Heap con comparador no determinista (punteros, random): descartado —
  el desempate fijo por índice es el corazón del contrato.

## Licencias

gnav: código propio del repo (C99). Fichas del cuartel: notas internas
de auditoría, sin código copiado. Godot G3: lectura-concepto (MIT),
nada vendored.
