# gprofile — DISEÑO (unidad F2 #7, catálogo §6.10)

## Alcance

Perfilaje por zonas jerárquicas con reloj INYECTABLE (determinismo), top-10
por tiempo propio y reporte textual reproducible byte a byte. Núcleo C99
sin raylib, cero malloc, sin dependencias. No duplica telemetry/rlt: la
jerarquía y el self-time son la dimensión nueva.

## API (gprofile.h)

```c
#define GPA_PROF_MAX    256   /* zonas únicas (interning) */
#define GPA_PROF_DEPTH  16    /* profundidad máxima de anidación */
#define GPA_TOP         10

typedef struct {
    const char* nombre;   /* internado, estable */
    uint32_t hits;
    double  totalMs;      /* incluye hijos */
    double  selfMs;       /* total - hijos */
    double  presupuestoMs;/* 0 = sin presupuesto */
    int     exceso;       /* presupuesto > 0 y totalMs > presupuesto */
} GPA_ZonaStat;

typedef double (*GPA_RelojFn)(void* ud);   /* ms monótonos inyectables */

const char* GPA_ResultStr(GPA_Result r);
GPA_Result  GPA_SetReloj(GPA_RelojFn fn, void* ud);

GPA_Result  GPA_ZonaBegin(const char* nombre, double presupuestoMs);
GPA_Result  GPA_ZonaEnd(void);             /* cierra la zona del tope */

void        GPA_FrameBegin(void);
void        GPA_FrameEnd(void);           /* consolida stats del frame */

/* consultas válidas tras FrameEnd, hasta el próximo FrameBegin */
uint32_t    GPA_ZonaCount(void);
GPA_Result  GPA_ZonaAt(uint32_t i, GPA_ZonaStat* out);   /* orden de interno */
GPA_Result  GPA_Top10(GPA_ZonaStat out[GPA_TOP], uint32_t* n); /* selfMs desc,
                                                              empate: nombre asc */
/* reporte textual determinista (golden) */
GPA_Result  GPA_Reporte(char* buf, size_t cap, size_t* usados);

/* acumulado entre frames (opcional): reinicia internos */
void GPA_Init(void);
void GPA_Shutdown(void);
```

## Semántica exacta

- **Reloj (R1)**: sin GPA_SetReloj previo, GPA_ZonaBegin = GPA_ERR_ESTADO
  (honesto: jamás lee un reloj real por su cuenta). El reloj se llama
  exactamente 2 veces por zona (begin y end).
- **Anidación (R2)**: pila fija de GPA_PROF_DEPTH; Begin sobre pila llena =
  GPA_ERR_LLENO; ZonaEnd sin tope = GPA_ERR_ESTADO. Un nombre puede
  anidarse consigo mismo (recursión) — cada hit cuenta aparte.
- **Self-time (R3)**: selfMs = (t_end - t_begin) - suma de los
  (t_end - t_begin) de las zonas hijo CERRADAS dentro de la zona. Exacto
  con el reloj inyectable (resta flotante determinista).
- **Interning (R4)**: nombre → índice estable por primera aparición;
  GPA_PROF_MAX lleno = GPA_ERR_LLENO (la zona igualmente mide, con nombre
  "<?>" — decisión: NO, devuelve LLENO y la zona no se registra; techo
  honesto).
- **Frame (R5)**: los stats acumulan por frame; FrameBegin NO borra el
  interno de nombres (estable entre frames); FrameEnd consolida y congela.
  Consultas entre FrameBegin y FrameEnd devuelven el frame ANTERIOR.
- **Top-10 (R6)**: selección por selfMs descendente; empate EXACTO por
  nombre ascendente (strcmp); n = min(zonas, 10).
- **Reporte (R7)**: texto determinista: una línea por zona en orden de
  interno, columnas fijas, sin timings absolutos del reloj real (los ms
  impresos son los medidos con el reloj inyectable — reproducibles en el
  oráculo). Golden byte a byte.

## Presupuestos (GT_Budget, límites duros; holgura ASan ×10)

| operación | límite |
|---|---|
| ZonaBegin+ZonaEnd par | ≤ 0.002 ms |
| FrameEnd 256 zonas | ≤ 0.05 ms |
| Top10 256 zonas | ≤ 0.05 ms |
| Reporte 64 zonas (buffer 8 KB) | ≤ 0.10 ms |

## Verificación planeada

Oráculo gtest con reloj FALSO programable (valores exactos por llamada):
R1-R7, doble frame, golden de reporte ×3 idéntico y bajo ASan/UBSan, fuzz
20k con modelo espejo (pila + acumulación), presupuestos GT_Budget.
