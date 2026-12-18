# gbatch — DISEÑO (puerta 2, ANTES de código)

Ficha de creación del catálogo §6.10 (F1 #5): **batching por material,
frustum culling, orden estable**. Techo que entra en esta unidad:
**instancing** (lote con mesh común = 1 draw instanciado).

## 1. Qué es y qué NO hace

gbatch es el **asignador de lotes** del render forward de ProtoLab:
recibe drawables candidatos por frame, los culla contra un frustum de 6
planos, los ordena por (material, textura) con orden estable
determinista y emite lotes que minimizan cambios de estado. NO toca la
GPU, no lleva matrices por instancia (la transformación la materializa
el consumidor desde la posición del drawable), no ordena transparentes
por profundidad (decisión del consumidor) y no hace PVS ni occlusion.

## 2. API pública completa (gbatch.h v0.1.0)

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
transparent-sort, no hace PVS/occlusion, no gestiona memoria de mesh ni
de material (ids opacos), single-hilo.
