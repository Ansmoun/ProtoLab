/* rlr3.h — Representacion 3D (7): de datos crudos a geometria.
 * Nucleo puro (headless, determinista, sin malloc). La capa raylib
 * (rlr3_raylib.h) solo SUBE y DIBUJA lo que este nucleo genera.
 *
 * Compile-out:  -DRLR3_DISABLED  (stubs vacios, cero coste).
 *
 * Modelo (ver docs/ENGINE.md):
 *   - Terreno: heightmap crudo -> rejilla de vertices+normales con LOD.
 *   - Ruta: waypoints -> Catmull-Rom remuestreado equiespaciado aprox.
 */
#ifndef RLR3_H
#define RLR3_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef RLR3_MAX_MESHES
#define RLR3_MAX_MESHES 4
#endif
#ifndef RLR3_MAX_VERTS
#define RLR3_MAX_VERTS 16384
#endif
#ifndef RLR3_MAX_ROUTES
#define RLR3_MAX_ROUTES 4
#endif
#ifndef RLR3_MAX_ROUTE_PTS
#define RLR3_MAX_ROUTE_PTS 512
#endif

typedef struct RLR3_TerrainCfg {
    float heightScale;   /* multiplicador de altura            */
    float gridStep;      /* separacion entre vertices          */
    int   step;          /* LOD: 1 = todo, 2/4 salta filas/cols */
    float ox;            /* offset de origen X del vertice (0,0) */
    float oz;            /* offset de origen Z: la malla nace en
                            (ox,oz) y crece +X/+Z; para centrar una
                            rejilla de (w-1)*gs de lado pasa
                            ox = -(w-1)*gs*0.5 (idem oz)          */
} RLR3_TerrainCfg;

/* ---- ciclo de vida ------------------------------------------------ */
int      RLR3_Init(uint32_t seed);                  /* 0 = ok */
void     RLR3_Shutdown(void);

/* ---- terreno ------------------------------------------------------- */
/* heights: w*h floats (fila por fila). Genera vertices+normales.
 * Devuelve meshId >= 0, -1 si no cabe (LOD reducido tambien cuenta:
 * con step>1 el numero de vertices baja). */
int      RLR3_TerrainFromHeight(const float *heights, int w, int h,
                                const RLR3_TerrainCfg *cfg);
/* Igual, desde bytes 0..255 (una imagen grayscale SON estos datos). */
int      RLR3_TerrainFromBytes(const uint8_t *bytes, int w, int h,
                               const RLR3_TerrainCfg *cfg);
/* Heightmap PROCEDURAL determinista (value noise fBm, sin malloc, sin
 * dependencias): llena heights (w*h floats, fila por fila) con ruido
 * suave de 'octavas' capas. base + amp*[-1..1]. frec = celdas por nodo
 * de la octava base (2 = muy grande, 8 = colinas). ridg != 0 crea
 * crestas afiladas (1 - |2n-1|), tipo cordillera. Igual semilla ->
 * mismo mapa, bit a bit. Devuelve 0 ok, -1 en argumentos malos. */
int      RLR3_HeightmapProcedural(float *heights, int w, int h,
                                  float base, float amp, float frec,
                                  int octavas, int ridg, uint32_t seed);

/* Consulta de la malla generada (buffers vivos). */
const float *RLR3_MeshVerts(int meshId, int *count);
const float *RLR3_MeshNormals(int meshId);
/* Indices de triangulos (v0.2): 3 por tri, 2 tri por celda, winding CCW
 * visto desde +Y (malla lista para Draw con material del consumidor).
 * Devuelve el NUMERO de indices (o -1); *out apunta al buffer interno.
 * Epoca: listas de indices de PS2/GameCube (memoria/2). Moderno: mismo
 * index buffer que esperaria raylib rlgl o cualquier GPU. Se regenera
 * con SetLOD. */
#ifndef RLR3_MAX_IDX
#define RLR3_MAX_IDX 98304   /* 6 * (128*128) */
#endif
int      RLR3_MeshIndices(int meshId, const uint32_t **out);
int      RLR3_MeshGrid(int meshId, int *gw, int *gh);   /* rejilla efectiva */
void     RLR3_SetLOD(int meshId, int step);             /* regenerar con otro LOD */

/* ---- rutas ---------------------------------------------------------- */
/* Catmull-Rom por los waypoints (3 floats c/u), remuestreado a samples
 * puntos. Devuelve routeId >= 0, -1 si no cabe. */
int      RLR3_AddRoute(const float *waypoints, int n, int samples);
const float *RLR3_RoutePts(int routeId, int *count);

/* ---- chunks + LOD geomorfico (v0.4) ----------------------------------- */
/* Divide UN heightmap grande en chunks (sub-rejillas) y gestiona el LOD
 * de cada uno por distancia a la camara. Epoca: streaming de chunks de
 * TES II/Minecraft (piezas del mundo que se cargan/recortan solas).
 * Moderno: LOD continuo por distancia (step interpolado entre near y
 * far) con reconstruccion SOLO al cambiar de escalon. Un grupo de chunks
 * por mundo: llamar de nuevo reemplaza el grupo (determinista, sin
 * malloc). Los chunks VIVEN EN SU PROPIO pool (no gastan RLR3_MAX_MESHES).
 * chunkSize se recorta a [8,32]; el chunk de borde se recorta al mapa. */
int      RLR3_ChunkedTerrain(const float *heights, int w, int h,
                             const RLR3_TerrainCfg *cfg, int chunkSize);
int      RLR3_ChunkCount(void);
const float *RLR3_ChunkVerts(int chunkId, int *count);
const float *RLR3_ChunkNormals(int chunkId);
int      RLR3_ChunkGrid(int chunkId, int *gw, int *gh);
int      RLR3_ChunkIndices(int chunkId, const uint32_t **out);
int      RLR3_ChunkStep(int chunkId);   /* LOD vigente (1 = todo) */
/* LOD por distancia: d = dist(cam, centro del chunk) en unidades de
 * mundo. d <= distNear -> stepNear; d >= distFar -> stepFar; entre medias
 * el step se interpola lineal (redondeado hacia abajo, min 1). Solo
 * reconstruye los chunks cuyo escalon cambia. Orden fijo = determinista. */
void     RLR3_ChunkLOD(float camX, float camZ,
                       int stepNear, int stepFar,
                       float distNear, float distFar);

/* ---- presupuesto ----------------------------------------------------- */
void     RLR3_SetQuality(int q);        /* 0..3 (reservado; LOD es el escalon real) */

/* ---- columnas voxel (Comanche, 1992) --------------------------------- */
/* Representacion alternativa del MISMO heightmap: para cada columna de
 * pantalla se marcha por el rayo (z creciente), se consulta la altura y
 * con un y-buffer se pinta el span vertical (lo mas alto tapa a lo de
 * atras). Epoca: Comanche Voxel Space — sin GPUs, un y-buffer por
 * columna. Moderno: el mismo truco que usan los canvas 2D baratos de
 * hoy cuando no hay depth buffer. Nucleo puro: out RGBA w*h (w<=640,
 * h<=400), paleta por altura, determinista bit a bit.
 * camH en unidades de mundo; pitch en pantalla (pixeles); fov en rad. */
void     RLR3_VoxelRender(int meshId, uint8_t *out, int w, int h,
                          float camX, float camZ, float camH,
                          float pitch, float fov);

#ifdef __cplusplus
}
#endif
#endif /* RLR3_H */
