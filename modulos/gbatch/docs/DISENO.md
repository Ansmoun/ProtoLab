# gbatch — DISEÑO (puerta 2, ANTES de código)

Ficha de creación del catálogo §6.10 (F1 #5): **batching por material,
frustum culling, orden estable**. Techo que entra en esta unidad:
**instancing** (lote con mesh común = 1 draw instanciado).

## 1. Qué es y qué NO hace

gbatch es el **asignador de lotes** del render forward de ProtoLab:
recibe drawables candidatos por frame, los culla contra un frustum de 6
planos, los ordena por (material, textura) con orden estable
determinista y emite lotes que minimizan cambios de estado. `GBA_Build`
hace solo frustum; `GBA_BuildOccluded` añade oclusion CPU conservadora
con depth inyectado. NO toca la GPU, no lleva matrices por instancia (la
transformación la materializa el consumidor desde la posición del
drawable), no ordena transparentes por profundidad (decisión del
consumidor) y no hace PVS.

## 2. API pública completa (gbatch.h v0.2.0)

```c
#define GBATCH_VERSION "gbatch v0.1.0"
#define GBA_MAX_DRAWABLES 16384   /* techo fijo, estilo Quake (T3) */
#define GBA_MAX_BATCHES   512
#define GBA_PLANES        6       /* contrato camera::RLC_Frustum */

typedef enum GBAResult {
    GBA_OK = 0,
    GBA_ERR_ARG   = -1,   /* argumento inválido (validación honesta) */
    GBA_ERR_FULL  = -2,   /* tabla de drawables o de lotes llena */
    GBA_ERR_STATE = -3    /* Build sin BeginFrame del frame */
} GBAResult;

typedef struct GBADrawable {
    float    x, y, z;     /* centro de la esfera envolvente */
    float    radius;      /* radio >= 0 (NaN/inf/negativo = ARG) */
    uint32_t material;    /* 0..0xFFFF: clave de batching primaria */
    uint32_t texture;     /* 0..0xFFFF: clave de batching secundaria */
    uint32_t mesh;        /* id opaco (handle de gmesh cuando exista) */
    uint32_t flags;       /* reservado; debe ser 0 en v0.1 */
} GBADrawable;

typedef struct GBABatch {
    uint32_t material, texture;
    uint32_t first;       /* índice en el orden final (GBA_Order) */
    uint32_t count;       /* drawables del lote (>= 1) */
    uint32_t mesh;        /* mesh común si instanced != 0 */
    uint8_t  instanced;   /* 1: lote de UN mesh (1 draw instanciado) */
} GBABatch;

typedef struct GBAStats {   /* POR FRAME: BeginFrame las reinicia (T7) */
    uint32_t added, visible, culled, batches, instancedBatches, drawCalls;
} GBAStats;

int  GBA_Init(void);                    /* 0 ok; deja un frame abierto */
void GBA_Shutdown(void);
int  GBA_BeginFrame(void);              /* reset total del frame (T7) */
int  GBA_Add(const GBADrawable *d);     /* índice 0..MAX-1; -1 ARG/FULL */
int  GBA_Count(void);
int  GBA_Build(const float planes[GBA_PLANES][4]); /* cull+sort+lotes */
int  GBA_BatchCount(void);
int  GBA_GetBatch(int i, GBABatch *out);/* 0 ok; -1 ARG si i/out malos */
const uint32_t *GBA_Order(void);   /* orden final: ids de drawable */
const GBAStats *GBA_Stats(void);
const char *GBA_GetError(void);
```

## 3. Estructuras de datos y máquina de estados

Estado estático único (cero malloc tras Init): tabla `draw[GBA_MAX_DRAWABLES]`,
dos buffers de índices `orderA/orderB` (radix, 2 pasadas), contadores de
counting sort `uint32 bin[65536]` (256 KB estáticos), lotes
`GBABatch batches[GBA_MAX_BATCHES]`, stats del frame y un buffer de error.

Máquina de estados: `APAGADO → Init → FRAME_ABIERTO → (Add*) → Build →
FRAME_CONSTRUIDO → BeginFrame → FRAME_ABIERTO …`. `Build` sin
`BeginFrame` previo tras `Init/Shutdown` = `GBA_ERR_STATE` (contrato por
frame de T7). `Add` tras `Build` sin nuevo `BeginFrame` = `GBA_ERR_STATE`
(el frame quedó sellado: construir dos veces con la misma entrada debe
ser idempotente, no acumulativo).

## 4. Culling (contrato camera)

6 planos `p = [a,b,c,d]` con `|n| = 1` (los produce
`camera::RLC_Frustum`). Test por drawable: para cada plano en orden 0..5,
`dist = a*x + b*y + c*z + d`; si `dist < -radius` el drawable está
FUERA y se culla (se deja de testear: primer plano que excluye decide).
`dist >= -radius` sobrevive (dentro o interseca: ambos se dibujan;
gbatch NO distingue dentro/interseca — solo culled/sobrevive, semántica
reducida honesta de la 3-estados de `RLC_FrustumSphere`).
Planos con `|n| != 1`: validación con epsilon 1e-3 → `GBA_ERR_ARG`
(contrato del frustum de camera: |n|=1 exacto por diseño).

## 5. Clave de orden y sort (contrato bgfx B2)

`key48 = material<<32 | texture<<16 | seq`, con `seq` = índice de
inserción (0..MAX-1, nunca se desborda a 16 bits porque MAX = 16384 <
65536). `Add` valida `material <= 0xFFFF` y `texture <= 0xFFFF`
(GBA_ERR_ARG). LSD radix estable en DOS pasadas sobre los digitos de 16
bits de (texture, material) — la tercera pasada sería sobre `seq`, que ya
está ordenada por construcción. Counting sort con bins estáticos de
65536. Resultado: salida ordenada por (material, texture) y, a igualdad,
en orden de inserción. Estable y determinista byte a byte.

## 6. Lotes e instancing

Recorriendo el orden final, un lote nuevo abre cuando cambia
`(material, texture)` o se llena `GBA_MAX_BATCHES` (lo que sobra se
emite como lotes completos; NUNCA se descarta drawable silenciosamente:
si un drawable no cabe en ningún lote, Build devuelve GBA_ERR_FULL y el
estado del frame queda sin lotes — error como valores, §4.2.7).
Un lote es `instanced=1` si TODOS sus drawables comparten `mesh`
(entonces 1 draw call conceptual con count instancias); si no, el lote
consume `count` draw calls. `drawCalls = suma (instanced ? 1 : count)`.

## 7. Códigos de error y límites

`GBA_ERR_ARG`: puntero NULL, radius NaN/inf/negativo, material/textura >
0xFFFF, flags != 0, planos no unitarios. `GBA_ERR_FULL`: tabla de
drawables llena o drawable sin lote posible. `GBA_ERR_STATE`: Build sin
BeginFrame / Add tras Build. Límites: 16384 drawables, 512 lotes por
frame; mesh es opaco de 32 bits sin validación (el dueño es gmesh).

## 8. Determinismo (§4.2)

Función pura de (secuencia de Add, planos): sin reloj, sin hashes de
memoria, sin punteros en la salida (solo ids). El sort es de enteros.
El culling es float puro IEEE con el mismo orden de evaluación siempre.
Goldens byte a byte sobre (orden final + lotes); las stats de depuración
quedan FUERA del golden (lección H2 del apagón).

## 9. Presupuesto (§5, puerta 5)

`GBA_Build` completo con 10 000 drawables candidatos (culling + 2
pasadas radix + emisión de lotes) **≤ 1.00 ms**, medido con método de la
casa (ticks en bucle cerrado, mínimo 1000 muestras, gcc -O2, mínimo de
tandas) y limitado duro con GT_Budget en el oráculo. `GBA_BeginFrame`
(16384 slots) ≤ 0.05 ms.

## 10. Verificación (puerta 4)

Oráculo gtest con checks exactos: culling contra oráculo geométrico
independiente (puntos definidos a mano dentro/fuera/interseca), orden
estable (intercalado de materiales/texturas), lotes correctos,
instancing con 10k del mismo mesh, errores de validación, idempotencia
(Build ×2 idéntico), gemelas A/B byte a byte y golden binaria del estado
(orden+lotes). Fuzz GT_Fuzz ≥ 12k iteraciones con modelo espejo del
orden (counting sort de referencia en el test) e invariantes por
iteración. ASan+UBSan limpio.

## 11. Qué NO hace (límites honestos)

No renderiza, no lleva transformaciones por instancia, no hace
transparent-sort, no hace PVS, no gestiona memoria de mesh ni de material
(ids opacos), single-hilo. La oclusion de U-9 es opcional y solo existe en
`GBA_BuildOccluded`.

## 12. U-9 — OCLUSION CPU CONSERVADORA (gbatch v0.2.0)

### 12.1 Contrato público nuevo

```c
#define GBATCH_VERSION "gbatch v0.2.0"
#define GBA_OCC_MAX_GRID 64

typedef struct GBAOcclusion {
    const float *depth;       /* depth normalizado [0,1], fila mayor primero */
    uint32_t width, height;   /* 1..1024 cada uno */
    float viewProj[16];       /* matriz row-major: clip = M * [x,y,z,1] */
    uint32_t frame;           /* secuencia explícita, empieza en 1 */
} GBAOcclusion;

int GBA_BuildOccluded(const float planes[GBA_PLANES][4],
                      const GBAOcclusion *occ);
```

`GBA_BuildOccluded(planes, NULL)` equivale a `GBA_Build(planes)`. El depth
es prestado solo durante la llamada; no se conserva el puntero. La matriz
es row-major: `clipX = m[0]*x + m[1]*y + m[2]*z + m[3]`, y análogamente
para Y, Z y W con los grupos de 4. `ndc = clip / clipW`;
`depth = 0.5 * ndcZ + 0.5`; pantalla:
`x = (0.5*ndcX + 0.5)*(width-1)` y
`y = (1 - (0.5*ndcY + 0.5))*(height-1)` (origen superior izquierdo).
El depth de entrada es finito, está en [0,1] y 1 significa lejano.

### 12.2 Algoritmo conservativo

1. Frustum primero, con la regla ya firmada. Solo los sobrevivientes se
   proyectan; los descartados por frustum reinician su racha de oclusion.
2. Para cada drawable se evalúa el intervalo clip de los 8 vértices de la
   caja que contiene su esfera (centro ± radius por eje), con aritmética de
   intervalos sobre `clip / clipW`. Si el menor `clipW` es `<= 0`, el
   drawable NO se ocluye. Si el bbox conservativo proyectado no intersecta
   el viewport, tampoco. `zNear` es la menor depth del intervalo; el bbox de
   pantalla queda limitado al viewport.
3. El depth inyectado se reduce una vez por llamada a un grid CPU de
   `min(64,width) × min(64,height)` celdas con MAX-pooling: cada celda
   guarda la depth más lejana de sus píxeles. MAX es deliberado: si incluso
   la depth más lejana de una celda está delante de `zNear`, todos sus
   píxeles están delante y la celda puede descartarse sin falsos negativos.
4. Si TODAS las celdas que intersectan el bbox cumplen
   `cellMax < zNear - 1e-6`, `occludedNow = 1`; en cualquier otro caso,
   0. No se muestrean píxeles ni se infiere visibilidad.

### 12.3 Anti-flicker y determinismo

La historia es por id de drawable y se conserva entre `BeginFrame`;
`Init/Shutdown` la borra. `occNow` solo se aplica cuando el drawable lleva
DOS frames consecutivos con oclusion: `streak >= 2`. Si los frames no son
consecutivos, la racha arranca en 1; si el drawable sale por frustum, la
racha se reinicia. Al desaparecer la oclusion vuelve en el mismo frame.
`GBAOcclusion.frame` es explícito: empieza en 1, no puede retroceder y dos
llamadas con el mismo frame reusar la decisión (Build idempotente). Mismo
frame exige mismos drawables, planos y depth; el reloj de pared nunca entra.

### 12.4 Stats y errores

`GBAStats` añade `frustumCulled` y `occluded`. `visible` es el número final
de draw; `culled = frustumCulled + occluded`; `added = visible + culled`.
En `GBA_Build`, `frustumCulled = culled` y `occluded = 0`, de modo que la
salida y las goldens de U-3 no cambian. `GBA_ERR_ARG` cubre occ/depth/
matriz/frame inválidos; retroceder la secuencia de frames da
`GBA_ERR_STATE`. Los errores y límites de U-3 se mantienen.

### 12.5 Límites y presupuesto

Depth máximo 1024×1024, grid máximo 64×64, pool estático, cero malloc en
frame, single-hilo. No hay HZB GPU, queries, PVS ni lectura de depth GPU.
Presupuesto U-9: `GBA_BuildOccluded` con 10 000 drawables y depth 640×360
≤ 1.00 ms nativo gcc -O2 (misma franja §5 de gbatch+culling), mínimo de
1000 muestras y límite duro `GT_Budget`; bajo ASan se documenta la relajación
×4 ya usado por la casa. La medición real se cita en README y
`tests/ultima_corrida.log` antes de cerrar la unidad.

### 12.6 Verificación obligatoria

Tests exactos de proyección/bbox/grid, dos frames anti-flicker, recuperación
inmediata, idempotencia por frame, stats y errores; fuzz determinista de
12 000 frames con modelo independiente; golden binaria nueva para el frame
ocluido; ASan+UBSan limpio; demo autónoma con `captura_occlusion.png` y
oráculo de píxeles. Las goldens y la demo de U-3 se re-verifican sin cambios.
