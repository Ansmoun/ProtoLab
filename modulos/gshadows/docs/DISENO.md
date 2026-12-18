# gshadows — DISEÑO (unidad F3 #11, catálogo §6.10)

## Alcance

Capa MATEMÁTICA del mapa de sombras direccional: splits de cascada
(log-uniforme), base de la luz ortonormal, fit del slice de cámara al
frustum de la luz con TEXEL SNAP (estabilidad), matrices world→shadow por
cascada, selección de cascada por profundidad de vista y test de receptor
con bias (constante + pendiente). El RASTER del mapa (rellenar
profundidad) es del backend: gshadows consume profundidad y decide
sombra. Núcleo C99 SIN raylib y sin dependencias de otros módulos (el
frustum de cámara entra como 8 esquinas en mundo — dato de camera F0),
cero malloc, sin reloj ni azar, determinista bit a bit.

## API (gshadows.h)

```c
#define GSH_MAX_CASCADAS 3      /* techo del catálogo: 2-3 */
#define GSH_MAPA_DEF     1024

typedef struct {
    float dir[3];        /* dirección de la luz (hacia la escena), no cero */
    float esquinas[8][3];/* frustum de cámara en mundo: 4 near + 4 far */
    uint32_t cascadas;   /* 2..3 (ARGS fuera) */
    uint32_t mapa;       /* 0 = 1024 */
    float lambda;        /* 0 = splits uniformes, 1 = logarítmicos */
    float bias_const;    /* default 0.0015 (profundidad NDC/2) */
    float bias_slope;    /* escala por pendiente, default 1.0 */
} GSH_Config;

typedef struct { float m[16]; } GSH_Mat;   /* column-major */

typedef struct {
    uint32_t ncascadas;
    uint32_t mapa;
    float    split[GSH_MAX_CASCADAS + 1];  /* distancias de vista, asc */
    GSH_Mat  vista_luz;                    /* base de la luz (común) */
    GSH_Mat  proj[GSH_MAX_CASCADAS];       /* ortho con texel snap */
    GSH_Mat  total[GSH_MAX_CASCADAS];      /* proj*vista: world->shadow */
    float    texel[GSH_MAX_CASCADAS];      /* tamaño de texel en mundo */
} GSH_Resultado;

GSH_Result GSH_Calcular(const GSH_Config* c, GSH_Resultado* out);
uint32_t   GSH_CascadaDe(const GSH_Resultado* r, float z_vista);
GSH_Result GSH_Coord(const GSH_Resultado* r, uint32_t cascada,
                     const float p[3], float uvz[3]);
int        GSH_EnSombra(const GSH_Config* c, float z_mapa,
                        float z_recibido, float pendiente);
const char* GSH_ResultStr(GSH_Result r);
```

## Semántica exacta

- **Splits (I1)**: N = cascadas; para i = 0..N:
  `log = near*pow(far/near, i/N)`, `uni = near + (far-near)*i/N`,
  `split[i] = uni + (log-uni)*lambda` (mix determinista). split[0] =
  near, split[N] = far, estrictamente creciente. Con lambda=0 →
  uniformes exactos; con 1 → logarítmicos exactos.
- **Base de luz (I2)**: f = normalize(dir); x = normalize(cross(arriba,
  f)) con arriba = (0,1,0) (si |cross| ~ 0: arriba = (0,0,1)); y =
  cross(f, x). ortonormal bit-exacta; vista_luz es la rotación (sin
  traslación — el fit absorbe el origen).
- **Fit y snap (I3)**: esquinas del slice [split[i], split[i+1]] =
  lerp(esquina_near, esquina_far, s) con s = (d - near)/(far - near) por
  arista; AABB en luz de las 8 esquinas del slice; PROFUNDIDAD con
  margen = 1×span (los oclusores delante de los receptores caben); XY
  anclados hacia FUERA a múltiplos de texel = (maxX-minX)/mapa (floor de
  min, ceil de max — snap determinista anti-shimmer). Ortho mapea esa
  caja a [-1,1]; profundidad [0,1].
- **Coord (I4)**: clip = total[c]*p (column-major, w=1 en ortho); uvz =
  (x*0.5+0.5, y*0.5+0.5, z*0.5+0.5). Las 8 esquinas del slice caen en
  uv ∈ [0,1] (el fit las contiene — verificado).
- **CascadaDe (I5)**: z < split[0] → 0; z ∈ [split[i], split[i+1]) → i
  (borde inferior inclusive); z >= split[N] → última cascada (clamp
  honesto, sin error).
- **EnSombra (I6)**: sombra ⟺ `z_recibido - (bias_const +
  bias_slope*pendiente) > z_mapa`. Coplanar (z_recibido == z_mapa) con
  pendiente 0 = ILUMINADO (sin acne — verificado); el receptor detrás del
  oclusor más allá del bias = SOMBRA; delante = ILUMINADO.
- **Args honestos (I7)**: config/out NULL, dir ~0, near >= far o <= 0,
  cascadas fuera de 2..3, mapa 0, esquina NULL = ARGS. lambda fuera de
  [0,1] = ARGS. bias negativos = ARGS (el bias jamás acercaría).
- **Determinismo (I8)**: misma config → matrices bit a bit idénticas
  (golden sin timings); dos corridas → mismo reporte.

## Invariantes verificadas (oráculo)

- Splits exactos con lambda 0 y 1; monotonia; extremos near/far.
- Base ortonormal (|v|=1, productos punto 0); f == normalize(dir).
- Contención: las 8 esquinas de cada slice en uv [0,1] de su cascada.
- Snap: (maxX-minX) múltiplo exacto del texel; dos configs idénticas →
  matrices idénticas; snap es estable ante jitter sub-texel de esquinas
  (misma caja snapped).
- CascadaDe en bordes (inclusive inferior) y clamp final.
- EnSombra: tabla de casos coplanar/detrás/delante con pendiente.
- Fuzz 20k modelo espejo (splits + CascadaDe + contención de esquinas +
  EnSombra).
- Presupuestos GT_Budget: Calcular (2 cascadas) ≤ 0.05 ms; CascadaDe +
  Coord ≤ 0.002 ms. Holgura ASan ×10; solo reporte bajo sanitizadores si
  la varianza lo pide (precedente gsprite/gmesh/gdraw).

## Fuera de alcance (descartes)

Raster de profundidad (backend), PCF/filtrado, point/spot lights,
stencil volumes (NO replicar), más de 3 cascadas (ver REFERENCIAS).
