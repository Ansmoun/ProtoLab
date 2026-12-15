# API — Deformación (19)

Header: `src/rldf.h`. Compile-out: `-DRLDF_DISABLED` (stubs vacíos).

## Materiales

```c
typedef struct RLDF_Material {
    float stiffness;    // hundimiento por unidad de fuerza
    float recovery;     // fracción elástica que vuelve por segundo
    float plasticity;   // fracción del hundimiento que queda (0..1)
    float damping;      // amortiguación de la vuelta (0..1)
} RLDF_Material;

RLDF_Material RLDF_Metal(void);   // 0.35 / 0.10 / 0.85 / 0.6 — abolladura queda
RLDF_Material RLDF_Rubber(void);  // 0.80 / 0.90 / 0.05 / 0.4 — se hunde y vuelve
RLDF_Material RLDF_Clay(void);    // 0.60 / 0.00 / 1.00 / 1.0 — todo queda
```

## Ciclo de vida

| Función | Descripción |
|---|---|
| `int RLDF_Init(uint32_t seed)` | Estado estático a cero. 0 = ok. |
| `void RLDF_Shutdown(void)` | Libera todo (sin malloc). |
| `int RLDF_AddMesh(const float *verts, int count, const RLDF_Material*)` | Copia la malla (count × float[3]). id ≥ 0, -1 si no cabe (`RLDF_MAX_VERTS` 4096, `RLDF_MAX_MESHES` 8). |
| `void RLDF_SetMaterial(int id, const RLDF_Material*)` | Cambia el material EN CALIENTE (la abolladura existente no cambia de naturaleza). |
| `void RLDF_SetQuality(int q)` | 0..3: paso del kernel 4/2/1/1 vértices (con herencia suave al vecino salteado). |

## Deformación

```c
void RLDF_Impact(int meshId, const float point[3], const float dir[3],
                 float strength, float radius);
```
Los vértices a distancia d ≤ radius se hunden a lo largo de `dir`
(normalizada 1 vez) con kernel `1-(d/radius)²`, escalado por `stiffness`.
Cada hundimiento se reparte: `plasticity` queda fijo, el resto va al
depósito elástico.

```c
void RLDF_Squash(int meshId, int axis, float factor);

/* Operadores estilizados (v0.2.0): re-cochan pos desde base. amp=0 =
 * identidad SIEMPRE. NULL = quitar. La onda anima re-llamando con
 * phase nueva por frame (4096 verts = 0.025 ms). */
typedef enum { RLDF_OP_NONE=0, RLDF_OP_BEND, RLDF_OP_TWIST, RLDF_OP_WAVE } RLDF_Op;
typedef struct RLDF_OpCfg {
    RLDF_Op op;    /* NONE / BEND / TWIST / WAVE        */
    int     axis;  /* 0=X 1=Y 2=Z (eje principal)       */
    float   amp;   /* rad/unidad (bend/twist), unid (wave) */
    float   freq;  /* rad/unidad (wave)                 */
    float   phase; /* rad (wave)                        */
} RLDF_OpCfg;
void RLDF_SetOperator(int meshId, const RLDF_OpCfg *cfg);

/* Viento (v0.3.0): brisa global con rafaga senoidal determinista (la
 * fase viene del tiempo acumulado por Tick). El empuje entra por el
 * buffer elastico: la goma forma sag de equilibrio y al cortar VUELVE.
 * dir NULL o strength 0 = calma. Init deja calma y fase a cero. */
void RLDF_SetWind(const float dir[3], float strength, float gustFreq);

/* Morph targets (v0.4.0): pos = base + (target-base)*w; w se recorta a
 * [0,1]. NULL/count mal = quitar el target (vuelve la base). Los
 * impactos posteriores componen sobre la forma morphada. */
int  RLDF_SetMorph(int meshId, const float *target, int count);
void RLDF_MorphWeight(int meshId, float w);
```
Estilizado: aplasta el eje `axis` por `factor` y estira los otros dos por
`1/√factor` (volumen ≈ constante). Squash & stretch de la época.

## Tick

`void RLDF_Tick(float dt)` — la parte elástica decae con
`1-(1-recovery)^dt` (independiente del framerate, verificado: 60×1/60 ≡
6×10/60) amortiguada por `damping`. La plástica no se toca NUNCA.

## Consulta

| Función | Descripción |
|---|---|
| `const float* RLDF_GetVertices(int id, int *count)` | Buffer VIVO deformado (id fuera de rango → NULL/0). |
| `float RLDF_MaxDisplacement(id)` | Desplazamiento máx. absoluto (oráculo y HUD). |
| `int RLDF_MeshVertexCount(id)` | Nº de vértices. |

## Capa de dibujo (`src/rldf_raylib.h`)

```c
RLDF_DrawGridLines3D(meshId, gridW, gridH, color);  // wireframe de rejilla viva
RLDF_DrawImpactMark(point, radius, color);          // anillo de impacto
```

## Solver PBD suave (v0.5)

```c
int RLDF_SetPBD(int meshId, float stiffness, int iterations);
int RLDF_PBDConstraints(int meshId);
```
Proyección de restricciones de distancia sobre los 4 vecinos-K de cada
vértice EN EL REPOSO (topología construida UNA vez al activar, O(n²) de
configuración, sin malloc). Época: Jakobsen 2001 (Hitman) — relajación
Gauss-Seidel con pocas iteraciones. Moderno: PBD/XPBD (Müller 2007,
Macklin 2016) — corrección repartida a mitades y escalada por
`stiffness` ∈ [0,1], orden fijo = determinista. NO integra: es una capa
de COHESIÓN sobre la forma deformada (impactos/viento/operadores/morph
componen antes; PBD suaviza después, dentro del Tick). Cada Tick aplica
`iterations` pasadas (tope 16). Llamar de nuevo reconstruye;
`stiffness <= 0` o `iterations <= 0` apaga. Devuelve 0 ok, -1 id
inválido. `RLDF_PBDConstraints` = nº de restricciones vivas (-1 apagado/
id inválido). Cohesión medida: desviación de aristas tras impacto
0.02 → 0.00; Tick 4096 verts + 16384 restr + 4 iters = 0.27 ms.
Demo: tecla B / `--pbd`.

## Contrato

- Impacto + Tick sobre 1024 vértices ≤ 0.05 ms (medido 0.00284 ms).
- Sin malloc; buffers estáticos.
- Determinista: mismo impacto → mismos vértices (memcmp = 0).
- `-DRLDF_DISABLED` compila fuera con stubs vacíos.
- Frame-rate independiente en la recuperación (fórmula cerrada).
