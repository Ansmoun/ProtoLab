/* gmesh.h — ProtoLab módulo nuevo F1 #4 (catálogo §6.10): sistema de mallas.
 *
 * Formatos de vértice declarativos, index buffers u16 y 3 LODs por
 * malla, con carga .glb (glTF 2.0 binario). C99 puro; la geometría usa
 * pools estáticos y gmesh administra los metadatos y las texturas RGBA.
 * Diseño: docs/DESIGN.md.
 */
#ifndef GMESH_H
#define GMESH_H

#include <stddef.h>
#include <stdint.h>

#define GMESH_VERSION "gmesh v0.2.0"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum GMEResult {
    GME_OK = 0,
    GME_ERR_ARG = -1,     /* id/argumento inválido */
    GME_ERR_FULL = -2,    /* tabla o pools agotados */
    GME_ERR_LOCKED = -3,  /* LOD sellado (inmutable) */
    GME_ERR_RANGE = -4,   /* índice/u32 fuera de rango u16 */
    GME_ERR_FMT = -5,     /* formato o GLB malformado */
    GME_ERR_SIZE = -6     /* techo estructural excedido */
} GMEResult;

/* Formato de vértice declarativo (Filament F1): bits elegidos por
 * malla+LOD; el stride se deriva de los bits (GME_Stride). */
#define GME_VF_POS     (1u << 0) /* 12 B: 3 x f32 (obligatorio) */
#define GME_VF_NORMAL  (1u << 1) /* 12 B: 3 x f32 */
#define GME_VF_UV      (1u << 2) /*  8 B: 2 x f32 */
#define GME_VF_TANGENT (1u << 3) /* 16 B: 4 x f32 */
#define GME_VF_COLOR   (1u << 4) /*  4 B: 4 x u8  */
#define GME_VF_VALID \
    (GME_VF_POS | GME_VF_NORMAL | GME_VF_UV | GME_VF_TANGENT | GME_VF_COLOR)

#define GME_MAX_MESHES   32
#define GME_MAX_LODS     3
#define GME_MAX_VERTICES 65536u
#define GME_MAX_INDICES  131072u
#define GME_MAX_NAME     32

typedef struct GME_VertexData {
    float pos[3];
    float nrm[3];
    float uv[2];
    float tan[4];
    uint8_t color[4];
} GME_VertexData;

typedef struct GMELodInfo {
    uint32_t fmt;        /* bits GME_VF_* de este LOD */
    uint32_t vertFirst;  /* slice en el pool de vértices */
    uint32_t vertCount;
    uint32_t indexFirst; /* slice en el pool de índices u16 */
    uint32_t indexCount;
    uint32_t stride;     /* bytes por vértice == GME_Stride(fmt) */
    float    errPx;      /* umbral de error de pantalla del LOD */
    int      sealed;     /* 1 = inmutable */
} GMELodInfo;

/* Rangos de índices conservados desde las primitivas de un GLB.
 * index_start es relativo al puntero devuelto por GME_IndexPtr(mesh, lod). */
typedef struct GME_MaterialRange {
    int index_start;
    int index_count;
    int material_id;
} GME_MaterialRange;

/* Imagen RGBA8 decodificada. La memoria pertenece a gmesh y es válida
 * hasta Destroy del mesh, recarga del LOD o GME_Shutdown. */
typedef struct GME_Texture {
    const uint8_t* rgba8;
    int width;
    int height;
} GME_Texture;

typedef struct GMEStats {
    uint32_t meshesLive;
    uint64_t meshesTotal;
    uint64_t destroyedTotal;
    uint64_t vertsServed;
    uint64_t indicesServed;
    uint64_t glbLoadsTotal;
    uint64_t lodSelectsTotal;
} GMEStats;

/* Vida del módulo */
int  GME_Init(void);        /* 0 ok; RESET total, builder incluido */
void GME_Shutdown(void);

/* Tabla de mallas (ids = índices de hueco; Destroy libera el hueco de
 * tabla; los slices de pools NO se compactan hasta Init — documentado) */
int  GME_MeshCreate(const char* name);
int  GME_MeshDestroy(int mesh);
int  GME_MeshCount(void);
const char* GME_MeshName(int mesh);
int  GME_MeshLods(int mesh); /* LODs con datos (sellados o en curso) */

/* Builder por (malla, LOD) */
int  GME_LODBegin(int mesh, int lod, uint32_t fmt,
                  uint32_t maxVerts, uint32_t maxIndices);
int  GME_Vertex(int mesh, int lod, const GME_VertexData* v);
int  GME_Index(int mesh, int lod, uint16_t i);
int  GME_Tri(int mesh, int lod, uint16_t a, uint16_t b, uint16_t c);
int  GME_LODEnd(int mesh, int lod, float errPx); /* sella e inmutabiliza */

/* Consulta de datos (punteros VIVOS en los pools; lectura en frame) */
uint32_t GME_Stride(uint32_t fmt);   /* 0 si fmt malo */
const GMELodInfo* GME_GetLODInfo(int mesh, int lod);
const void*     GME_VertexPtr(int mesh, int lod);
const uint16_t* GME_IndexPtr(int mesh, int lod);

/* Metadatos de materiales/texturas de un GLB cargado en este LOD.
 * Devuelven 0/NULL si no hay metadatos o el identificador es inválido. */
int GME_GetMaterialRangeCount(int mesh, int lod);
const GME_MaterialRange* GME_GetMaterialRanges(int mesh, int lod);
int GME_GetMaterialCount(int mesh, int lod);
int GME_GetMaterialTexture(int mesh, int lod, int material_id);
int GME_GetTextureCount(int mesh, int lod);
const GME_Texture* GME_GetTexture(int mesh, int lod, int idx);

/* Selección determinista de LOD: el de mayor detalle con
 * errPx >= screenErrorPx; si ninguno, el más burdo. -1 si id malo. */
int  GME_SelectLOD(int mesh, float screenErrorPx);

/* Carga glTF 2.0 binario: primitives re-basados y concatenados,
 * POSITION requerido + NORMAL/TEXCOORD_0 opcionales, índices
 * u32/u16 normalizados a u16. Entrada = bytes en memoria. */
int  GME_LoadGLB(int mesh, int lod, const void* data, size_t n);

/* Kit procedural code-first: cajas biseladas y octaedros con flat
 * shading y color por cara determinista. Crean malla + LOD0. */
int GME_KitBox(const char *name, const float center[3],
               const float half[3], float bevel, float jitter,
               const uint8_t color[4], uint32_t seed);
int GME_KitOcta(const char *name, const float center[3], float radius,
                float jitter, const uint8_t color[4], uint32_t seed);

/* Fusiona LOD0 sellados en orden, re-baseando índices u16. Exige mismo
 * fmt en todas las fuentes; no modifica las fuentes. */
int GME_KitMerge(const char *name, const int *meshes, int n, float errPx);

const GMEStats* GME_GetStats(void);
const char* GME_GetError(void);

#ifdef __cplusplus
}
#endif

#endif /* GMESH_H */
