# ROADMAP — Representación 3D (7)

## Cerrado

- [x] Terreno desde datos crudos (floats) o imagen grayscale (bytes):
      heightScale, gridStep, LOD step 1/2/4 con regeneración en caliente.
- [x] Normales por vértice con diferencia finita de rejilla (coste mínimo).
- [x] Rutas Catmull-Rom interpolantes con remuestreo parametrizable.
- [x] Oráculo 25/25; ghost compile-out; presupuestos verificados.
- [x] Demo "el valle": PNG importado → terreno 3D + ruta sobre la
      superficie, verificada por píxeles bajo RLSW/Xvfb (terreno 3.1-3.6k
      muestras, ruta ~200 muestras).

## Pendiente (siguientes unidades, en orden)

1. ~~**Índices de triángulos**~~ — **HECHO (2026-12-15)**:
   `RLR3_MeshIndices` (2 tris por celda, winding CCW visto desde +Y,
   cobertura completa sin islas; se regenera con SetLOD; rebuild 32×32
   con índices = 0.006 ms). La malla está lista para Draw con material
   del consumidor.
2. **Splatting de texturas por pendiente/altura** (necesita GLSL; RLSW no
   soporta — queda para GPU del laboratorio, como Post-proceso).
3. **Chunks + LOD geomórfico continuo** (terrenos > 128×128 con streaming
   de chunks; hoy un solo bloque estático).
4. **GPX/rutas con altura propia**: waypoint con timestamp → velocidad del
   recorrido (el consumidor puede hacerlo hoy con RLR3_RoutePts).
5. ~~**Columnas voxel (Comanche)**~~ — **HECHO (2026-12-15)**:
   `RLR3_VoxelRender` (ray-march por columna con y-buffer, paleta por
   altura, núcleo puro RGBA hasta 640×400; 320×200 = 0.11 ms,
   determinista bit a bit). Calidad mínima SIN GPU del mismo heightmap.

## Fuera de alcance deliberado (ver MOTOR.md §4)

- Formatos geográficos (proyecciones, tiles, GDAL).
- Sombreado de terreno en el núcleo (eso es del render del consumidor).
- Suavizado/filtros de datos (el consumidor prepara sus datos).
