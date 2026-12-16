# gnav — MOTOR.md (fusión documentada antes de programar)

M3-3: navegación en grid para la IA del laboratorio. El problema: un
perseguidor que encuentra ruta evitando muros, con coste de CPU por
búsqueda ACOTADO y resultado determinista byte a byte.

## Dos mundos, una decisión

**Moderno (Godot G*, A* de librerías actuales).** A* con heap binario
(prioridad O(log n)), heurística octil para 8 direcciones, soporte de
jerarquías y navmesh, replanificación bajo demanda. El coste no está
acotado: una búsqueda puede expandir el mapa entero si el destino es
inalcanzable.

**Época (Doom/Quake T1/T3).** La IA de 1998 no hacía A* general: BFS
sobre tablas precomputadas, caminos por waypoints con radios, y el
coste por frame era una PARTIDA DEL PRESUPUESTO — la búsqueda se
cortaba, no congelaba el juego. El mapa entero jamás se recorría por
un solo agente en un solo tic.

**Fusión adoptada.**
- A* con heap binario y heurística octil (moderno), pero costes
  ENTEROS 10/14 sin floats (época: determinismo reproducible).
- Presupuesto de nodos expandidos por búsqueda (`GNAV_SetBudget`,
  default = grid completo): al agotarse, fail VISIBLE
  (`stats.hit_budget`, `GNAV_ERR_NOROUTE`) — el host decide
  (esperar, patrullar), el motor nunca se cuelga. Es el presupuesto
  medible de la época aplicado al A* moderno.
- Workspace 100% del host (`GNAV_WORK_BYTES`, un solo buffer, cero
  malloc): el módulo no posee memoria, hereda las reglas de gmem.
- 8-dir SIN cortar esquinas (la diagonal exige sus dos ortogonales
  libres): los muros son muros; con `allow_diag=0` se reduce a 4-dir
  (modo época).
- Desempate FIJO (F asc, luego H asc, luego índice de celda): dos
  búsquedas desde el mismo estado producen el mismo camino byte a
  byte. Sin rand, sin reloj, sin floats.

## Descartes documentados
- Navmesh/jerarquías (recast): fuera de alcance v0; el grid del
  laboratorio es pequeño y el presupuesto manda.
- Smooth path / string-pulling: lo decide el host; gnav entrega
  waypoints de celda.
- Costes por celda variables (terreno): el mapa es sólido/libre; el
  coste uniforme 10/14 es suficiente y determinista.
- Floats en F: prohibidos; todo entero.

## Contrato
`src/gnav.h`: GNavGrid (workspace del host), GNAV_Init, GNAV_SetBudget,
GNAV_Path (devuelve waypoints SIN origen, CON destino), GNavStats
(expanded, budget, hit_budget, waypoints). Congelado en `contracts/`
cuando el COORD lo mergee (misma regla M1-1).
