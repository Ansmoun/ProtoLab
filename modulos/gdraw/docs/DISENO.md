# gdraw — DISEÑO (puerta 2, ANTES de código)

Ficha de creación del catálogo §6.10 (F2 #8): **debug draw con
presupuesto** — líneas/AABB/OBB/esferas wireframe/texto flotante en una
cola por frame con presupuesto de la casa (§5/F2: 0.3 ms). Techo que
entra en esta unidad: **persistente vs instantáneo**.

## 1. Qué es y qué NO hace

gdraw es la cola de primitivas de depuración del motor (herramienta
transversal, §4.1): el juego/editor la rellena por frame y un
consumidor la lee para dibujar. NO renderiza, no proyecta, no ordena
por profundidad, no dibuja fuentes (el texto guarda el string), no se
integra sola en el frame del juego.

## 2. API pública completa (gdraw.h v0.1.0)

```c
#define GDRAW_VERSION "gdraw v0.1.0"
#define GDR_MAX_PRIMS   4096   /* techo fijo del pool (instantáneas+persistentes) */
#define GDR_MAX_TEXT    32     /* chars del string inline (sin NUL caben 31) */
#define GDR_MAX_LADOS   64     /* segmentos máx. por círculo de esfera */

typedef enum GDRResult {
    GDR_OK = 0,
    GDR_ERR_ARG   = -1,  /* argumento inválido (validación honesta) */
    GDR_ERR_FULL  = -2   /* pool de prims lleno */
} GDRResult;

typedef enum GDRType {
    GDR_T_LINEA = 0, GDR_T_AABB = 1, GDR_T_OBB = 2,
    GDR_T_ESFERA = 3, GDR_T_TEXTO = 4
} GDRType;

typedef struct GDRPrim {
    int      type;            /* GDRType */
    uint8_t  persistente;     /* techo: 1 sobrevive a BeginFrame */
    uint8_t  depthTest;       /* documento para el consumidor */
    uint8_t  r, g, b;         /* color 0..255 */
    uint8_t  resv;
    float    a[3], b2[3];     /* línea: extremos; AABB: min/max;
                                 OBB: centro a[] + half extents b2[];
                                 esfera: centro a[] + radio b2[0];
                                 texto: ancla a[] */
    float    ejes[9];         /* OBB: 3 ejes unitarios fila-major */
    float    radio;           /* esfera */
    int      segmentos;       /* esfera: lados por círculo (3..64) */
    char     texto[GDR_MAX_TEXT]; /* TEXTO: string inline, NUL fin */
    uint32_t id;              /* persistente: id estable para GDR_Borra */
} GDRPrim;

typedef struct GDRStats {      /* POR FRAME: BeginFrame las reinicia (T7) */
    uint32_t instantaneas;    /* vivas ahora (instantáneas) */
    uint32_t persistentes;    /* vivas ahora (persistentes) */
    uint32_t lineas, cajas, esferas, textos; /* desglose del frame */
    uint32_t dropped;         /* rechazadas por pool lleno */
    uint64_t addedTotal, droppedTotal; /* acumulados de vida del módulo,
                                          FUERA de los goldens (H2) */
} GDRStats;

int  GDR_Init(void);                    /* 0 ok */
void GDR_Shutdown(void);
int  GDR_BeginFrame(void);              /* limpia instantáneas y stats;
                                           persistentes y acumulados siguen */
/* encendido por frame (devuelven id de prim >= 0, o error negativo) */
int  GDR_Linea(float ax, float ay, float az, float bx, float by, float bz,
               int r, int g, int b);
int  GDR_AABB(float minx, float miny, float minz,
              float maxx, float maxy, float maxz, int r, int g, int b);
int  GDR_OBB(float x, float y, float z, float hx, float hy, float hz,
             const float ejes[9], int r, int g, int b);
int  GDR_Esfera(float x, float y, float z, float radio, int segmentos,
                int r, int g, int b);
int  GDR_Texto(float x, float y, float z, const char *txt, int r, int g, int b);
/* techo: persistente vs instantáneo (las ×5 formas, mismo orden args) */
int  GDR_LineaP(...); /* idénticas con sufijo P: persistente=1 y devuelven
                         id estable para GDR_Borra */
int  GDR_Borra(uint32_t id);            /* 0 ok; -1 ARG si id no existe */
int  GDR_Count(void);                   /* prims vivas (inst+persist) */
int  GDR_GetPrim(int i, GDRPrim *out);  /* orden: persistentes primero
                                           (por orden de alta), luego
                                           instantáneas (orden de alta) */
const GDRStats *GDR_Stats(void);
const char *GDR_GetError(void);
```

(En el header real las ×5 variantes P se declaran completas; aquí el
resumen evita repetir firmas.)

## 3. Estructuras de datos y máquina de estados

Estado estático único, cero malloc tras Init: pool
`GDRPrim pool[GDR_MAX_PRIMS]` con dos regiones lógicas — persistentes al
frente (orden de alta), instantáneas detrás (orden de alta); slot libre
intermedio por `GDR_Borra` = compactación por desplazamiento (los
posteriores se corren una posición a la izquierda; el orden de alta de
la región persistente queda ESTABLE y los ids se guardan en la prim,
el índice de recorrido NO es el id). Máquina: `APAGADO → Init → FRAME → BeginFrame → FRAME…`.
`Add` sin Init = ARG. `BeginFrame` reinicia stats de frame; los
acumulados `addedTotal/droppedTotal` sobreviven (y quedan fuera de los
goldens, lección H2).

## 4. Contrato de contenido (lo que el consumidor dibuja)

- **LÍNEA**: un segmento a→b, color.
- **AABB**: 12 aristas de la caja min/max, color.
- **OBB**: centro + half extents + 3 ejes unitarios (|e|=1, validación
  eps 1e-3) → 12 aristas de la caja orientada, color.
- **ESFERA**: wireframe de 3 círculos canónicos (planos XY, YZ, ZX del
  mundo — no depende de ejes) con `segmentos` lados cada uno; el
  consumidor dibuja 3×segmentos segmentos. Determinista: cada círculo
  arranca en el mismo ángulo 0 y avanza en sentido antihorario.
- **TEXTO**: ancla 3D + string inline (≤31 chars; se trunca con NUL).

La EXPANSIÓN a líneas es responsabilidad del consumidor; gdraw entrega
las prims canónicas completas (una prim de esfera, no 192 líneas: la
cola tiene presupuesto finito).

## 5. Presupuesto (§5/F2, puerta 5)

Coste de construir una carga de debug completa por frame
(512 líneas + 128 AABB + 64 OBB + 32 esferas de 16 lados + 64 textos =
800 prims) **≤ 0.30 ms** medido con el método de la casa (gcc -O2, min
de 1000 tandas) y límite duro `GT_Budget`. `GDR_BeginFrame` ≤ 0.02 ms.

## 6. Códigos de error y límites

ARG: NaN/inf en coordenadas, radio ≤ 0 o inf, segmentos fuera de
[3,64], ejes no unitarios, texto NULL, color fuera de 0..255
(se clampea NO: se rechaza — validación honesta). FULL: pool lleno
(contado en `dropped`). Límite: 4096 prims vivas
(persistentes+instantáneas).

## 7. Determinismo (§4.2)

Sin reloj, sin punteros en el estado observable (ids explícitos), orden
de la cola = orden de alta. Gemelas A/B byte a byte + golden binaria
del pool (serializado campo a campo, SIN padding). `texto` se compara
con su longitud efectiva; bytes no escritos del string quedan fuera del
golden y se ponen a 0 en la alta (memcpy + memset del resto).

## 8. Verificación (puerta 4)

Oráculo gtest: la expansión canónica la hace el consumidor del oráculo
(AABB 12 aristas comprobadas por coordenadas exactas, OBB con ejes
identidad = AABB, esfera con segmentos=4 genera 12 segmentos en puntos
exactos), validación de
errores, presupuesto POR FRAME (BeginFrame), techo persistente
(sobrevive ×N BeginFrame, Borra por id, id estable tras borras
intermedios — compactación por desplazamiento), stats exactas, gemelas, golden binaria,
fuzz ≥ 12k iteraciones con modelo espejo del pool (dos regiones +
compactación por desplazamiento) e invariantes por iteración. ASan+UBSan limpio.

## 9. Qué NO hace (límites honestos)

No renderiza ni proyecta; no ordena por profundidad (flag de documento);
no dibuja glifos (gfont); no mide GPU; single-hilo; los ids
persistentes son uint32 sin reutilización hasta agotar (el contador
envuelve: se rechaza con FULL si el pool está lleno — sin ambigüedad).
