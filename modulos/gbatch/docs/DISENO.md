# gbatch — DISEÑO (unidad F1 #5, catálogo §6.10)

## Alcance

Contenedor de loteo del frame: agrupa elementos por MATERIAL con orden
estable y los filtra por frustum (esferas). Núcleo C99 SIN raylib y SIN
dependencias de otros módulos, cero malloc, determinista bit a bit. El
backend decide instancing/occlusion (notas del catálogo, otra unidad).

## API (gbatch.h)

```c
#define GBA_MAX_ITEMS  8192
#define GBA_MAX_BATCHES 1024

typedef struct {
    float   x, y, z, r;      /* esfera de culling (r < 0 = sin cull) */
    uint32_t material;       /* id libre de la casa (gbatch no lo interpreta) */
    uint32_t secuencia;      /* orden de envío (desempate); 0 = auto (Push) */
    uint32_t usuario;        /* dato opaco del host (id de mesh, etc.) */
} GBA_Item;

typedef struct {
    uint32_t material;       /* id del lote */
    uint32_t primero;        /* índice en la lista visible */
    uint32_t cuenta;         /* elementos del lote */
} GBA_Lote;

typedef struct { float n[3], d; } GBA_Plano;   /* |n| = 1; dentro: dot(n,p)+d >= 0 */

void GBA_Begin(void);
GBA_Result GBA_Push(const GBA_Item* it);       /* culle Y encola */
GBA_Result GBA_End(const GBA_Plano frustum[6]);/* consolida lotes del frame */
/* consultas válidas tras End, hasta el próximo Begin */
uint32_t    GBA_LoteCount(void);
GBA_Result  GBA_LoteAt(uint32_t i, GBA_Lote* out);
uint32_t    GBA_VisibleCount(void);
GBA_Result  GBA_VisibleAt(uint32_t i, GBA_Item* out);   /* orden de envío */
uint32_t    GBA_Descartados(void);
const char* GBA_ResultStr(GBA_Result r);
```

## Semántica exacta

- **Culling (I1)**: una vez por elemento, en End, sobre la lista encolada
  (T3: marcado una vez por frame). Con r >= 0, el elemento pasa si para los
  6 planos dot(n,p) + d >= -r (esfera tras el plano = fuera con margen r);
  r < 0 = NUNCA se cullea (elemento omnipresente, p.ej. cielo).
- **Loteo (I2)**: counting-sort estable por material sobre los visibles;
  los lotes salen en orden CRECIENTE de material (sin huecos), y dentro de
  cada lote el orden de envío queda intacto (estabilidad).
- **Orden estable (I3)**: secuencia = autoincremental por Push dentro del
  frame si secuencia == 0; si el host la fija, gbatch la respeta como
  desempate DENTRO del material (no reordena entre materiales).
- **Determinismo (I4)**: nada de reloj/azar; el mismo Begin/Push×N/End con
  el mismo frustum produce bytes idénticos.
- **Techo honesto (I5)**: Push > GBA_MAX_ITEMS = GBA_ERR_LLENO (el elemento
  NO entra; el frame sigue válido); End con NULL = GBA_ERR_ARGS (frustum
  obligatorio; pasar 6 planos "infinitos" para no cullear).
- **Ciclo (I6)**: Begin limpia; End consolida y congela hasta el próximo
  Begin; las consultas entre Begin y End devuelven el frame ANTERIOR
  congelado (nunca estado a medias).

## Invariantes verificadas (oráculo)

- Lotes monótonos y sin huecos; suma de cuentas = VisibleCount.
- Estabilidad: para materiales iguales, el orden de VisibleAt == orden Push.
- Culling == test directo plano a plano (espejo en el oráculo/fuzz), una vez por elemento en End.
- Descartados = Push OK - VisibleCount.
- r < 0 jamás descartado; esfera tangente al plano (dist == -r) PASA
  (borde inclusivo documentado).
- Fuzz 20k con modelo espejo (counting-sort estable, precedente gsprite).
- Golden de traza SIN timings + FNV; presupuestos GT_Budget.

## Presupuestos (GT_Budget, límites duros; holgura ASan ×10)

| operación | límite |
|---|---|
| Push 4096 items (validación + encolado) | ≤ 0.05 ms |
| End 4096 items (culling + radix estable + lotes) | ≤ 0.30 ms |
| VisibleAt consultation media | ≤ 0.0005 ms |
