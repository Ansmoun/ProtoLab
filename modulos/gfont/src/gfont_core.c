#include "gfont.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define STBTT_STATIC
#define STBTT_malloc(x, u) ((void)(u), malloc(x))
#define STBTT_free(x, u) ((void)(u), free(x))
#define STBTT_assert(x) ((void)0)
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#define STB_TRUETYPE_IMPLEMENTATION
#include "vendor/stb_truetype.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

typedef struct {
    size_t off;
    size_t len;
} GFTable;

struct GFContext {
    stbtt_fontinfo info;
    stbtt_packedchar packed[GF_MAX_GLYPHS];
    uint32_t codepoints[GF_MAX_GLYPHS];
    uint16_t glyph_ids[GF_MAX_GLYPHS];
    int glyph_count;
    int pixel_height;
    float scale;
    float ascent;
    float descent;
    float line_height;
    unsigned char *font_data;
    size_t font_size;
    unsigned char *atlas;
    uint32_t kern_keys[GF_MAX_KERN_PAIRS];
    int16_t kern_values[GF_MAX_KERN_PAIRS];
    int kern_count;
};

static uint16_t gf_u16(const unsigned char *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t gf_u32(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static int gf_range(size_t off, size_t len, size_t size)
{
    return off <= size && len <= size - off;
}

static int gf_table(const unsigned char *data, size_t size, const char tag[4],
                    GFTable *out)
{
    uint16_t n;
    uint16_t i;
    if (size < 12) return 0;
    n = gf_u16(data + 4);
    if (n == 0 || n > 64 || !gf_range(12, (size_t)n * 16, size)) return 0;
    for (i = 0; i < n; i++) {
        const unsigned char *rec = data + 12 + (size_t)i * 16;
        if (memcmp(rec, tag, 4) == 0) {
            out->off = gf_u32(rec + 8);
            out->len = gf_u32(rec + 12);
            return gf_range(out->off, out->len, size);
        }
    }
    return 0;
}

static GFResult gf_validate_cmap(const unsigned char *data, size_t size,
                                 GFTable cmap)
{
    uint16_t n;
    uint16_t i;
    int found = 0;
    if (cmap.len < 4) return GF_ERR_FORMAT;
    n = gf_u16(data + cmap.off + 2);
    if (!gf_range(cmap.off + 4, (size_t)n * 8, cmap.off + cmap.len)) return GF_ERR_FORMAT;
    for (i = 0; i < n; i++) {
        const unsigned char *rec = data + cmap.off + 4 + (size_t)i * 8;
        uint16_t platform = gf_u16(rec);
        uint16_t encoding = gf_u16(rec + 2);
        uint32_t rel = gf_u32(rec + 4);
        size_t sub;
        uint16_t format;
        if (!((platform == 0) || (platform == 3 && (encoding == 1 || encoding == 10)))) continue;
        if (rel >= cmap.len || !gf_range(cmap.off + rel, 2, size)) continue;
        sub = cmap.off + rel;
        format = gf_u16(data + sub);
        if (format == 0) {
            uint16_t len;
            if (!gf_range(sub, 6, size)) return GF_ERR_FORMAT;
            len = gf_u16(data + sub + 2);
            if (len < 6 || !gf_range(sub, len, size) || len > cmap.len - rel) return GF_ERR_FORMAT;
            found = 1;
        } else if (format == 4) {
            uint16_t len;
            uint16_t seg;
            uint16_t j;
            if (!gf_range(sub, 16, size)) return GF_ERR_FORMAT;
            len = gf_u16(data + sub + 2);
            if (len < 16 || !gf_range(sub, len, size) || len > cmap.len - rel) return GF_ERR_FORMAT;
            seg = (uint16_t)(gf_u16(data + sub + 6) / 2);
            if (seg == 0 || (size_t)len < 16 + (size_t)seg * 8) return GF_ERR_FORMAT;
            for (j = 0; j < seg; j++) {
                size_t ro_pos = sub + 16 + (size_t)seg * 6 + (size_t)j * 2;
                uint16_t ro;
                if (!gf_range(ro_pos, 2, sub + len)) return GF_ERR_FORMAT;
                ro = gf_u16(data + ro_pos);
                if ((size_t)ro > (size_t)(sub + len) - ro_pos) return GF_ERR_FORMAT;
            }
            found = 1;
        } else if (format == 12 || format == 13) {
            uint32_t len;
            uint32_t groups;
            if (!gf_range(sub, 16, size)) return GF_ERR_FORMAT;
            len = gf_u32(data + sub + 4);
            if (len < 16 || !gf_range(sub, len, size) || len > cmap.len - rel) return GF_ERR_FORMAT;
            groups = gf_u32(data + sub + 12);
            if (groups > (len - 16) / 12) return GF_ERR_FORMAT;
            found = 1;
        }
    }
    return found ? GF_OK : GF_ERR_FORMAT;
}

static GFResult gf_validate_ttf(const unsigned char *data, size_t size)
{
    GFTable cmap, head, hhea, hmtx, maxp, loca, glyf;
    uint32_t version;
    uint16_t num_glyphs;
    uint16_t num_metrics;
    uint16_t loc_format;
    uint16_t i;
    uint16_t num_tables;
    uint32_t previous = 0;
    size_t need;
    if (!data || size < 12) return GF_ERR_FORMAT;
    version = gf_u32(data);
    if (version != 0x00010000u && memcmp(data, "true", 4) != 0) return GF_ERR_FORMAT;
    num_tables = gf_u16(data + 4);
    if (num_tables == 0 || num_tables > 64 || !gf_range(12, (size_t)num_tables * 16, size)) return GF_ERR_FORMAT;
    for (i = 0; i < num_tables; i++) {
        const unsigned char *rec = data + 12 + (size_t)i * 16;
        if (!gf_range(gf_u32(rec + 8), gf_u32(rec + 12), size)) return GF_ERR_FORMAT;
    }
    if (!gf_table(data, size, "cmap", &cmap) ||
        !gf_table(data, size, "head", &head) ||
        !gf_table(data, size, "hhea", &hhea) ||
        !gf_table(data, size, "hmtx", &hmtx) ||
        !gf_table(data, size, "maxp", &maxp) ||
        !gf_table(data, size, "loca", &loca) ||
        !gf_table(data, size, "glyf", &glyf)) return GF_ERR_FORMAT;
    if (head.len < 54 || maxp.len < 6 || hhea.len < 36) return GF_ERR_FORMAT;
    if (gf_u16(data + head.off + 18) == 0) return GF_ERR_FORMAT;
    loc_format = gf_u16(data + head.off + 50);
    if (loc_format > 1) return GF_ERR_FORMAT;
    num_glyphs = gf_u16(data + maxp.off + 4);
    if (num_glyphs == 0 || num_glyphs > 16384) return GF_ERR_FORMAT;
    num_metrics = gf_u16(data + hhea.off + 34);
    if (num_metrics == 0 || num_metrics > num_glyphs) return GF_ERR_FORMAT;
    need = (size_t)num_metrics * 4 + (size_t)(num_glyphs - num_metrics) * 2;
    if (hmtx.len < need) return GF_ERR_FORMAT;
    need = ((size_t)num_glyphs + 1) * (loc_format ? 4u : 2u);
    if (loca.len < need || glyf.len == 0) return GF_ERR_FORMAT;
    for (i = 0; i <= num_glyphs; i++) {
        uint32_t off = loc_format ? gf_u32(data + loca.off + (size_t)i * 4)
                                  : (uint32_t)gf_u16(data + loca.off + (size_t)i * 2) * 2;
        if (off < previous || off > glyf.len) return GF_ERR_FORMAT;
        previous = off;
    }
    return gf_validate_cmap(data, size, cmap);
}

static int gf_kern_key_compare(uint32_t a, uint32_t b)
{
    return a < b ? -1 : a > b ? 1 : 0;
}

static void gf_parse_kern(GFContext *ctx)
{
    GFTable kern;
    uint16_t n_tables;
    uint16_t i;
    if (!gf_table(ctx->font_data, ctx->font_size, "kern", &kern) || kern.len < 4) return;
    if (gf_u16(ctx->font_data + kern.off) != 0) return;
    n_tables = gf_u16(ctx->font_data + kern.off + 2);
    if (n_tables == 0 || !gf_range(kern.off + 4, (size_t)n_tables * 6, kern.off + kern.len)) return;
    for (i = 0; i < n_tables; i++) {
        size_t sub = kern.off + 4 + (size_t)i * 6;
        uint16_t length = gf_u16(ctx->font_data + sub + 2);
        uint8_t format = ctx->font_data[sub + 4];
        uint8_t coverage = ctx->font_data[sub + 5];
        uint16_t pairs;
        uint16_t j;
        if (format != 0 || !(coverage & 1) || (coverage & 6)) continue;
        if (length < 14 || !gf_range(sub, length, kern.off + kern.len)) continue;
        pairs = gf_u16(ctx->font_data + sub + 6);
        if ((size_t)length < 14 + (size_t)pairs * 6) continue;
        for (j = 0; j < pairs && ctx->kern_count < GF_MAX_KERN_PAIRS; j++) {
            const unsigned char *pair = ctx->font_data + sub + 14 + (size_t)j * 6;
            uint16_t left = gf_u16(pair);
            uint16_t right = gf_u16(pair + 2);
            int16_t value = (int16_t)gf_u16(pair + 4);
            uint32_t key = ((uint32_t)left << 16) | right;
            int pos = ctx->kern_count;
            ctx->kern_keys[pos] = key;
            ctx->kern_values[pos] = value;
            ctx->kern_count++;
        }
    }
    for (i = 1; i < (uint16_t)ctx->kern_count; i++) {
        uint32_t key = ctx->kern_keys[i];
        int16_t value = ctx->kern_values[i];
        int j = i - 1;
        while (j >= 0 && gf_kern_key_compare(ctx->kern_keys[j], key) > 0) {
            ctx->kern_keys[j + 1] = ctx->kern_keys[j];
            ctx->kern_values[j + 1] = ctx->kern_values[j];
            j--;
        }
        ctx->kern_keys[j + 1] = key;
        ctx->kern_values[j + 1] = value;
    }
}

static int16_t gf_kern_value(const GFContext *ctx, uint16_t left, uint16_t right)
{
    uint32_t key = ((uint32_t)left << 16) | right;
    int lo = 0;
    int hi = ctx->kern_count - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        int cmp = gf_kern_key_compare(ctx->kern_keys[mid], key);
        if (cmp == 0) return ctx->kern_values[mid];
        if (cmp < 0) lo = mid + 1;
        else hi = mid - 1;
    }
    return 0;
}

static int gf_codepoint_cmp(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a;
    uint32_t y = *(const uint32_t *)b;
    return x < y ? -1 : x > y ? 1 : 0;
}

static int gf_find_glyph(const GFContext *ctx, uint32_t codepoint)
{
    int lo = 0;
    int hi = ctx->glyph_count - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (ctx->codepoints[mid] == codepoint) return mid;
        if (ctx->codepoints[mid] < codepoint) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

GFResult GF_Create(GFContext **out, const void *ttf_data, size_t ttf_size,
                   int pixel_height, const uint32_t *codepoints, int count)
{
    GFContext *ctx;
    GFResult result;
    stbtt_pack_context pack;
    stbtt_pack_range range;
    int stb_codepoints[GF_MAX_GLYPHS];
    int i;
    int n = 0;
    int ascent = 0;
    int descent = 0;
    int line_gap = 0;
    if (!out) return GF_ERR_ARG;
    *out = NULL;
    if (!ttf_data || ttf_size == 0) return GF_ERR_ARG;
    if (pixel_height > 256) return GF_ERR_ARG;
    if (pixel_height <= 0) pixel_height = GF_DEFAULT_PIXEL_HEIGHT;
    result = gf_validate_ttf((const unsigned char *)ttf_data, ttf_size);
    if (result != GF_OK) return result;
    ctx = (GFContext *)calloc(1, sizeof(*ctx));
    if (!ctx) return GF_ERR_MEMORY;
    ctx->font_data = (unsigned char *)malloc(ttf_size);
    ctx->atlas = (unsigned char *)calloc(GF_ATLAS_WIDTH * GF_ATLAS_HEIGHT, 1);
    if (!ctx->font_data || !ctx->atlas) {
        GF_Destroy(ctx);
        return GF_ERR_MEMORY;
    }
    memcpy(ctx->font_data, ttf_data, ttf_size);
    ctx->font_size = ttf_size;
    ctx->pixel_height = pixel_height;
    if (!stbtt_InitFont(&ctx->info, ctx->font_data, 0)) {
        GF_Destroy(ctx);
        return GF_ERR_FORMAT;
    }
    ctx->info.userdata = ctx;
    ctx->info.kern = 0;
    ctx->info.gpos = 0;
    gf_parse_kern(ctx);
    ctx->scale = stbtt_ScaleForPixelHeight(&ctx->info, (float)pixel_height);
    stbtt_GetFontVMetrics(&ctx->info, &ascent, &descent, &line_gap);
    ctx->ascent = (float)ascent * ctx->scale;
    ctx->descent = (float)descent * ctx->scale;
    ctx->line_height = ((float)ascent - (float)descent + (float)line_gap) * ctx->scale;
    if (ctx->line_height <= 0.0f) ctx->line_height = (float)pixel_height;

    if (!codepoints || count <= 0) {
        ctx->codepoints[n++] = 0;
        for (i = 32; i <= 126; i++) ctx->codepoints[n++] = (uint32_t)i;
        for (i = 160; i <= 255; i++) ctx->codepoints[n++] = (uint32_t)i;
    } else {
        if (count > GF_MAX_GLYPHS + 1) {
            GF_Destroy(ctx);
            return GF_ERR_ATLAS_FULL;
        }
        ctx->codepoints[n++] = 0;
        for (i = 0; i < count; i++) {
            uint32_t cp = codepoints[i];
            if (cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu)) continue;
            ctx->codepoints[n++] = cp;
        }
    }
    qsort(ctx->codepoints, (size_t)n, sizeof(ctx->codepoints[0]), gf_codepoint_cmp);
    {
        int unique = 0;
        for (i = 0; i < n; i++) {
            if (unique == 0 || ctx->codepoints[i] != ctx->codepoints[unique - 1]) {
                ctx->codepoints[unique++] = ctx->codepoints[i];
            }
        }
        n = unique;
    }
    {
        int kept = 0;
        for (i = 0; i < n; i++) {
            uint32_t cp = ctx->codepoints[i];
            if (cp == 0 || stbtt_FindGlyphIndex(&ctx->info, (int)cp) != 0) {
                ctx->codepoints[kept++] = cp;
            }
        }
        n = kept;
    }
    if (n == 0 || n > GF_MAX_GLYPHS) {
        GF_Destroy(ctx);
        return GF_ERR_ATLAS_FULL;
    }
    ctx->glyph_count = n;
    memset(&pack, 0, sizeof(pack));
    if (!stbtt_PackBegin(&pack, ctx->atlas, GF_ATLAS_WIDTH, GF_ATLAS_HEIGHT,
                         GF_ATLAS_WIDTH, 1, ctx)) {
        GF_Destroy(ctx);
        return GF_ERR_MEMORY;
    }
    stbtt_PackSetSkipMissingCodepoints(&pack, 0);
    memset(&range, 0, sizeof(range));
    for (i = 0; i < n; i++) stb_codepoints[i] = (int)ctx->codepoints[i];
    range.font_size = (float)pixel_height;
    range.array_of_unicode_codepoints = stb_codepoints;
    range.num_chars = n;
    range.chardata_for_range = ctx->packed;
    if (!stbtt_PackFontRanges(&pack, ctx->font_data, 0, &range, 1)) {
        stbtt_PackEnd(&pack);
        GF_Destroy(ctx);
        return GF_ERR_ATLAS_FULL;
    }
    stbtt_PackEnd(&pack);
    for (i = 0; i < n; i++) {
        ctx->glyph_ids[i] = (uint16_t)stbtt_FindGlyphIndex(&ctx->info, (int)ctx->codepoints[i]);
    }
    *out = ctx;
    return GF_OK;
}

void GF_Destroy(GFContext *ctx)
{
    if (!ctx) return;
    free(ctx->font_data);
    free(ctx->atlas);
    free(ctx);
}

int GF_GlyphCount(const GFContext *ctx)
{
    return ctx ? ctx->glyph_count : 0;
}

int GF_GetGlyph(const GFContext *ctx, uint32_t codepoint, GFGlyphPlacement *out)
{
    int index;
    const stbtt_packedchar *p;
    if (!ctx || !out) return -1;
    index = gf_find_glyph(ctx, codepoint);
    if (index < 0) return 0;
    p = &ctx->packed[index];
    memset(out, 0, sizeof(*out));
    out->codepoint = codepoint;
    out->advance = p->xadvance;
    out->atlas_x = p->x0;
    out->atlas_y = p->y0;
    out->width = p->x1 - p->x0;
    out->height = p->y1 - p->y0;
    return 1;
}

const unsigned char *GF_Atlas(const GFContext *ctx, int *w, int *h)
{
    if (!ctx) return NULL;
    if (w) *w = GF_ATLAS_WIDTH;
    if (h) *h = GF_ATLAS_HEIGHT;
    return ctx->atlas;
}

float GF_Ascent(const GFContext *ctx)
{
    return ctx ? ctx->ascent : 0.0f;
}

float GF_Descent(const GFContext *ctx)
{
    return ctx ? ctx->descent : 0.0f;
}

float GF_LineHeight(const GFContext *ctx)
{
    return ctx ? ctx->line_height : 0.0f;
}

typedef struct {
    const GFContext *ctx;
    const unsigned char *text;
    size_t len;
    size_t pos;
    float start_x;
    float pen_x;
    float baseline;
    float spacing;
    float max_width;
    uint16_t previous_glyph;
    int have_previous;
    int glyphs_on_line;
    int lines;
    int saw_any;
} GFItera;

static uint32_t gf_utf8_next(GFItera *it, int *eof)
{
    const unsigned char *s = it->text;
    size_t p = it->pos;
    unsigned char a;
    uint32_t cp = '?';
    size_t need = 1;
    *eof = 0;
    if (p >= it->len) {
        *eof = 1;
        return 0;
    }
    a = s[p];
    if (a < 0x80) {
        cp = a;
    } else if (a >= 0xC2 && a <= 0xDF && p + 1 < it->len && (s[p + 1] & 0xC0) == 0x80) {
        cp = ((uint32_t)(a & 0x1F) << 6) | (uint32_t)(s[p + 1] & 0x3F);
        need = 2;
    } else if (a >= 0xE0 && a <= 0xEF && p + 2 < it->len &&
               (s[p + 1] & 0xC0) == 0x80 && (s[p + 2] & 0xC0) == 0x80 &&
               !(a == 0xE0 && s[p + 1] < 0xA0) &&
               !(a == 0xED && s[p + 1] >= 0xA0)) {
        cp = ((uint32_t)(a & 0x0F) << 12) | ((uint32_t)(s[p + 1] & 0x3F) << 6) |
             (uint32_t)(s[p + 2] & 0x3F);
        need = 3;
    } else if (a >= 0xF0 && a <= 0xF4 && p + 3 < it->len &&
               (s[p + 1] & 0xC0) == 0x80 && (s[p + 2] & 0xC0) == 0x80 &&
               (s[p + 3] & 0xC0) == 0x80 &&
               !(a == 0xF0 && s[p + 1] < 0x90) &&
               !(a == 0xF4 && s[p + 1] >= 0x90)) {
        cp = ((uint32_t)(a & 0x07) << 18) | ((uint32_t)(s[p + 1] & 0x3F) << 12) |
             ((uint32_t)(s[p + 2] & 0x3F) << 6) | (uint32_t)(s[p + 3] & 0x3F);
        need = 4;
    }
    it->pos = p + need;
    it->saw_any = 1;
    return cp;
}

static void gf_itera_init(GFItera *it, const GFContext *ctx, const char *text,
                          float x, float baseline, float spacing)
{
    memset(it, 0, sizeof(*it));
    it->ctx = ctx;
    it->text = (const unsigned char *)text;
    it->len = strlen(text);
    it->start_x = x;
    it->pen_x = x;
    it->baseline = baseline;
    it->spacing = spacing;
    it->lines = 1;
}

static int gf_next_placement(GFItera *it, GFGlyphPlacement *out)
{
    for (;;) {
        int eof;
        uint32_t cp = gf_utf8_next(it, &eof);
        int index;
        uint16_t glyph;
        const stbtt_packedchar *p;
        float kern = 0.0f;
        if (eof) return 0;
        if (cp == '\n') {
            it->pen_x = it->start_x;
            it->baseline += it->ctx->line_height;
            it->previous_glyph = 0;
            it->have_previous = 0;
            it->glyphs_on_line = 0;
            it->lines++;
            continue;
        }
        index = gf_find_glyph(it->ctx, cp);
        if (index < 0) index = 0;
        glyph = it->ctx->glyph_ids[index];
        p = &it->ctx->packed[index];
        if (it->have_previous) {
            kern = (float)gf_kern_value(it->ctx, it->previous_glyph, glyph) * it->ctx->scale;
        }
        if (it->glyphs_on_line > 0) it->pen_x += it->spacing;
        it->pen_x += kern;
        out->codepoint = cp;
        out->x = it->pen_x + p->xoff;
        out->y = it->baseline + p->yoff;
        out->kern = kern;
        out->advance = p->xadvance;
        out->atlas_x = p->x0;
        out->atlas_y = p->y0;
        out->width = p->x1 - p->x0;
        out->height = p->y1 - p->y0;
        it->pen_x += p->xadvance;
        if (it->pen_x > it->max_width) it->max_width = it->pen_x;
        it->previous_glyph = glyph;
        it->have_previous = 1;
        it->glyphs_on_line++;
        return 1;
    }
}

int GF_MeasureUtf8(const GFContext *ctx, const char *text, float spacing,
                   float *width, float *height)
{
    GFItera it;
    GFGlyphPlacement p;
    if (!ctx || !text) return -1;
    gf_itera_init(&it, ctx, text, 0.0f, 0.0f, spacing);
    while (gf_next_placement(&it, &p)) {
    }
    if (width) *width = it.saw_any ? it.max_width : 0.0f;
    if (height) *height = it.saw_any ? ctx->ascent - ctx->descent +
                                      (float)(it.lines - 1) * ctx->line_height : 0.0f;
    return 0;
}

int GF_LayoutUtf8(const GFContext *ctx, const char *text,
                  float x, float baseline_y, float spacing,
                  GFGlyphPlacement *out, int cap)
{
    GFItera it;
    GFGlyphPlacement p;
    int total = 0;
    if (!ctx || !text || cap < 0 || (!out && cap > 0)) return -1;
    gf_itera_init(&it, ctx, text, x, baseline_y, spacing);
    while (gf_next_placement(&it, &p)) {
        if (out && total < cap) out[total] = p;
        total++;
    }
    return total;
}

void GF_DrawUtf8(const GFContext *ctx, const char *text,
                 float x, float baseline_y, float spacing,
                 unsigned char *target, int target_w, int target_h,
                 unsigned char alpha)
{
    GFItera it;
    GFGlyphPlacement p;
    if (!ctx || !text || !target || target_w <= 0 || target_h <= 0 || alpha == 0) return;
    gf_itera_init(&it, ctx, text, x, baseline_y, spacing);
    while (gf_next_placement(&it, &p)) {
        int dx = (int)floorf(p.x);
        int dy = (int)floorf(p.y);
        int gx;
        int gy;
        for (gy = 0; gy < p.height; gy++) {
            int y = dy + gy;
            if (y < 0 || y >= target_h) continue;
            for (gx = 0; gx < p.width; gx++) {
                int xpos = dx + gx;
                int a;
                int effective;
                size_t dst;
                if (xpos < 0 || xpos >= target_w) continue;
                a = ctx->atlas[(size_t)(p.atlas_y + gy) * GF_ATLAS_WIDTH + p.atlas_x + gx];
                if (!a) continue;
                effective = (a * (int)alpha + 127) / 255;
                dst = (size_t)y * (size_t)target_w + (size_t)xpos;
                target[dst] = (unsigned char)((target[dst] * (255 - effective) +
                                               255 * effective + 127) / 255);
            }
        }
    }
}
