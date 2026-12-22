# API — Representación 3D (7)

Header: `src/rlr3.h`. Compile-out: `-DRLR3_DISABLED` (stubs vacíos).

## Ciclo de vida

| Función | Descripción |
|---|---|
| `int RLR3_Init(uint32_t seed)` | Estado estático a cero. 0 = ok. |
| `void RLR3_Shutdown(void)` | Libera todo (sin malloc). |

## Terreno

```c
typedef struct RLR3_TerrainCfg {
    float heightScale;   // multiplicador de altura
    float gridStep;      // separación entre vértices
    int   step;          // LOD: 1 = todo, 2/4 salta filas/columnas
} RLR3_TerrainCfg;
```

| Función | Descripción |
|---|---|
| `int RLR3_TerrainFromHeight(const float *heights, int w, int h, const cfg*)` | Alturas crudas → rejilla de vértices+normales. id ≥ 0, -1 si no cabe. |
| `int RLR3_TerrainFromBytes(const uint8_t *bytes, int w, int h, const cfg*)` | Una imagen grayscale SON estos datos (byte/255). Máx 4096 celdas de origen. |
| `void RLR3_SetLOD(int meshId, int step)` | Regenera con otro LOD EN CALIENTE (los datos de origen se guardan). |
| `const float* RLR3_MeshVerts(int id, int *count)` | Buffer vivo (count × float[3]). |
| `const float* RLR3_MeshNormals(int id)` | Normales por diferencia finita de la rejilla: n = normalize(-dh/dx, 2, -dh/dz). |
| `int RLR3_MeshGrid(int id, int *gw, int *gh)` | Rejilla efectiva tras el LOD. |

## Rutas (Catmull-Rom interpolante)

| Función | Descripción |
|---|---|
| `int RLR3_AddRoute(const float *waypoints, int n, int samples)` | Spline que PASA por los n waypoints (3 floats c/u), remuestreada a `samples` puntos. id ≥ 0, -1 si no cabe (máx 512 pts, 4 rutas). |
| `const float* RLR3_RoutePts(int id, int *count)` | Buffer vivo de la polilínea. |

La curva es la Catmull-Rom de la época: tangentes de los vecinos, cero
asignaciones, extremos EXACTOS en los waypoints primero y último.

## Chunks + LOD geomórfico (v0.4)

```c
int  RLR3_ChunkedTerrain(const float *heights, int w, int h,
                         const RLR3_TerrainCfg *cfg, int chunkSize);
int  RLR3_ChunkCount(void);
const float *RLR3_ChunkVerts(int chunkId, int *count);
const float *RLR3_ChunkNormals(int chunkId);
int  RLR3_ChunkGrid(int chunkId, int *gw, int *gh);
int  RLR3_ChunkIndices(int chunkId, const uint32_t **out);
int  RLR3_ChunkStep(int chunkId);
void RLR3_ChunkLOD(float camX, float camZ, int stepNear, int stepFar,
                   float distNear, float distFar);
```
Divide UN heightmap en chunks (sub-rejillas) en un pool PROPIO (no
gasta RLR3_MAX_MESHES): hasta 64 chunks, chunkSize recortado a [8,32],
chunk de borde recortado al mapa, coords globales preservadas (los
vértices quedan donde estaban en el mapa entero). Época: streaming de
chunks de TES II/Minecraft. Moderno: LOD continuo por distancia — el
step se interpola lineal entre distNear/distFar (d<=near → stepNear,
d>=far → stepFar, entre medias redondeo hacia abajo) y SOLO se
reconstruye el chunk cuyo escalón cambia. Un grupo por mundo: llamar de
nuevo reemplaza el grupo. Orden fijo = determinista; sin malloc.
Devuelve nº de chunks (>=1) o -1. Medido: LOD sin cambios = 0.00006 ms;
rebuild de 16 chunks (128×128, size 32) = 0.066 ms.

## Contrato

- Terreno 64×64 regenerado = 0.021 ms; ruta 64 wp → 512 pts = 0.00536 ms
  (límite 0.05 ms cada uno).
- Sin malloc; buffers estáticos (4 mallas × 16384 verts, 4 rutas × 512 pts).
- Determinista: mismos datos → misma malla / ruta (memcmp = 0).
- `-DRLR3_DISABLED` compila fuera con stubs vacíos.
- `RLR3_SetQuality(0..3)` reservado (el escalón real es el LOD).

## Índices de triángulos (v0.2)

```c
int RLR3_MeshIndices(int meshId, const uint32_t **out);  // nº de índices
```

- 3 índices por triángulo, 2 tris por celda, winding CCW visto desde +Y.
- Cobertura completa sin islas; se REGENERA con `SetLOD` (los buffers
  vivos cambian: re-obtener el puntero tras cada SetLOD).
- La malla queda lista para Draw con material del consumidor (raylib
  rlgl o cualquier index buffer de GPU). Rebuild 32×32 con índices =
  0.006 ms.

## Columnas voxel (Comanche) (v0.3)

```c
void RLR3_VoxelRender(int meshId, uint8_t *out, int w, int h,
                      float camX, float camZ, float camH,
                      float pitch, float fov);
```

- Render Software por columnas sobre la malla del módulo (h<=400),
  paleta por altura, determinista bit a bit. `camH` en unidades de
  mundo; `pitch` en pantalla (píxeles); `fov` en radianes.
- Útil como ruta 100% CPU (sin GL) para thumbnails y pruebas headless.
