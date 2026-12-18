#include "../src/gfont.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EPS 0.001

static unsigned char *font_data;
static size_t font_size;

static int load_font(void)
{
    FILE *f = fopen("tests/assets/test.ttf", "rb");
    long n;
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0) {
        fclose(f);
        return -1;
    }
    font_data = (unsigned char *)malloc((size_t)n);
    if (!font_data) {
        fclose(f);
        return -1;
    }
    if (fread(font_data, 1, (size_t)n, f) != (size_t)n) {
        free(font_data);
        font_data = NULL;
        fclose(f);
        return -1;
    }
    fclose(f);
    font_size = (size_t)n;
    return 0;
}

static GFContext *create_default(void)
{
    GFContext *ctx = NULL;
    if (GF_Create(&ctx, font_data, font_size, 32, NULL, 0) != GF_OK) return NULL;
    return ctx;
}

static void test_create(GTTester *t)
{
    GFContext *ctx = (GFContext *)1;
    unsigned char *bad;
    GT_CheckEqI64(t, GF_Create(NULL, font_data, font_size, 32, NULL, 0), GF_ERR_ARG,
                  "Create out NULL = ARG");
    GT_CheckEqI64(t, GF_Create(&ctx, NULL, 0, 32, NULL, 0), GF_ERR_ARG,
                  "Create data NULL = ARG");
    GT_Check(t, ctx == NULL, "Create falla deja out NULL");
    GT_CheckEqI64(t, GF_Create(&ctx, font_data, 8, 32, NULL, 0), GF_ERR_FORMAT,
                  "TTF truncada = FORMAT");
    GT_CheckEqI64(t, GF_Create(&ctx, font_data, font_size, 300, NULL, 0), GF_ERR_ARG,
                  "pixel height >256 = ARG");
    bad = (unsigned char *)malloc(font_size);
    GT_Check(t, bad != NULL, "alloc copia TTF");
    if (!bad) return;
    memcpy(bad, font_data, font_size);
    bad[0] = 'O'; bad[1] = 'T'; bad[2] = 'T'; bad[3] = 'O';
    GT_CheckEqI64(t, GF_Create(&ctx, bad, font_size, 32, NULL, 0), GF_ERR_FORMAT,
                  "CFF/OTTO rechazado");
    memcpy(bad, font_data, font_size);
    bad[20] = 0xFF; bad[21] = 0xFF; bad[22] = 0xFF; bad[23] = 0xF0;
    GT_CheckEqI64(t, GF_Create(&ctx, bad, font_size, 32, NULL, 0), GF_ERR_FORMAT,
                  "offset de tabla fuera de buffer = FORMAT");
    free(bad);
    ctx = create_default();
    GT_Check(t, ctx != NULL, "Create valido");
    if (!ctx) return;
    GT_Check(t, GF_GlyphCount(ctx) > 90, "atlas default tiene ASCII+Latin-1");
    GT_CheckEqI64(t, GF_GlyphCount(NULL), 0, "GlyphCount NULL = 0");
    GT_CheckEqF64(t, GF_Ascent(ctx), 25.6, EPS, "ascent escalada");
    GT_CheckEqF64(t, GF_Descent(ctx), -6.4, EPS, "descent escalada");
    GT_CheckEqF64(t, GF_LineHeight(ctx), 32.0, EPS, "line height del fixture");
    {
        int w = 0, h = 0;
        const unsigned char *atlas = GF_Atlas(ctx, &w, &h);
        GT_Check(t, atlas != NULL, "atlas presente");
        GT_CheckEqI64(t, w, GF_ATLAS_WIDTH, "ancho atlas");
        GT_CheckEqI64(t, h, GF_ATLAS_HEIGHT, "alto atlas");
    }
    GF_Destroy(ctx);
    GF_Destroy(NULL);
}

static void test_glyphs(GTTester *t)
{
    GFContext *ctx = create_default();
    GFGlyphPlacement g = {0};
    GT_Check(t, ctx != NULL, "ctx glyphs");
    if (!ctx) return;
    GT_CheckEqI64(t, GF_GetGlyph(ctx, 'A', &g), 1, "A exacta");
    GT_CheckEqF64(t, g.advance, 19.2, EPS, "advance A = 600 units");
    GT_Check(t, g.width > 0 && g.height > 0, "A tiene bitmap");
    GT_Check(t, g.atlas_x >= 0 && g.atlas_y >= 0 &&
              g.atlas_x + g.width <= GF_ATLAS_WIDTH &&
              g.atlas_y + g.height <= GF_ATLAS_HEIGHT, "rect A dentro del atlas");
    GT_CheckEqI64(t, GF_GetGlyph(ctx, 'B', &g), 1, "B exacta");
    GT_CheckEqF64(t, g.advance, 22.4, EPS, "advance B = 700 units");
    GT_CheckEqI64(t, GF_GetGlyph(ctx, 0x20, &g), 1, "space exacta");
    GT_CheckEqF64(t, g.advance, 16.0, EPS, "advance space = 500 units");
    GT_CheckEqI64(t, GF_GetGlyph(ctx, 0x1F642, &g), 0, "emoji ausente = 0");
    GT_CheckEqI64(t, GF_GetGlyph(ctx, 'A', NULL), -1, "get out NULL = -1");
    GF_Destroy(ctx);
}

static void test_layout(GTTester *t)
{
    GFContext *ctx = create_default();
    GFGlyphPlacement p[16];
    GFGlyphPlacement q[16];
    int n;
    GT_Check(t, ctx != NULL, "ctx layout");
    if (!ctx) return;
    memset(p, 0, sizeof(p));
    n = GF_LayoutUtf8(ctx, "AB", 0.0f, 32.0f, 0.0f, p, 16);
    GT_CheckEqI64(t, n, 2, "AB = 2 glifos");
    GT_CheckEqI64(t, (int)p[0].codepoint, 'A', "primero A");
    GT_CheckEqI64(t, (int)p[1].codepoint, 'B', "segundo B");
    GT_CheckEqF64(t, p[0].x, 3.0, EPS, "x A = xoff");
    GT_CheckEqF64(t, p[1].kern, -3.84, EPS, "kern A-B = -120 units");
    GT_CheckEqF64(t, p[1].x, 18.36, EPS, "x B con kern");
    memset(q, 0, sizeof(q));
    GT_CheckEqI64(t, GF_LayoutUtf8(ctx, "AB", 0.0f, 32.0f, 1.0f, q, 16), 2,
                  "AB spacing = 2");
    GT_CheckEqF64(t, q[1].x - p[1].x, 1.0, EPS, "spacing agrega 1 px");
    GT_CheckEqI64(t, GF_LayoutUtf8(ctx, "AB", 0, 32, 0, NULL, 0), 2,
                  "layout count-only");
    memset(q, 0, sizeof(q));
    GT_CheckEqI64(t, GF_LayoutUtf8(ctx, "AB", 0, 32, 0, q, 1), 2,
                  "cap chico devuelve total");
    GT_CheckBytes(t, &q[0], &p[0], sizeof(p[0]), "cap chico conserva prefijo");
    GT_CheckEqI64(t, GF_LayoutUtf8(ctx, NULL, 0, 32, 0, p, 16), -1,
                  "layout text NULL = -1");
    GT_CheckEqI64(t, GF_LayoutUtf8(ctx, "A", 0, 32, 0, NULL, 1), -1,
                  "layout out NULL cap>0 = -1");
    GT_CheckEqI64(t, GF_LayoutUtf8(ctx, "A", 0, 32, 0, p, -1), -1,
                  "layout cap negativa = -1");
    GF_Destroy(ctx);
}

static void test_utf8(GTTester *t)
{
    GFContext *ctx = create_default();
    GFGlyphPlacement p[8] = {{0}};
    GFGlyphPlacement notdef;
    int n;
    GT_Check(t, ctx != NULL, "ctx utf8");
    if (!ctx) return;
    n = GF_LayoutUtf8(ctx, "A\xC3\x81", 0, 32, 0, p, 8);
    GT_CheckEqI64(t, n, 2, "A + U+00C1 = 2");
    GT_CheckEqI64(t, (int)p[1].codepoint, 0xC1, "UTF-8 de 2 bytes decodificado");
    GT_CheckEqF64(t, p[1].advance, 25.6, EPS, "advance Aacute = 800 units");
    n = GF_LayoutUtf8(ctx, "\xCE\xA9", 0, 32, 0, p, 8);
    GT_CheckEqI64(t, n, 1, "Omega UTF-8 = 1");
    GT_CheckEqI64(t, (int)p[0].codepoint, 0x3A9, "Omega codepoint");
    n = GF_LayoutUtf8(ctx, "\xC0\xAF", 0, 32, 0, p, 8);
    GT_CheckEqI64(t, n, 2, "overlong = 2 sustituciones");
    GT_CheckEqI64(t, (int)p[0].codepoint, '?', "overlong primero = ?");
    GT_CheckEqI64(t, (int)p[1].codepoint, '?', "overlong segundo = ?");
    n = GF_LayoutUtf8(ctx, "\xE2\x82", 0, 32, 0, p, 8);
    GT_CheckEqI64(t, n, 2, "truncado = 2 sustituciones sin overread");
    GT_CheckEqI64(t, GF_GetGlyph(ctx, 0, &notdef), 1, ".notdef disponible");
    n = GF_LayoutUtf8(ctx, "\xF0\x9F\x99\x82", 0, 32, 0, p, 8);
    GT_CheckEqI64(t, n, 1, "emoji valido = 1 fallback");
    GT_CheckEqI64(t, (int)p[0].codepoint, 0x1F642, "fallback conserva codepoint original");
    GT_CheckEqF64(t, p[0].advance, notdef.advance, EPS, "fallback usa advance .notdef");
    GT_CheckEqI64(t, p[0].atlas_x, notdef.atlas_x, "fallback usa atlas .notdef");
    GF_Destroy(ctx);
}

static void test_measure(GTTester *t)
{
    GFContext *ctx = create_default();
    float w = -1, h = -1;
    GT_Check(t, ctx != NULL, "ctx measure");
    if (!ctx) return;
    GT_CheckEqI64(t, GF_MeasureUtf8(ctx, "", 0, &w, &h), 0, "measure vacio ok");
    GT_CheckEqF64(t, w, 0.0, EPS, "vacio width=0");
    GT_CheckEqF64(t, h, 0.0, EPS, "vacio height=0");
    GT_CheckEqI64(t, GF_MeasureUtf8(ctx, "A", 0, &w, &h), 0, "measure A ok");
    GT_CheckEqF64(t, w, 19.2, EPS, "width A");
    GT_CheckEqF64(t, h, 32.0, EPS, "height A");
    GT_CheckEqI64(t, GF_MeasureUtf8(ctx, "A\nB", 0, &w, &h), 0, "measure dos lineas ok");
    GT_CheckEqF64(t, w, 22.4, EPS, "width max de lineas");
    GT_CheckEqF64(t, h, 64.0, EPS, "height dos lineas");
    GT_CheckEqI64(t, GF_MeasureUtf8(ctx, "AB", 1, &w, &h), 0, "measure spacing ok");
    GT_CheckEqF64(t, w, 38.76, EPS, "width AB con kern+spacing");
    GT_CheckEqI64(t, GF_MeasureUtf8(NULL, "A", 0, &w, &h), -1, "measure ctx NULL = -1");
    GF_Destroy(ctx);
}

static void test_draw(GTTester *t)
{
    GFContext *ctx = create_default();
    static unsigned char a[64 * 64];
    static unsigned char b[64 * 64];
    static unsigned char c[64 * 64];
    size_t i;
    int nonzero = 0;
    GT_Check(t, ctx != NULL, "ctx draw");
    if (!ctx) return;
    memset(a, 0, sizeof(a));
    memset(b, 0, sizeof(b));
    GF_DrawUtf8(ctx, "A", 0, 32, 0, a, 64, 64, 255);
    GF_DrawUtf8(ctx, "A", 0, 32, 0, b, 64, 64, 255);
    for (i = 0; i < sizeof(a); i++) if (a[i]) nonzero++;
    GT_Check(t, nonzero > 20, "draw A pinta pixeles");
    GT_CheckBytes(t, a, b, sizeof(a), "dos draws identicos byte a byte");
    memset(c, 77, sizeof(c));
    GF_DrawUtf8(ctx, "A", 0, 32, 0, c, 64, 64, 0);
    for (i = 0; i < sizeof(c); i++) {
        if (c[i] != 77) {
            GT_Check(t, 0, "alpha 0 no modifica");
            break;
        }
    }
    if (i == sizeof(c)) GT_Check(t, 1, "alpha 0 no modifica");
    memset(c, 0, sizeof(c));
    GF_DrawUtf8(ctx, "A", -100, -100, 0, c, 64, 64, 255);
    GF_DrawUtf8(ctx, "A", 60, 60, 0, c, 64, 64, 255);
    GF_DrawUtf8(ctx, "A", 0, 32, 0, NULL, 64, 64, 255);
    GT_Check(t, 1, "draw clipping y NULL sin crash");
    GF_Destroy(ctx);
}

static void test_golden(GTTester *t)
{
    GFContext *a = create_default();
    GFContext *b = create_default();
    GFGlyphPlacement pa[16];
    GFGlyphPlacement pb[16];
    const char *text = "AB\nA\xC3\x81\xCE\xA9";
    int na;
    int nb;
    uint64_t ha;
    uint64_t hb;
    char report[160];
    GT_Check(t, a && b, "ctx golden");
    if (!a || !b) {
        GF_Destroy(a);
        GF_Destroy(b);
        return;
    }
    memset(pa, 0, sizeof(pa));
    memset(pb, 0, sizeof(pb));
    na = GF_LayoutUtf8(a, text, 2.0f, 40.0f, 0.5f, pa, 16);
    nb = GF_LayoutUtf8(b, text, 2.0f, 40.0f, 0.5f, pb, 16);
    GT_CheckEqI64(t, na, nb, "dos contexts mismo total");
    GT_CheckBytes(t, pa, pb, sizeof(pa), "placements byte a byte entre contexts");
    ha = GT_Hash(GF_Atlas(a, NULL, NULL), GF_ATLAS_WIDTH * GF_ATLAS_HEIGHT);
    hb = GT_Hash(GF_Atlas(b, NULL, NULL), GF_ATLAS_WIDTH * GF_ATLAS_HEIGHT);
    GT_CheckEqHash(t, ha, hb, "atlas hash identico entre contexts");
    GT_Golden(t, "tests/golden/layout_v1.bin", pa, sizeof(pa));
    snprintf(report, sizeof(report), "ascent=%.3f descent=%.3f line=%.3f atlas=%016llx\n",
             GF_Ascent(a), GF_Descent(a), GF_LineHeight(a),
             (unsigned long long)ha);
    GT_GoldenText(t, "tests/golden/metrics_v1.txt", report);
    GF_Destroy(a);
    GF_Destroy(b);
}

static void test_budget(GTTester *t)
{
    GFContext *ctx = create_default();
    static GFGlyphPlacement p[64];
    static unsigned char target[2048 * 128];
    char text[65];
    double t0;
    double per;
    int i;
    GT_Check(t, ctx != NULL, "ctx budget");
    if (!ctx) return;
    memset(text, 'A', 64);
    text[64] = '\0';
    t0 = GT_NowMs();
    for (i = 0; i < 1000; i++) {
        if (GF_LayoutUtf8(ctx, text, 0, 32, 0, p, 64) != 64) {
            GT_Check(t, 0, "budget layout cuenta 64");
            break;
        }
    }
    per = (GT_NowMs() - t0) / 1000.0;
    printf("presupuesto: Layout 64 glifos = %.6f ms (<= 0.05)\n", per);
    if (getenv("GT_ASAN")) printf("Layout ASan SOLO reporte\n");
    else GT_Budget(t, "Layout 64 glifos", per, 0.05);
    memset(target, 0, sizeof(target));
    t0 = GT_NowMs();
    for (i = 0; i < 1000; i++) GF_DrawUtf8(ctx, text, 0, 32, 0, target, 2048, 128, 255);
    per = (GT_NowMs() - t0) / 1000.0;
    printf("presupuesto: Draw 64 glifos = %.6f ms (<= 0.10)\n", per);
    if (getenv("GT_ASAN")) printf("Draw ASan SOLO reporte\n");
    else GT_Budget(t, "Draw 64 glifos", per, 0.10);
    GF_Destroy(ctx);
}

int main(void)
{
    GTTester *t;
    int rc;
    if (load_font() != 0) {
        fprintf(stderr, "no se pudo leer tests/assets/test.ttf\n");
        return 2;
    }
    t = GT_New("gfont oraculo");
    test_create(t);
    test_glyphs(t);
    test_layout(t);
    test_utf8(t);
    test_measure(t);
    test_draw(t);
    test_golden(t);
    test_budget(t);
    GT_Summary(t);
    rc = GT_ExitCode(t);
    GT_Free(t);
    free(font_data);
    return rc;
}
