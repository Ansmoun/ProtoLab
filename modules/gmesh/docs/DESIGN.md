# gmesh — DISEÑO (puerta 2, ficha de creación del catálogo §6.10)

Sistema de mallas: formatos de vértice declarativos, index buffers y 3
LODs por malla, con carga `.glb` (glTF 2.0 binario) para el pipeline de
ganim. C99 puro; la geometría usa pools estáticos y los metadatos de
materiales/texturas tienen ownership explícito de gmesh. Fuente de
verdad de la puerta 4: todo lo de aquí se prueba con números exactos o
se marca NO-objetivo. Referencias: `docs/REFERENCES.md`.

## Modelo

- **Almacén estático compartido**: 3 pools fijos en estáticos
  (tabla de mallas, pool de vértices, pool de índices u16). Cada LOD
  sellado ocupa un SLICE `[first, count)` contiguo de cada pool. Los
  slices se asignan bump-style en orden de creación: el orden de
  asignación es determinista y la memoria del frame es solo lectura
  de punteros (id Tech: el parseo ocurre en la carga, no en frame).
- **Formato de vértice declarativo (Filament)**: campo de bits
  `GME_VF_POS | GME_VF_NORMAL | GME_VF_UV | GME_VF_TANGENT |
  GME_VF_COLOR`. POS es obligatorio (rechazo con `GME_ERR_FMT` si
  falta). Stride exacto y documentado:

  | Atributo | Bits | Bytes |
  |---|---|---|
  | POS      | siempre | 12 (3×f32) |
  | NORMAL   | 1<<1 | 12 (3×f32) |
  | UV       | 1<<2 | 8 (2×f32) |
  | TANGENT  | 1<<3 | 16 (4×f32) |
  | COLOR    | 1<<4 | 4 (4×u8)  |

  `GME_Stride(fmt)` es la función pura que el oráculo verifica contra
  la tabla exacta (pos+normal+uv = 32 bytes, etc.).
- **Index buffer u16 POR DISEÑO** (lección OMEGA: índices normalizados
  a u16): 65536 vértices por LOD es el techo declarado; el GLB loader
  convierte u32→u16 con validación (valor > 65535 = `GME_ERR_RANGE`),
  acepta u16 nativo.
- **LODs**: cada malla tiene hasta 3 LODs (0 = máxima calidad). Cada
  uno se construye independiente con su propio formato y se SELLA con
  `GME_LODEnd` (sellado = inmutable: escribir en un LOD sellado es
  `GME_ERR_LOCKED`). `GME_SelectLOD(mesh, screenError)` elige el LOD
  de mayor detalle cuyo umbral de error de pantalla declarado
  (`GME_LODEnd` fija el umbral con el argumento `errPx`) sea
  `>= screenError`; si ningún umbral alcanza, el LOD más burdo. Función
  PURA del estado — el oráculo la verifica exacta.
- **CONTRATO DE IDS**: `GME_MeshCreate` devuelve el índice del hueco;
  `GME_MeshDestroy` lo marca muerto y su slice de TABLA se reutiliza;
  los slices de vértices/índices NO se compactan (hueco documentado
  hasta `GME_Init` — honesto, O(1), sin malloc). Un id muerto es
  rechazado por todas las operaciones (`GME_ERR_ARG`).
- **Builder con estado por (malla, LOD) y UNO ABIERTO A LA VEZ en el
  módulo**: `GME_LODBegin` reserva el techo declarado (`maxVerts`,
  `maxIndices`) contra los pools bump-style; si los pools no alcanzan,
  `GME_ERR_FULL` ANTES de escribir nada (validación honesta, jamás
  estado a medias). Como la reserva es bump-style, abrir un segundo
  builder con uno abierto invalidaría el reclaim del slice al sellar:
  `GME_LODBegin`/`GME_LoadGLB` devuelven `GME_ERR_LOCKED` si ya hay un
  builder abierto. `GME_LODEnd` reduce el slice al tamaño real (reclaim
  exacto: `cursor = first + real`) y lo sella. Contrato adicional de
  sellado: `vertCount >= 1`, `indexCount >= 3` e `indexCount % 3 == 0`
  (triángulos) — si no, `GME_ERR_FMT` y el builder permanece abierto
  (el llamador puede corregir o liberar con un LODEnd válido).
- **Semántica de `vertFirst`**: es el OFFSET EN BYTES del slice dentro
  del pool de vértices (`GME_VertexPtr == pool + vertFirst`); el
  presupuesto de CANTIDAD de vértices (65536 totales) lo lleva un
  cursor de conteo aparte — el pool tiene 65536 × 52 B (stride máximo).
- **LODs cargados con `GME_LoadGLB`**: se sellan con `errPx = 0`
  (umbral neutro; la política de selección por error es del LOD
  construido a mano — documentado, SelectLOD sigue siendo pura). La
  carga es ATÓMICA: pasada 1 valida TODO el GLB (accessors, bounds,
  `totVerts`/`totIdx` con `totIdx % 3 == 0`, índices u32 ≤ 65535)
  ANTES de abrir el builder; si la pasada 2 falla igualmente, se
  aborta el builder, se reclama el pool y el LOD queda VACÍO —
  jamás estado a medias visible.
- **Validación honesta**: `GME_Index` rechaza índices >= vértices ya
  escritos en ese LOD (`GME_ERR_RANGE`); `GME_Vertex` exige LOD
  abierto y fmt declarado; cero escrituras fuera de slice posible.

## Materiales y texturas (extensión Fase 2)

- Los pools de vértices/índices siguen siendo estáticos. Los rangos de
  primitivas, los materiales deduplicados y las imágenes RGBA decodificadas
  se reservan durante `GME_LoadGLB` y se liberan en `GME_MeshDestroy`,
  recarga del LOD o `GME_Shutdown`.
- `GME_MaterialRange.index_start` es relativo a `GME_IndexPtr(mesh, lod)`;
  `GME_GetMaterialTexture` resuelve el `material_id` a un índice de textura.
- stb_image v2.34 se incluye una sola vez en `gmesh_core.c` con
  `STBI_NO_STDIO` y `STBI_FAILURE_USERMSG`; solo se decodifican imágenes
  embebidas referenciadas por `baseColorTexture`. URI externas o errores de
  decodificación dejan `texture_id = -1` y fallback de color.
- La API usa los IDs enteros y LOD explícitos de gmesh; no expone la estructura
  interna `GME_Mesh`.

## API pública (contrato — src/gmesh.h)

```c
int  GME_Init(void);              /* 0 ok; RESET total incl. builder */
void GME_Shutdown(void);
int  GME_MeshCreate(const char* nombre);     /* id 0..MAX-1, -1 lleno/arg */
int  GME_MeshDestroy(int mesh);              /* 0; id reutilizable */
int  GME_MeshCount(void);                    /* vivas */
const char* GME_MeshName(int mesh);          /* NULL si id malo */
int  GME_MeshLods(int mesh);                 /* LODs sellados */

int  GME_LODBegin(int mesh, int lod, uint32_t fmt,
                  uint32_t maxVerts, uint32_t maxIndices);
int  GME_Vertex(int mesh, int lod, const GME_VertexData* v);
int  GME_Index(int mesh, int lod, uint16_t i);
int  GME_Tri(int mesh, int lod, uint16_t a, uint16_t b, uint16_t c);
int  GME_LODEnd(int mesh, int lod, float errPx);   /* sella */

uint32_t GME_Stride(uint32_t fmt);           /* bytes; 0 si fmt malo */
const GMELodInfo* GME_GetLODInfo(int mesh, int lod); /* NULL si malo */
const void*     GME_VertexPtr(int mesh, int lod);  /* slice base */
const uint16_t* GME_IndexPtr(int mesh, int lod);

int  GME_SelectLOD(int mesh, float screenErrorPx); /* LOD elegido, -1 malo */

int  GME_LoadGLB(int mesh, int lod, const void* data, size_t n);
         /* parse glTF 2.0 binario: primitive 0..k RE-BASADOS y
            concatenados (lección OMEGA), attrs POSITION requerido +
            NORMAL/TEXCOORD_0 opcionales, índices u32/u16 → u16;
            chunk JSON con longitud CON padding; valida TODO antes
            de escribir */

int GME_GetMaterialRangeCount(int mesh, int lod);
const GME_MaterialRange* GME_GetMaterialRanges(int mesh, int lod);
int GME_GetMaterialCount(int mesh, int lod);
int GME_GetMaterialTexture(int mesh, int lod, int material_id);
int GME_GetTextureCount(int mesh, int lod);
const GME_Texture* GME_GetTexture(int mesh, int lod, int idx);

const GMEStats* GME_GetStats(void);
const char* GME_GetError(void);
```

`GME_VertexData` es un struct plano (pos[3], nrm[3], uv[2], tan[4],
color[4]) — el núcleo copia SOLO los campos presentes en el fmt al
stride correcto. `GMELodInfo` expone `fmt, vertFirst, vertCount,
indexFirst, indexCount, stride, errPx, sealed`.

| Operación | Éxito | Fracasos |
|---|---|---|
| `MeshCreate` | índice | -1 (lleno 32, nombre NULL) |
| `LODBegin` | 0 | ARG/FULL (techo no cabe en pool)/LOCKED (ya sellado con datos) |
| `Vertex/Index/Tri` | 0 | ARG/LOCKED/RANGE |
| `LODEnd` | 0 | ARG/LOCKED |
| `LoadGLB` | 0 | ARG/FMT/RANGE/FULL |
| `SelectLOD` | 0..2 | -1 id malo |

Códigos: `GME_OK 0, GME_ERR_ARG -1, GME_ERR_FULL -2, GME_ERR_LOCKED -3,
GME_ERR_RANGE -4, GME_ERR_FMT -5, GME_ERR_SIZE -6`. `GME_GetError`
devuelve la cadena del último error (estado del contexto, jamás exit()).

## Estructuras y límites (geometría sin malloc tras Init)

| Límite | Valor | Justificación |
|---|---|---|
| `GME_MAX_MESHES` | 32 | catálogo; techo de escena F1 |
| `GME_MAX_LODS` | 3 | ficha §6.10 |
| `GME_MAX_VERTICES` | 65536 | índice u16 (diseño) |
| `GME_MAX_INDICES` | 131072 | 2× vértices (triangulado denso) |
| `GME_MAX_NAME` | 32 | nombre corto con copia fija |

Memoria total: tabla ~32×3×(info+builder) + 65536×~44 bytes + 131072×2
bytes ≈ 3.5 MB en estáticos para geometría — presupuesto declarado. Los
metadatos de materiales y las texturas RGBA son la excepción dinámica
documentada en la sección anterior.

## Determinismo (contrato de la casa)

- Orden de asignación por índice de hueco y cursor de pool: dos
  secuencias idénticas de llamadas → bytes idénticos (golden binaria).
- Sin reloj, sin RNG, sin floats en decisiones estructurales (solo
  comparación `errPx >= umbral` pura).
- Carga GLB = función pura de los bytes de entrada.

## Presupuesto (medido con GT_Budget, límite duro en el oráculo)

- Construcción de 1 malla de 1024 verts + 2046 índices
  (Begin+Vertex×N+Index×N+End) ≤ 0.50 ms.
- `GME_SelectLOD` ≤ 0.0005 ms.
- `GME_LoadGLB` de malla sintética de 512 verts (primitives múltiples
  re-basados) ≤ 1.00 ms.
- Números con fecha en ../../../test/gmesh/last_run.log y README; holgura ASan
  documentada al medir (patrón de la casa).

## Verificación (puerta 4)

- Oráculo gtest `../../../test/gmesh/test_gmesh.c`: tabla de stride exacta, builder
  completo (begin/vertex/index/tri/end), sellado e inmutabilidad,
  errores como valores, agotamiento de pools, contrato de destroy,
  RESET del builder tras Init (regresión de la lección OMEGA),
  SelectLOD exacto con tabla fija, LoadGLB de GLB SINTÉTICO construido
  dentro del propio test (lección OMEGA: GLB sintéticos en el test) con
  re-basado de primitives y normalización u32→u16 verificada con
  números exactos.
- Golden byte a byte `../../../test/gmesh/golden/mesh_v1.bin`: dump del estado
  serializado (tabla + slices de una escena fija de 2 mallas × LODs).
- Fuzz gtest ≥ 12k ops LCG con modelo espejo (tabla de mallas con
  counts/fmt/umbral por LOD + cursor de pools) e invariantes por
  iteración: stride==fórmula, slices monótonos y sin solaparse,
  índices < vertCount, SelectLOD monotónico decreciente en screenError,
  counters consistentes.
- ASan/UBSan limpio (make asan).
- Presupuestos GT_Budget.

## Demo (puerta 7)

Demo headless `../../../examples/gmesh/demo_gmesh.c` con fases `--auto` (el sandbox no
tiene raylib/X11: precedente ginput/gstream — la evidencia visual es el
oráculo in-demo + log commiteado). Fases: construir escena, validar
slices, SelectLOD, LoadGLB re-basado, RESET post-Init, presupuesto; ×2
corridas byte a byte (H2). `../../../test/gmesh/last_run.log` con la corrida
completa.

## Kit procedural code-first (extensión v0.2.0)

API pública adicional en `src/gmesh.h`:

```c
int GME_KitBox(const char *name, const float center[3],
               const float half[3], float bevel, float jitter,
               const uint8_t color[4], uint32_t seed);
int GME_KitOcta(const char *name, const float center[3], float radius,
                float jitter, const uint8_t color[4], uint32_t seed);
int GME_KitMerge(const char *name, const int *meshes, int n, float errPx);
```

- `GME_KitBox` crea una malla con LOD0 en `POS|NORMAL|COLOR`. Con
  `bevel == 0` genera 6 caras (24 vértices, 36 índices); con bisel > 0
  genera 6 caras principales + 12 biseles de arista + 8 esquinas
  (96 vértices, 132 índices). Cada cara tiene vértices y normal
  propios (flat shading) y color RGB multiplicado por un jitter
  determinista derivado de `seed` y del índice de cara; alpha intacto.
- `GME_KitOcta` genera los 8 triángulos de un octaedro con el mismo
  contrato de flat shading/color por cara (24 vértices, 24 índices).
- `GME_KitMerge` crea una malla nueva y fusiona los LOD0 sellados de
  `meshes[0..n-1]` en orden dado. Exige mismo `fmt`, valida TODO
  antes de crear el destino y re-basea los índices u16 por el número
  de vértices ya copiados. El resultado es determinista y no modifica
  las mallas fuente.
- El bisel se clamp a `0.45 * min(half)` y el jitter a `[0,0.5]`.
  Argumentos nulos, semiejes no positivos, radius no positivo o
  fuentes inválidas devuelven `GME_ERR_ARG`/`GME_ERR_FMT` sin estado
  parcial visible.

Verificación nueva: counts exactos, bounding box, índices re-basados,
colores deterministas por semilla, merge de 2 mallas, errores sin
estado parcial, golden de los slices y ASan/UBSan.

## Qué NO hace gmesh

- No toca la GPU ni dibuja: gbatch (F1 #5) y repr3d consumen los
  punteros de slice.
- No anima ni skinnea: ganim escribe en los pools vía su propio
  pipeline; gmesh solo almacena y valida.
- No carga desde disco ni rutas: entrada = bytes en memoria (gassets
  resuelve archivos).
- No comprime vértices ni cachea draws (techo de la ficha, después de
  las 8 puertas).
