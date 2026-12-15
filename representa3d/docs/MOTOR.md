# MOTOR — Representación 3D (módulo 7): qué es y cómo funciona

> Escrito ANTES de programar (método de los dos mundos, orden admin).
> Módulo ALFA nº 9. El NÚCLEO decide (de datos crudos → geometría 3D:
> terreno, rutas — matemática pura, headless, determinista) y la capa
> raylib APLICA (sube la malla y la dibuja).

## 1. Qué ES la representación aquí (modelo central)

- **Entrada flexible, salida malla declarada**: los datos llegan como
  bytes/floats crudos (un heightmap es una imagen GRAYSCALE o un array —
  para el núcleo es LO MISMO) y salen como buffers de vértices+normales
  con su recuento. La generación es PARAMETRIZADA: `heightScale`,
  `gridStep` (separación), `step` (LOD: saltar filas/columnas 1/2/4).
- **Terreno por rejilla** (lo universal): cada celda del heightmap →
  vértice (x, h·heightScale, z); normales por vértice con diferencia
  finita barata (vecinos de la rejilla, sin producto vectorial completo).
- **Rutas por Catmull-Rom** (la época, barata): waypoints → spline que
  PASA por los puntos, remuestreada a N puntos equiespaciados aprox. Sin
  B-splines ni ajuste de curvas: la ruta es una línea que un jugador/IA
  puede seguir.
- **2D y 3D con el MISMO núcleo**: el heightmap ES un plano 2D elevado;
  la ruta 2D (x,y) y la 3D (x,y,z) usan el mismo Catmull-Rom (z=0 si los
  waypoints son 2D).

Restricción declarada: **generar la malla de un terreno 64×64 ≤ 0.05 ms**
y **remuestrear una ruta de 64 waypoints a 512 puntos ≤ 0.05 ms**, sin
malloc, determinista (mismos datos → misma malla, memcmp = 0).

## 2. Mundo moderno (de dónde se copia la FORMA, no el código)

- **Importadores de DEM/heightmap (World Machine, GDAL)**: se adopta la
  idea de "datos → malla" con escala y LOD declarados. Se descarta el
  soporte de formatos geográficos (proyecciones, tiles): el consumidor
  trae los datos crudos.
- **Splatting de terrenos**: se anota en ROADMAP (necesita shaders; RLSW
  del laboratorio no soporta GLSL).
- **Splines 3D de rutas (GPX→curva)**: se adopta el remuestreo
  equiespaciado; se descarta el parsing de GPX (el consumidor da puntos).

## 3. Mundo de época (de dónde se copia la RESTRICCIÓN)

- **Comanche voxel (heightmaps proyectados por columna)**: la lección es
  que UN heightmap puede representarse de varias maneras según el
  presupuesto. Aquí: rejilla con LOD (step 1/2/4) — el escalón de calidad
  ES geomorfología barata (LOD geomórfico de la época).
- **Catmull-Rom de la época**: la curva que pasa por los puntos, 1 tabla
  de tangentes, cero asignaciones — se adopta tal cual.
- **Normales por diferencia finita**: la luz de la época se calculaba con
  la pendiente de la rejilla — se adopta (normal ≈ normalize(Δx, 2·step,
  Δz)), coste mínimo.

## 4. La fusión y qué se descarta, explícitamente

| Del mundo moderno                          | Del mundo de época                        |
|---------------------------------------------|-------------------------------------------|
| datos crudos → malla parametrizada          | LOD por step (1/2/4) geomorfología barata  |
| remuestreo equiespaciado de rutas           | Catmull-Rom barato que pasa por los puntos |
| normales por vértice                        | diferencia finita de la rejilla            |
| buffer declarado (v+n+count)                | buffers estáticos acotados, cero malloc    |

Se descarta de ambos mundos: splatting (shaders), chunk streaming/quadtree
LOD (unidad futura si el terreno es grande), parsing de formatos
geográficos, suavizado gaussiano costoso (el suavizado es del consumidor
sobre los datos, antes de entrar).

## 5. Relación con otros módulos (por API pública)

- **Telemetría (14)**: la demo se mide (scope `rlr3_terrain`, `rlr3_route`).
- **Cámara (3)**: toma 3D del terreno con `RLC_AddShot3D` + trauma.
- **Texturas (5)**: un heightmap importado como imagen puede ADEMÁS
  pegarse como decal — el consumidor compone por API (anotado, no
  requerido).
- **Deformación (19)**: el terreno generado es una malla de vértices como
  las suyas — el consumidor puede pasarla a `RLDF_AddMesh` (anotado).
