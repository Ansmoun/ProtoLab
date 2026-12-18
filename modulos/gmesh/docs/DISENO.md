# gmesh — DISEÑO (unidad F1 #4, catálogo §6.10)

## Alcance

Contenedor de mallas de la casa: formatos de vértice declarativos, index
buffers 16/32 bits, 3 LODs por mesh con selección por distancia, y carga
glb (glTF 2.0 binario). Núcleo C99 SIN raylib, sin malloc por operación,
determinista. representa3d lo apunta, no lo resuelve (roadmap:90): la
subida a GPU y el cache de draw son de otra unidad.

## API (gmesh.h)

```c
#define GMESH_MAX_MESHES 256
#define GMESH_MAX_VERTS  65536
#define GMESH_MAX_IDX    196608   /* 3x vértices, techo honesto */
#define GMESH_MAX_LODS   3

/* máscara de atributos (bit i => presente) */
enum { GMESH_P3=1<<0, GMESH_N3=1<<1, GMESH_UV2=1<<2,
       GMESH_T4=1<<3, GMESH_C4=1<<4 };
/* orden canónico de escritura: P, N, UV, T, C — offsets derivados */

typedef struct { uint32_t idx, gen; } GMESH_MeshId;
#define GMESH_ID_NULO ((GMESH_MeshId){0,0})

typedef enum {
    GMESH_OK=0, GMESH_ERR_ARGS, GMESH_ERR_LLENO, GMESH_ERR_FORMATO,
    GMESH_ERR_GENERACION, GMESH_ERR_INDICES, GMESH_ERR_TECHO,
    GMESH_ERR_GLB_MAGIC, GMESH_ERR_GLB_JSON, GMESH_ERR_GLB_CHUNK,
    GMESH_ERR_GLB_ACCESOR, GMESH_ERR_GLB_SIN_POS
} GMESH_Result;

typedef enum { GMESH_IDX16=0, GMESH_IDX32=1 } GMESH_IndexType;

typedef struct {
    uint32_t attrs;             /* máscara GMESH_P3.. */
    uint32_t vertexCount;
    const void* vertices;       /* interleaved, stride GMESH_Stride(attrs) */
    GMESH_IndexType indexType;
    uint32_t indexCount;        /* múltiplo de 3 para triángulos */
    const void* indices;
} GMESH_Desc;

GMESH_Result GMESH_Create(const GMESH_Desc* d, GMESH_MeshId* out);
GMESH_Result GMESH_Destroy(GMESH_MeshId id);

/* formato: funciones puras (D27) */
int      GMESH_Stride(uint32_t attrs);
void     GMESH_Offsets(uint32_t attrs, uint32_t off[5]);
int      GMESH_AttrPresent(uint32_t attrs, uint32_t bit);

/* LODs */
GMESH_Result GMESH_SetLOD(GMESH_MeshId m, int nivel /*0..2*/, GMESH_MeshId lod);
GMESH_Result GMESH_SetLODDists(GMESH_MeshId m, const float dists[2]); /* lod0<lod1<lod2 */
int          GMESH_SelectLOD(GMESH_MeshId m, float distancia); /* -1 = sin LODs */

/* consultas (validan handle+generación) */
GMESH_Result GMESH_VertexCount(GMESH_MeshId m, uint32_t* out);
GMESH_Result GMESH_IndexCount(GMESH_MeshId m, uint32_t* out);
GMESH_Result GMESH_Format(GMESH_MeshId m, uint32_t* attrs, GMESH_IndexType* t);
GMESH_Result GMESH_Bounds(GMESH_MeshId m, float min[3], float max[3]);
GMESH_Result GMESH_Vertices(GMESH_MeshId m, const void** out, uint32_t* stride);
GMESH_Result GMESH_Indices(GMESH_MeshId m, const void** out);

/* carga glb (glTF 2.0 binario) */
GMESH_Result GMESH_LoadGLBMem(const void* datos, size_t n,
                              GMESH_MeshId outs[8], int* cargados);
GMESH_Result GMESH_LoadGLB(const char* ruta, GMESH_MeshId outs[8], int* cargados);
```

## Invariantes (I1-I8)

- **I1** Formato es ley: stride/offsets SOLO por `GMESH_Stride/Offsets`;
  dos máscaras iguales producen layout idéntico bit a bit.
- **I2** Handles con generación (B1): idx≠0 siempre en handle vivo; tras
  Destroy, el mismo {idx, gen} devuelve GMESH_ERR_GENERACION; reuso del
  slot incrementa gen (nunca aliasing silencioso).
- **I3** Techo honesto: IDX16 exige vertexCount ≤ 65536; todo exceso es
  GMESH_ERR_TECHO antes de copiar; indexCount múltiplo de 3; índices
  dentro de [0, vertexCount) — validados EN Create, nunca después.
- **I4** Cero malloc por operación: pools fijos (MAX_MESHES, MAX_VERTS,
  MAX_IDX); Create copia datos al pool o devuelve GMESH_ERR_LLENO.
- **I5** LODs: nivel 0..2, enlaces acíclicos (un mesh no puede ser su
  propio LOD, directa ni transitivamente); SelectLOD determinista:
  distancia < dists[0] → 0, < dists[1] → 1, si no → 2; sin LODs → 0.
  Empate exacto con el umbral sube de LOD (d >= t sube).
- **I6** Bounds exactos: min/max por componente sobre los P3 copiados;
  mesh sin P3 → GMESH_ERR_FORMATO (consulta honesta).
- **I7** glb: magic "glTF" + versión 2 + longitud coherente; chunk JSON
  0x4E4F534A seguido de BIN 0x004E4942; POSITION obligatorio (VEC3
  float32), NORMAL/TEXCOORD_0/indices opcionales; primitiva sin POSITION
  → GMESH_ERR_GLB_SIN_POS; carga ≤ 8 meshes; BIN fuera de rango en un
  accessor → GMESH_ERR_GLB_ACCESOR (nunca lectura fuera).
- **I8** Determinismo: nada de reloj ni azar en el núcleo; dos cargas del
  mismo glb producen bytes idénticos en el pool.

## Presupuestos (GT_Budget, límites duros; holgura ASan ×10)

| operación | límite |
|---|---|
| Create 4096 vértices P3+N3+UV2 + índices | ≤ 0.10 ms |
| SelectLOD 1 llamada (con handle) | ≤ 0.0005 ms |
| Bounds 4096 vértices | ≤ 0.05 ms (bajo sanitizadores SOLO reporte: el bucle de floats satura ~100x con varianza del backend, precedente gsprite) |
| LoadGLBMem fixture (~600 vértices, 3 primitivas) | ≤ 1.0 ms |

## Verificación (puerta 4, planeada)

- Oráculo gtest `tests/test_gmesh_f0.c`: formato (I1), handles/generación
  (I2), techos e índices (I3), llenado (I4), LODs acíclicos y selección
  (I5), bounds (I6), glb (I7) con fixture GLB construido en memoria por el
  propio test, determinismo (I8) doble carga memcmp.
- Fuzz GT_Fuzz 20k ops LCG con modelo espejo: crea/destroys, LODs,
  selecciones; invariantes por iteración.
- Golden de traza SIN timings + FNV; 3 corridas idénticas e idéntico bajo
  ASan/UBSan.
- Demo headless (fases EXIT 0) en unidad posterior si procede.
