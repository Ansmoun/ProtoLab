# gfont — DISEÑO (puerta 2, unidad U-13, catálogo §6.10 F3 #13)

## Alcance y modelo

gfont carga una TTF TrueType (glyf, no CFF) desde memoria, valida su
estructura y construye UN atlas alpha de 512×512 con hasta 256 codepoints
a una altura de píxel configurable (default 32). El contexto es opaco y
tiene dueño explícito: `GF_Create`/`GF_Destroy`. El atlas se construye
completo en Create; layout, measure y draw no hacen malloc, no leen reloj
ni azar y no tienen globals mutables.

El atlas siempre incluye el glyph 0 (`.notdef`). Los codepoints pedidos que
no existen en la fuente no se duplican en el atlas: el layout los resuelve
a `.notdef`. Si el codepoint `?` está disponible, los bytes UTF-8 inválidos
se decodifican como `?` y consumen un byte; si no, usan `.notdef`.

## API pública (`src/gfont.h`)

```c
typedef struct GFContext GFContext;

typedef enum {
    GF_OK = 0,
    GF_ERR_ARG,
    GF_ERR_FORMAT,
    GF_ERR_MEMORY,
    GF_ERR_ATLAS_FULL
} GFResult;

typedef struct {
    uint32_t codepoint;  /* codepoint original; .notdef = 0 */
    float x, y;          /* destino top-left, píxeles */
    float kern;          /* kern legacy escalado aplicado antes del glifo */
    float advance;       /* avance escalado, sin spacing */
    int atlas_x, atlas_y, width, height;
} GFGlyphPlacement;

GFResult GF_Create(GFContext **out, const void *ttf_data, size_t ttf_size,
                   int pixel_height, const uint32_t *codepoints, int count);
void GF_Destroy(GFContext *ctx);

int GF_GlyphCount(const GFContext *ctx);
int GF_GetGlyph(const GFContext *ctx, uint32_t codepoint,
                GFGlyphPlacement *out); /* 1 exacto, 0 ausente, -1 arg */
const unsigned char *GF_Atlas(const GFContext *ctx, int *w, int *h);
float GF_Ascent(const GFContext *ctx);
float GF_Descent(const GFContext *ctx);   /* negativo o 0 */
float GF_LineHeight(const GFContext *ctx);

int GF_MeasureUtf8(const GFContext *ctx, const char *text, float spacing,
                   float *width, float *height); /* 0 ok, -1 arg */
int GF_LayoutUtf8(const GFContext *ctx, const char *text,
                  float x, float baseline_y, float spacing,
                  GFGlyphPlacement *out, int cap);
void GF_DrawUtf8(const GFContext *ctx, const char *text,
                 float x, float baseline_y, float spacing,
                 unsigned char *target, int target_w, int target_h,
                 unsigned char alpha);
```

`GF_Create`: `out` debe ser no NULL; se pone a NULL al fallar. `pixel_height
<= 0` usa 32; >256 es ARG. `codepoints == NULL` o `count <= 0` selecciona el
set default: 0, ASCII 32..126 y Latin-1 160..255. Un set custom se ordena,
deduplica y filtra contra cmap; más de 256 entries válidas = ATLAS_FULL.
Errores: ARG (args/pixel height), FORMAT (TTF inválido o CFF), MEMORY
(allocador), ATLAS_FULL (techo de glifos o atlas).

`GF_LayoutUtf8`: devuelve el TOTAL de glifos (sin `\n`) aunque `cap` sea
menor; escribe solo los primeros `cap`. `out == NULL && cap == 0` cuenta sin
escribir. `out != NULL && cap < 0`, o `out == NULL && cap > 0`, devuelve -1.
`GF_MeasureUtf8` acepta `width`/`height` NULL. `GF_DrawUtf8` con args inválidos
es no-op.

## UTF-8 y layout

Decodificador propia con longitud derivada de `strlen`: nunca lee más allá
del NUL. Rechaza overlong, surrogates, continuations sueltas y >U+10FFFF.
Secuencia inválida: codepoint `?`, consumo de 1 byte. Válido: 1-4 bytes.

`\n` reinicia `pen_x = x`, avanza `baseline_y += lineHeight` y reinicia el
contador de spacing de la línea. Los demás codepoints se colocan en orden de
entrada. Antes de cada glifo salvo el primero de la línea se suma `spacing`;
antes se suma `kern(prev, actual) * scale` si ambos existen. La posición del
glifo es `x = pen_x + packed.xoff`, `y = baseline_y + packed.yoff`; después
`pen_x += packed.xadvance`.

`lineHeight = (ascent - descent + lineGap) * scale`; si resulta <= 0 se usa
`pixel_height`. `GF_Ascent` y `GF_Descent` ya están escalados.

`GF_MeasureUtf8`: texto vacío = 0×0. Ancho = máximo pen_x de cada línea
(incluye kern y spacing entre glifos). Alto = `ascent - descent +
(lines-1)*lineHeight`; `lines` empieza en 1 y aumenta con cada `\n`.

## Atlas y datos

- 512×512 bytes alpha, padding 1, oversampling 1×1.
- `stbtt_pack_range` con array de codepoints ordenado; `stbtt_packedchar`
  se copia a placements persistentes.
- Binary search sobre codepoints ordenados para resolver glifo exacto;
  fallback a la entrada codepoint 0.
- `GF_GetGlyph` devuelve x=y=kern=0 y las métricas/atlas del glifo exacto;
  no aplica fallback.
- `GF_DrawUtf8` hace el mismo iterador que layout y hace blend con blancos:
  `effective = (atlas_alpha * alpha + 127) / 255` y
  `dst = (dst*(255-effective) + 255*effective + 127) / 255`, con clipping
  por target. `alpha` es opacidad del texto (0 = no cambia, 255 = blanco
  pleno). Si target es NULL o dimensiones <=0 no hace nada.

## Validación TTF antes de stb

Se acepta sfnt 0x00010000 o `true`; se rechaza CFF. Directorio de hasta 64
tablas dentro del buffer; todas las tablas dentro del buffer. Requiere
`cmap`, `head`, `hhea`, `hmtx`, `maxp`, `loca`, `glyf`. Valida unidades por
em, `indexToLocFormat`, `numGlyphs`, `numberOfHMetrics`, longitudes de
`hmtx`/`loca`, monotonicidad y rango de offsets de `loca` dentro de `glyf`,
y subtablas cmap 0/4/12/13 dentro de sus longitudes. GPOS se ignora. El kern
legacy horizontal format 0 se parsea aparte, se ordena por par de glyph ids
(techo 512 pares) y se busca binariamente; una tabla inválida se ignora
(kerning = 0). Las fuentes deben ser de confianza: esta validación no
convierte stb en parser de fonts hostiles.

## Determinismo y verification (puerta 4)

- Fixture TTF sintético propio generado con fontTools y versionado en
  `tests/assets/test.ttf`; incluye rectangles simples, ASCII/accented/Omega
  y kern A→B = -120 units. El generador queda en `tests/make_test_font.py`.
- Oráculo gtest: Create inválidos, métricas exactas, atlas no negro, UTF-8
  válido/inválido, `\n`, spacing, kern, fallback `.notdef`, cap de layout,
  draw con clipping y blend, dos Create idénticos byte a byte.
- Golden byte a byte: placements de una escena fija y hash del atlas.
- Fuzz gtest ≥10k: textos UTF-8 LCG con modelo espejo de decode/layout;
  invariantes por iteración (misma entrada → mismos placements, ancho y
  altura; caps respetados; draw determinista).
- Presupuesto GT_Budget: Layout de 64 glifos ≤ 0.05 ms y Draw de 64 glifos
  ≤ 0.10 ms, medidos con holgura ASan documentada.

## Límites y NO hace

No hace shaping avanzado, RTL, ligaduras, fallback entre fuentes, GPOS,
hinting, SDF, subpixel ni render GPU. No abre archivos: el caller pasa
bytes. No es parser de fonts no confiables. No modifica el TTF del caller:
hace una copia en Create.
