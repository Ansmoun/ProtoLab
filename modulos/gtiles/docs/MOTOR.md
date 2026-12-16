# MOTOR — gtiles: cómo hacen tilemaps los motores, y qué fusionamos

## Los tres mundos (fichas G3/PH1/D3 del cuartel)

**Godot 4.x** (MIT): TileMapLayer con mapa celda→datos y batching por
CUADRANTES separados por dominio (render, física, navegación — cada uno con
su lista de suciedad via SelfList); TileSet como recurso con fuentes de
atlas (margins/separation), animación por tile en columnas, TERRENO con
vecindario de 16 bits y patrones CACHEADOS para resolver autotile por
consulta.

**Defold**: celda MÍNIMA (uint16 índice + uint8 máscara H/V/R90), arrays
planos por capa (`layer * cols + x + y * cols`), batching por REGIONES de
32×32 con flag de suciedad — una celda cambiada regenera SOLO su región.

**Phaser**: colisión por CARAS ("interesting faces" incrementales),
culling por cámara con padding, orientaciones como estrategias
intercambiables, y Wangsets como formato de autotiling.

## Qué fusionamos

1. **Celda índice+máscara de Defold** (16+8 bits, arrays planos, sin
   punteros): la celda no guarda datos — los busca en el tileset, como la
   referencia indirecta de Godot.
2. **Regiones sucias de 32×32 de Defold** (bitmask por capa): el renderer
   del host rebatchea solo lo tocado; `GTL_DirtyRegions` devuelve la lista y
   `GTL_ClearDirty` la drena.
3. **TileSet de Godot** simplificado a UNA fuente de atlas (texId +
   margin/spacing + grid), animación por tile (frames + fps), custom data
   int32, solid/one-way por tile (las poligonales de Godot quedan para
   cuando gphys las pida).
4. **Terreno/autotiling**: patrón de 8 vecinos (sides+corners, subconjunto
   del vecindario 16-bit de Godot que cubre cuadrado/hex/isométrico); el
   relleno elige el tile cuyo pattern ACIERTA más bits de la vecindad real
   (empate: índice menor) — autotile por consulta como el cache de Godot,
   pero sin cache: 1024 tiles lineales son baratos. FUERA DEL MAPA CASA
   (bordes sin costura, decisión documentada).
5. **Culling y colisión de Phaser**: cull por rect de cámara fila a fila
   (orden determinista para golden tests) y colisión por rect del mundo con
   AABBs por tile; one-way se EXPONE (GTL_OneWayAt) pero lo resuelve el
   motor de físicas, como en Phaser.

## Hallazgos de implementación

1. **El orden del cull ES el contrato**: fila a fila (y, luego x) hace el
   render batcheable por filas y el golden test trivial (memcmp de quads).
   El tiempo de animación entra por parámetro: la misma cámara+tiempo da
   los mismos quads en dos mundos gemelos.
2. **Colisión por rect con redondeo hacia dentro**: y1 usa
   `(y+h-0.001)/h` para que un rect que TERMINA en el borde de un tile no
   toque la fila siguiente — el clásico bug de "me pegué al suelo y muero".
3. **Anti-tunneling es del CONSUMIDOR**: la demo del jugador cae con
   velocidad terminal (480 px/s → 8 px/paso < 1 tile). El módulo da
   consultas puntuales; integrar sub-pasos es de gphys.
4. **El autotile es idempotente por construcción** (pinta mirando vecinos
   ya pintados: segunda pasada = misma foto, probado en el oráculo) — la
   propiedad que permite "repintar" tras editar sin limpiar.
5. **Coste**: cull completo de un mapa 256×64 (4096 celdas visibles) =
   0.011 ms; autotile 11×11 = 0.003 ms. Regiones: mapa 256×64 = 8×2 = 16
   bits de suciedad por capa.

## Qué NO es gtiles

No dibuja (entrega quads con UVs: el host los manda a raylib o a los meshes
de representa3d), no hace físicas (entrega sólidos y one-way), no carga
Tiled JSON (el host parsea y llama SetTile — el formato de Phaser sobra
hasta que haya editor).
