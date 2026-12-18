# gshadows — DISEÑO (puerta 2, ficha de creación catálogo §6.10 #11)

Contrato verificable ANTES del código. Todo lo de aquí se prueba con
números en la puerta 4 o se marca NO-objetivo.

## Modelo

- **Una luz direccional y un depth map ortográfico**: hasta 1024×1024 texels,
  profundidad normalizada Q32 (0 = near, 0xFFFFFFFF = far). El mapa se
  inicializa con `memset` a `0xFF` en cada Build.
- **Casters**: hasta 256 triángulos en coordenadas de mundo. Cada Build
  proyecta los vértices a la base de la luz (`right`, `up`, `forward`) y
  rasteriza con barycentric por pixel. No hay edge incremental.
- **Recorte honesto**: un triángulo con algún vértice fuera de `[near,far]` se
  descarta completo y se cuenta en `clipped`; triángulos degenerados se
  cuentan en `degenerate`. El recorte X/Y se hace por bounding box contra el
  mapa, sin expansión de geometría.
- **Bias**: en unidades de profundidad normalizada. Una muestra está en
  sombra sólo si `depth > depthCaster` y `(depth-depthCaster) > bias`.
  Depth menor o igual al caster, o dentro del bias, es luz. Esto evita acne
  sin invertir la condición.
- **Consulta**: `GSH_Test(x,y,z)` proyecta el punto, elige el texel más
  cercano y devuelve 1 (luz), 0 (sombra) o -1 (fuera del frustum/mapa no
  construido). `GSH_DepthAt` y `GSH_Dump` exponen el depth map para demos y
  goldens.
- **Cascadas (techo F1)**: hasta 3 contextos independientes con su propio cfg,
  depth map, basis y stats. `GSH_SetCascadeCount` activa 1..3; las nuevas
  heredan cfg de la cascada 0 hasta reconfigurarse. `GSH_BuildAll` construye
  todas; `GSH_TestCascade`/`GSH_DepthAtCascade`/`GSH_DumpCascade` consultan
  por índice. La API single-map existente es el wrapper de la cascada 0.

## API pública (contrato — src/gshadows.h)

```c
#define GSH_MAX_MAP 1024
#define GSH_MAX_TRIANGLES 256

typedef struct GSHVec3 { float x, y, z; } GSHVec3;
typedef struct GSHTriangle { GSHVec3 v[3]; } GSHTriangle;

typedef struct GSHConfig {
    uint32_t size;
    GSHVec3 direction;
    float left, right, bottom, top, near, far, bias;
} GSHConfig;

typedef struct GSHStats {
    uint32_t trianglesRegistered;
    uint32_t trianglesBuilt;
    uint32_t clipped;
    uint32_t degenerate;
    uint32_t pixelsTested;
    uint32_t pixelsWritten;
    uint32_t builds;
} GSHStats;

enum {
    GSH_OK = 0,
    GSH_ERR_INVALID = -1,
    GSH_ERR_FULL = -2,
    GSH_ERR_STATE = -3
};

int GSH_Init(void);
void GSH_Shutdown(void);
int GSH_Config(const GSHConfig *cfg);
int GSH_SetTriangles(const GSHTriangle *triangles, uint32_t count);
int GSH_Build(void);
int GSH_Test(float x, float y, float z);
float GSH_DepthAt(uint32_t x, uint32_t y);
int GSH_Dump(char *buf, int cap);
const GSHStats *GSH_Stats(void);
int GSH_SetCascadeCount(uint32_t count);
int GSH_ConfigCascade(uint32_t index, const GSHConfig *cfg);
int GSH_BuildCascade(uint32_t index);
int GSH_BuildAll(void);
int GSH_TestCascade(uint32_t index, float x, float y, float z);
float GSH_DepthAtCascade(uint32_t index, uint32_t x, uint32_t y);
int GSH_DumpCascade(uint32_t index, char *buf, int cap);
const GSHStats *GSH_StatsCascade(uint32_t index);
```

Config default de `GSH_Init`: size=1024, direction=(0,0,1), bounds
[-1,1]×[-1,1], near=0, far=10, bias=0.001.

| Operación | Éxito | Fracaso documentado |
|---|---|---|
| `GSH_Config` | 0 | size fuera de 1..1024, dirección nula, bounds inválidos, near<0/near>=far o bias fuera de [0,1): `GSH_ERR_INVALID` |
| `GSH_SetTriangles` | 0 | NULL con count>0: `GSH_ERR_INVALID`; count>256: `GSH_ERR_FULL` |
| `GSH_Build` | 0 | módulo no init: `GSH_ERR_STATE` |
| `GSH_Test` | 1 luz / 0 sombra | fuera de frustum o antes de Build: -1 |
| `GSH_DepthAt`/`GSH_Dump` | depth/chars | coords inválidas o antes de Build: -1/0 |

## Proyecto y rasterizado

- `forward = normalize(direction)`; `right = normalize(cross(helper,forward))`
  con helper=(0,1,0) salvo dirección casi paralela, en cuyo caso helper=(1,0,0);
  `up = cross(forward,right)`.
- Proyección: `sx=(dot(v,right)-left)/(right-left)*(size-1)`, equivalente para
  `sy`; `depth=(dot(v,forward)-near)/(far-near)`.
- Rasterizado en coordenadas enteras de texel: barycentric con tolerancia
  `1e-6`, bounding box clamped al mapa y depth interpolado en float antes de
  cuantizar a Q32. El depth mínimo gana; empates no reescriben.
- Stats: `trianglesBuilt + clipped + degenerate = trianglesRegistered` después
  de cada Build; `pixelsWritten <= pixelsTested`.

## Determinismo y memoria

- Tablas estáticas: depth map de 1024² × u32 (4 MiB) y 256 triángulos.
- Cero malloc en Config/SetTriangles/Build/Test/Dump. Mismo input → mismo dump
  byte a byte; dos Builds consecutivas dan el mismo hash (H2 ×2).
- Sin reloj de muro, azar global, punteros serializados ni iteración por hash.

## Presupuesto (límite duro en el oráculo)

- Build de mapa 1024² con 8 triángulos pequeños ≤ 2.00 ms (roadmap §5,
  gcc -O2, 1000 muestras; holgura ASan documentada).
- 4096 consultas `GSH_Test` ≤ 0.05 ms (1000 muestras).
- Superarlo = bug de rendimiento con test de regresión.

## Verificación (puerta 4)

- Oráculo gtest: config inválida, límites, proyección axis-aligned exacta,
  luz/sombra/bias en pendiente, winding invertido, degenerate/clipped,
  2–3 cascadas con build-all y dumps por índice, goldens `tests/golden/mapa_v1.txt`
  y `tests/golden/cascada_v1.txt`, truncado y presupuestos.
- Fuzz ≥ 12k casos con tamaño pequeño, modelo fuerza-bruta por texel y H2 ×2.
- ASan+UBSan limpio; demo software `--auto`/`--shot` con captura y pixel oracle.
- Bajo ASan los budgets se publican como `GT_ASAN report`; el límite duro se
  certifica en nativo -O2 (método casa).

## Qué NO hace gshadows

- No hace PCF, shadows de punto/spot ni oclusion culling; las 2–3 cascadas
  son contextos independientes, no cascadas dinámicas por distancia.
- No recorta triángulos contra near/far: los descarta completos y los cuenta.
- No dibuja la escena final; la demo inyecta un canvas software.
