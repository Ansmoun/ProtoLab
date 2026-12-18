#include "../src/gfont.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EPS 0.002
#define MAX_TEXT 32
#define MAX_OUT 64

typedef struct {
    GFContext *ctx;
    uint64_t digest;
} FadeCtx;

typedef struct {
    int count;
    uint32_t cp[MAX_OUT];
    float advance[MAX_OUT];
    float kern[MAX_OUT];
    float width;
    float height;
} Model;

static int in_font(uint32_t cp)
{
    if (cp == 0x20) return 1;
    if (cp >= 33 && cp <= 126) return 1;
    return cp == 0xC1 || cp == 0xD1 || cp == 0xD3 ||
           cp == 0xE1 || cp == 0xF1 || cp == 0xF3 || cp == 0x3A9;
}

static float model_advance(uint32_t cp)
{
    if (!in_font(cp)) return 32.0f;
    if (cp == 0x20) return 16.0f;
    if (cp >= 33 && cp <= 126) return (float)(600 + (cp % 5) * 100) * 0.032f;
    if (cp == 0xC1 || cp == 0xD1 || cp == 0xD3) return 25.6f;
    if (cp == 0xE1 || cp == 0xF1 || cp == 0xF3) return 22.4f;
    return 32.0f;
}

static int model_kern(uint32_t a, uint32_t b)
{
    if (!in_font(a) || !in_font(b)) return 0;
    if (a == 0x41 && b == 0x42) return -120;
    if (a == 0x41 && b == 0x3A9) return -80;
    if (a == 0x42 && b == 0x41) return 50;
    return 0;
}

static uint32_t model_next(const unsigned char *s, size_t len, size_t *pos)
{
    size_t p = *pos;
    unsigned char a = s[p];
    uint32_t cp = '?';
    size_t need = 1;
    if (a < 0x80) {
        cp = a;
    } else if (a >= 0xC2 && a <= 0xDF && p + 1 < len && (s[p + 1] & 0xC0) == 0x80) {
        cp = ((uint32_t)(a & 31) << 6) | (s[p + 1] & 63);
        need = 2;
    } else if (a >= 0xE0 && a <= 0xEF && p + 2 < len &&
               (s[p + 1] & 0xC0) == 0x80 && (s[p + 2] & 0xC0) == 0x80 &&
               !(a == 0xE0 && s[p + 1] < 0xA0) && !(a == 0xED && s[p + 1] >= 0xA0)) {
        cp = ((uint32_t)(a & 15) << 12) | ((uint32_t)(s[p + 1] & 63) << 6) | (s[p + 2] & 63);
        need = 3;
    } else if (a >= 0xF0 && a <= 0xF4 && p + 3 < len &&
               (s[p + 1] & 0xC0) == 0x80 && (s[p + 2] & 0xC0) == 0x80 &&
               (s[p + 3] & 0xC0) == 0x80 && !(a == 0xF0 && s[p + 1] < 0x90) &&
               !(a == 0xF4 && s[p + 1] >= 0x90)) {
        cp = ((uint32_t)(a & 7) << 18) | ((uint32_t)(s[p + 1] & 63) << 12) |
             ((uint32_t)(s[p + 2] & 63) << 6) | (s[p + 3] & 63);
        need = 4;
    }
    *pos = p + need;
    return cp;
}

static void model_run(const char *text, float spacing, Model *m)
{
    const unsigned char *s = (const unsigned char *)text;
    size_t len = strlen(text);
    size_t pos = 0;
    float pen = 0.0f;
    float max_width = 0.0f;
    int lines = 1;
    int on_line = 0;
    int previous_valid = 0;
    uint32_t previous = 0;
    int saw = 0;
    memset(m, 0, sizeof(*m));
    while (pos < len) {
        uint32_t cp = model_next(s, len, &pos);
        int valid;
        float kern = 0.0f;
        float advance;
        saw = 1;
        if (cp == '\n') {
            pen = 0.0f;
            lines++;
            on_line = 0;
            previous_valid = 0;
            continue;
        }
        valid = in_font(cp);
        if (valid && previous_valid) kern = (float)model_kern(previous, cp) * 0.032f;
        if (on_line > 0) pen += spacing;
        pen += kern;
        advance = model_advance(cp);
        if (m->count < MAX_OUT) {
            m->cp[m->count] = cp;
            m->advance[m->count] = advance;
            m->kern[m->count] = kern;
        }
        m->count++;
        pen += advance;
        if (pen > max_width) max_width = pen;
        previous = cp;
        previous_valid = valid;
        on_line++;
    }
    m->width = saw ? max_width : 0.0f;
    m->height = saw ? 32.0f + (float)(lines - 1) * 32.0f : 0.0f;
}

static void fnv_bytes(uint64_t *h, const void *data, size_t n)
{
    const unsigned char *p = (const unsigned char *)data;
    size_t i;
    for (i = 0; i < n; i++) {
        *h ^= p[i];
        *h *= 1099511628211ull;
    }
}

static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void *ud)
{
    FadeCtx *fc = (FadeCtx *)ud;
    unsigned char text[MAX_TEXT + 1];
    size_t len = a % MAX_TEXT;
    size_t i;
    uint32_t state = a ^ (b * 0x9E3779B9u);
    Model model;
    GFGlyphPlacement got[MAX_OUT];
    GFGlyphPlacement again[MAX_OUT];
    GFGlyphPlacement capped[MAX_OUT];
    float width = 0.0f;
    float height = 0.0f;
    int total;
    int cap;
    (void)caso;
    for (i = 0; i < len; i++) {
        state = state * 1664525u + 1013904223u;
        text[i] = (unsigned char)(state >> 24);
        if (text[i] == 0) text[i] = 1;
    }
    text[len] = 0;
    model_run((const char *)text, (float)(b % 5), &model);
    memset(got, 0, sizeof(got));
    total = GF_LayoutUtf8(fc->ctx, (const char *)text, 0, 32, (float)(b % 5), got, MAX_OUT);
    if (total != model.count) return 1;
    for (i = 0; i < (size_t)total; i++) {
        if (got[i].codepoint != model.cp[i]) return 2;
        if (fabsf(got[i].advance - model.advance[i]) > EPS) return 3;
        if (fabsf(got[i].kern - model.kern[i]) > EPS) return 4;
        fnv_bytes(&fc->digest, &got[i].codepoint, sizeof(got[i].codepoint));
        fnv_bytes(&fc->digest, &got[i].advance, sizeof(got[i].advance));
        fnv_bytes(&fc->digest, &got[i].kern, sizeof(got[i].kern));
    }
    if (GF_MeasureUtf8(fc->ctx, (const char *)text, (float)(b % 5), &width, &height) != 0) return 5;
    if (fabsf(width - model.width) > EPS) return 6;
    if (fabsf(height - model.height) > EPS) return 7;
    memset(again, 0, sizeof(again));
    if (GF_LayoutUtf8(fc->ctx, (const char *)text, 0, 32, (float)(b % 5), again, MAX_OUT) != total) return 8;
    if (memcmp(got, again, sizeof(got)) != 0) return 9;
    cap = (int)(b % (uint32_t)(total + 1));
    memset(capped, 0, sizeof(capped));
    if (GF_LayoutUtf8(fc->ctx, (const char *)text, 0, 32, (float)(b % 5), capped, cap) != total) return 10;
    for (i = 0; i < (size_t)cap; i++) {
        if (memcmp(&capped[i], &got[i], sizeof(got[i])) != 0) return 11;
    }
    if ((a & 63) == 0) {
        static unsigned char da[128 * 64];
        static unsigned char db[128 * 64];
        memset(da, 0, sizeof(da));
        memset(db, 0, sizeof(db));
        GF_DrawUtf8(fc->ctx, (const char *)text, 0, 32, (float)(b % 5), da, 128, 64, 255);
        GF_DrawUtf8(fc->ctx, (const char *)text, 0, 32, (float)(b % 5), db, 128, 64, 255);
        if (memcmp(da, db, sizeof(da)) != 0) return 12;
    }
    fnv_bytes(&fc->digest, &width, sizeof(width));
    fnv_bytes(&fc->digest, &height, sizeof(height));
    return 0;
}

int main(void)
{
    GTTester *t = GT_New("gfont fuzz");
    FadeCtx fc;
    FILE *f = fopen("tests/assets/test.ttf", "rb");
    unsigned char *data;
    long n;
    int rc;
    if (!f) return 2;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    data = (unsigned char *)malloc((size_t)n);
    if (!data || fread(data, 1, (size_t)n, f) != (size_t)n) return 2;
    fclose(f);
    fc.ctx = NULL;
    fc.digest = 1469598103934665603ull;
    if (GF_Create(&fc.ctx, data, (size_t)n, 32, NULL, 0) != GF_OK) return 2;
    free(data);
    GT_Fuzz(t, "gfont", 0x6F13u, 12000u, fuzz_op, &fc);
    GT_Golden(t, "tests/golden/fuzz_layout_v1.bin", &fc.digest, sizeof(fc.digest));
    GF_Destroy(fc.ctx);
    GT_Summary(t);
    rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
