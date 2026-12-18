/* gmesh — contenedor de mallas de la casa (unidad F1 #4, catálogo §6.10).
 *
 * Formatos de vértice declarativos (máscara de atributos, offsets derivados
 * por función pura — Defold D27), index buffers 16/32 bits con techos
 * honestos, 3 LODs por mesh con selección por distancia determinista, y
 * carga glb (glTF 2.0 binario). Handles con generación (bgfx B1). Núcleo
 * sin raylib, cero malloc por operación, determinista. La subida a GPU y
 * el cache de draw son de otra unidad (representa3d apunta, no resuelve).
 */
#ifndef GMESH_H
#define GMESH_H

#include <stddef.h>
#include <stdint.h>

#define GMESH_MAX_MESHES 256
#define GMESH_MAX_VERTS  65536
#define GMESH_MAX_IDX    196608
#define GMESH_MAX_LODS   3
#define GMESH_GLB_MAX    8    /* meshes por carga */
#define GMESH_GLB_SCRATCH (8u*1024u*1024u) /* techo de fichero GMESH_LoadGLB */

/* máscara de atributos: bit presente => entra al layout en orden canónico */
enum { GMESH_P3 = 1u<<0, GMESH_N3 = 1u<<1, GMESH_UV2 = 1u<<2,
       GMESH_T4  = 1u<<3, GMESH_C4  = 1u<<4 };

typedef struct { uint32_t idx, gen; } GMESH_MeshId;
#define GMESH_ID_NULO ((GMESH_MeshId){0u, 0u})

typedef enum {
    GMESH_OK = 0,
    GMESH_ERR_ARGS,
    GMESH_ERR_LLENO,
    GMESH_ERR_FORMATO,
    GMESH_ERR_GENERACION,
    GMESH_ERR_INDICES,
    GMESH_ERR_TECHO,
    GMESH_ERR_GLB_MAGIC,
    GMESH_ERR_GLB_JSON,
    GMESH_ERR_GLB_CHUNK,
    GMESH_ERR_GLB_ACCESOR,
    GMESH_ERR_GLB_SIN_POS,
    GMESH_ERR_IO
} GMESH_Result;

typedef enum { GMESH_IDX16 = 0, GMESH_IDX32 = 1 } GMESH_IndexType;

typedef struct {
    uint32_t    attrs;       /* máscara GMESH_P3..; GMESH_P3 obligatorio */
    uint32_t    vertexCount;
    const void* vertices;    /* interleaved, stride GMESH_Stride(attrs) */
    GMESH_IndexType indexType;
    uint32_t    indexCount;  /* múltiplo de 3 */
    const void* indices;
} GMESH_Desc;

const char* GMESH_ResultStr(GMESH_Result r);

GMESH_Result GMESH_Create(const GMESH_Desc* d, GMESH_MeshId* out);
GMESH_Result GMESH_Destroy(GMESH_MeshId id);

/* formato: funciones puras (I1) */
int      GMESH_Stride(uint32_t attrs);
void     GMESH_Offsets(uint32_t attrs, uint32_t off[5]);
int      GMESH_AttrPresent(uint32_t attrs, uint32_t bit);

/* LODs (I5): nivel 0..2; enlaces acíclicos; dists[2] crecientes */
GMESH_Result GMESH_SetLOD(GMESH_MeshId m, int nivel, GMESH_MeshId lod);
GMESH_Result GMESH_SetLODDists(GMESH_MeshId m, const float dists[2]);
int          GMESH_SelectLOD(GMESH_MeshId m, float distancia);
GMESH_Result GMESH_LODOf(GMESH_MeshId m, int nivel, GMESH_MeshId* out);

/* consultas (validan handle + generación) */
GMESH_Result GMESH_VertexCount(GMESH_MeshId m, uint32_t* out);
GMESH_Result GMESH_IndexCount(GMESH_MeshId m, uint32_t* out);
GMESH_Result GMESH_Format(GMESH_MeshId m, uint32_t* attrs, GMESH_IndexType* t);
GMESH_Result GMESH_Bounds(GMESH_MeshId m, float minv[3], float maxv[3]);
GMESH_Result GMESH_Vertices(GMESH_MeshId m, const void** out, uint32_t* stride);
GMESH_Result GMESH_Indices(GMESH_MeshId m, const void** out);
GMESH_Result GMESH_Alive(GMESH_MeshId m);

/* carga glb (I7): POSITION obligatorio; NORMAL/TEXCOORD_0/TANGENT/COLOR_0
 * opcionales (float32); índices ushort/uint/ubyte; ≤ GMESH_GLB_MAX meshes */
GMESH_Result GMESH_LoadGLBMem(const void* datos, size_t n,
                              GMESH_MeshId outs[GMESH_GLB_MAX], int* cargados);
GMESH_Result GMESH_LoadGLB(const char* ruta,
                           GMESH_MeshId outs[GMESH_GLB_MAX], int* cargados);

/* ciclo de vida del módulo (recupera pools) */
void GMESH_Init(void);
void GMESH_Shutdown(void);

#endif /* GMESH_H */
