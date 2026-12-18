# gdraw — DISEÑO (unidad F2 #8, catálogo §6.10)

## Alcance

Cola de primitivas de debug del frame: líneas, AABBs, OBBs, esferas
wireframe y texto flotante, con canales instantáneo/persistente, flag de
profundidad como dato y presupuesto de cola. Núcleo C99 SIN raylib y SIN
dependencias de otros módulos, pools fijos (~0.5 MB), cero malloc,
determinista bit a bit. El backend consume la lista congelada: dibuja,
proyecta el texto y decide depth-test/AA/grosor. El presupuesto 0.3 ms del
catálogo es del backend; el núcleo lo traduce a TECHO DE SEGMENTOS
configurable (default 4096) auditado con descarte contable.

## API (gdraw.h)

```c
#define GDR_MAX_SEGS     8192   /* segmentos de línea del frame congelado */
#define GDR_MAX_TEXTOS    128   /* entradas de texto del frame */
#define GDR_MAX_PERSIST  1024   /* primitivas persistentes (pool propio) */
#define GDR_PRESUP_DEF   4096   /* techo de segmentos por frame */
#define GDR_TEXTO_MAX      64   /* bytes de cadena por entrada (truncado honesto) */

typedef struct { float r, g, b, a; } GDR_Color;
typedef enum { GDR_INSTANTANEO = 0, GDR_PERSISTENTE = 1 } GDR_Canal;

typedef struct {              /* segmento congelado */
    float a[3], b[3];
    GDR_Color c;
    int profundidad;          /* 0 = con depth-test, 1 = a través (X-ray) */
} GDR_Segmento;

typedef struct {              /* texto congelado */
    float pos[3];             /* ancla 3D; la proyecta el backend */
    GDR_Color c;
    int profundidad;
    char texto[GDR_TEXTO_MAX];
} GDR_Texto;

void GDR_Begin(void);
void GDR_Presupuesto(uint32_t max_segs);        /* default GDR_PRESUP_DEF */

GDR_Result GDR_Linea  (const float a[3], const float b[3],
                       GDR_Color c, int profundidad, GDR_Canal canal);
GDR_Result GDR_AABB   (const float min[3], const float max[3],
                       GDR_Color c, int profundidad, GDR_Canal canal);
GDR_Result GDR_OBB    (const float centro[3], const float mitad[3],
                       const float ejes[9],      /* filas = ejes locales */
                       GDR_Color c, int profundidad, GDR_Canal canal);
GDR_Result GDR_Esfera (const float centro[3], float radio,
                       GDR_Color c, int profundidad, GDR_Canal canal);
GDR_Result GDR_Texto  (const float pos[3], const char* txt,
                       GDR_Color c, int profundidad, GDR_Canal canal);

GDR_Result GDR_ClearPersistente(void);
GDR_Result GDR_End(void);     /* congela el frame (persistente + instantáneo) */

/* consultas válidas tras End, hasta el próximo Begin */
uint32_t   GDR_SegmentosCount(void);
GDR_Result GDR_SegmentoAt(uint32_t i, GDR_Segmento* out);
uint32_t   GDR_TextosCount(void);
GDR_Result GDR_TextoAt(uint32_t i, GDR_Texto* out);
uint32_t   GDR_Descartes(void);   /* primitivas rechazadas ESTE frame */
uint32_t   GDR_SegsUsados(void);
const char* GDR_ResultStr(GDR_Result r);
```

## Coste por primitiva (segmentos)

- Línea = 1. AABB = 12 aristas. OBB = 12 aristas transformadas.
- Esfera = 48 (3 anillos en planos XY/YZ/ZX de 16 segmentos, tabla
  circular ESTÁTICA precomputada: determinista, sin trig en caliente).
- Texto = 0 segmentos (techo propio de entradas).

## Semántica exacta

- **Orden (I1)**: el frame congelado es determinista: PRIMERO las
  primitivas persistentes en orden de REGISTRO (reproducidas), DESPUÉS las
  instantáneas en orden de ENVÍO (B2: SortSequence). Los segmentos de una
  primitiva quedan contiguos. Nada reordena dentro de cada tramo.
- **Presupuesto (I2)**: el frame admite primitivas mientras
  segs_usados + coste ≤ presupuesto; la que no cabe se DESCARTA y cuenta
  en GDR_Descartes (una por primitiva, no por segmento). La cola jamás
  crece ni falla silenciosa: LLENO/DESCARTE es información.
- **Persistencia (I3)**: las primitivas con canal PERSISTENTE se copian al
  pool persistente (techo GDR_MAX_PERSIST, LLENO honesto) y se REPRODUCEN
  al inicio de cada frame hasta GDR_ClearPersistente. Si al reproducirse
  no caben en el presupuesto del frame, se descartan ESE frame (contable)
  pero sobreviven.
- **Profundidad debug (I4)**: el flag profundidad viaja como dato sin
  interpretarse (0/1); el backend decide.
- **Determinismo (I5)**: sin reloj ni azar; la misma secuencia de llamadas
  produce la misma lista congelada byte a byte (golden del reporte textual
  SIN coordenadas dependientes del host: el golden usa reloj falso de
  entrada determinista… aquí: entradas fijas del oráculo).
- **Techos honestos (I6)**: segmentos > GDR_MAX_SEGS, textos >
  GDR_MAX_TEXTOS, persist > GDR_MAX_PERSIST o cadena > 63 bytes (truncada,
  nunca desbordada) → descarte/LLENO contable; el frame sigue válido.
- **Args honestos (I7)**: puntero NULL, canal inválido o AABB con
  min > max en algún eje = GDR_ERR_ARGS (no se normaliza, no se adivina).
- **Ciclo (I8)**: Begin reinicia el canal instantáneo DE GOLPE (T7:
  reciclar cambiando el puntero, cero frees) y congela el frame anterior;
  las consultas entre Begin y End devuelven el frame ANTERIOR (nunca
  estado a medias). End congela el actual.

## Invariantes verificadas (oráculo)

- Geometría exacta: AABB/OBB emiten sus 12 aristas con las esquinas
  correctas (OBB = esquina local transformada por centro + ejes·mitad);
  esfera = 3 anillos × 16 segmentos con extremos de la tabla circular.
- Presupuesto: admisión == modelo espejo (coste acumulado por primitiva);
  descartes contados; SegsUsados ≤ presupuesto siempre.
- Persistencia: reproducidas en orden de registro cada frame; Clear las
  borra; sobreviven al descarte por presupuesto de un frame.
- Orden: persistentes primero (registro), instantáneas después (envío).
- Texto: truncado a 63 bytes exactos, NULL = ARGS, techo de entradas.
- Fuzz 20k con modelo espejo (admisión + orden + conteos) y tics… sin
  reloj: fuzz de secuencias deterministas con semilla.
- Presupuestos GT_Budget: Begin+End de frame lleno (4096 segs) ≤ 0.30 ms
  (el presupuesto del catálogo como TEST); GDR_Linea ≤ 0.002 ms. Holgura
  ASan ×10.

## Fuera de alcance (descartes)

Mallas arbitarias, triggers con física, rasterizado de glifos, AA/grosor,
culling contra frustum (ver REFERENCIAS).
