# REFERENCIAS — gtiles (pase F0, 2026-12-18, BRAVO)

Puerta 1 del testamento. Fichas del cuartel leídas con citas verificadas.
El pase F0 de gtiles NO reescribe lo que ya funciona (cull, capas animadas,
autotiling, colisiones, GTLD1, Tiled JSON: 128+47 checks, golden GTLD1):
lo cierra adoptando lo que las fichas marcaron como "extras que no
tenemos" y que la línea F0 del roadmap exige o permite.

## Fichas leídas

| Ficha | Sistema | Veredicto |
|---|---|---|
| `defold/bravo-D3-tilemaps.md` | TileGrid/tilesource | BASE ya absorbida (celda índice+máscara 3 bits, regiones 32x32 dirty, arrays planos); adopta VISIBILIDAD POR CAPA |
| `godot/bravo-G3-tilemap.md` | TileMap/TileSet | autotile por consulta (patrón cacheado) ya absorbido; valida vecindario de 8 bits como caso cuadrado del 16-bit |
| `phaser/bravo-PH1-tilemaps.md` | Tilemaps components | benchmark de capacidades; adopta CULL PADDING, WANGSETS y WEIGHTED RANDOMIZE |

## ADOPTA (con cita)

1. **Visibilidad por capa** — D3: "Capas: identificadas por hash (nombre),
   con visibilidad conmutable". Traducción: `GTL_SetLayerVisible(w, layer,
   bool)` con máscara de 8 bits en el mundo; `GTL_Cull` de una capa
   invisible devuelve 0 sin recorrer celdas. El host (gsprite/geditor)
   conmuta capas sin tocar el mapa.
2. **Cull padding** — PH1: "de la cámara al rango de tiles visibles con
   padding configurable (cullPaddingX/Y)". Traducción:
   `GTL_SetCullPad(w, padX, padY)` — el rango de tiles del cull crece padX
   tiles por lado en X y padY en Y (para tiles más altos que la celda,
   sombras y parallax); 0 por defecto = comportamiento actual intacto.
3. **Autotiling por wang-ids (colores de Tiled)** — PH1: "Wangsets de
   Tiled como fuente de autotiling — leer wang-ids por tile da autotiling
   SIN inventar formato propio"; G3: el patrón del tile se cachea para
   "resolver el autotile por CONSULTA, no por búsqueda". Traducción:
   `GTL_SetWang(tile, wang[8])` guarda los 8 colores de peering del tile
   (0 = comodín, mismo orden de bits que el patrón de 8 vecinos) y
   `GTL_AutotileWang(w, layer, rect)` elige por celda el candidato cuyo
   color casa con el que cada vecino YA COLOCADO exige en el bit opuesto;
   gana el candidato con más restricciones satisfechas, empate = índice
   menor (misma regla que GTL_Autotile). El wang NO viaja en GTLD1 v1
   (formato cerrado por el golden): es decoración del tileset de la
   sesión, se redefine al cargar.
4. **WeightedRandomize determinista** — PH1: "WeightedRandomize (relleno
   con pesos por índice), composición de mapa desde código". Traducción:
   `GTL_WeightedRandomize(w, layer, rect, entradas, n, rng*)` con el
   estado xorshift32 PROPIEDAD DEL HOST (pasa y devuelve su puntero):
   la aleatoriedad entra por parámetro — regla de determinismo del motor.

## DESCARTA (y por qué)

1. **Vecindario 16-bit / iso-hex** — G3/PH1: "si se pide iso/hex"; el
   roadmap F0 de gtiles es cuadrado. Queda anotado para el techo.
2. **Caras interesantes incrementales** — PH1: colisión por caras sirve a
   gphys; gtiles ya da QuerySolids/MoveBox. Se adoptará cuando gphys
   pida polígonos por tile (pendiente ya anotado en ESTADO).
3. **Componentes-función por archivo** (PH1) y **cuadrantes por dominio**
   (G3): filosofía ya validada en el diseño v0.1 (API de fichas puras,
   una suciedad por regiones); no duplica puertas.
4. **Nada de código de los tres motores**: Defold NO-EXTRACCIÓN,
   Godot/Phaser Concepto — solo diseños (FILTRO 2), C99 propio.
