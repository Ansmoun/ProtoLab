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

## Contrato

- Terreno 64×64 regenerado = 0.021 ms; ruta 64 wp → 512 pts = 0.00536 ms
  (límite 0.05 ms cada uno).
- Sin malloc; buffers estáticos (4 mallas × 16384 verts, 4 rutas × 512 pts).
- Determinista: mismos datos → misma malla / ruta (memcmp = 0).
- `-DRLR3_DISABLED` compila fuera con stubs vacíos.
- `RLR3_SetQuality(0..3)` reservado (el escalón real es el LOD).
