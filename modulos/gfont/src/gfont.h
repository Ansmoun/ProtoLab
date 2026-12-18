#ifndef GFONT_H
#define GFONT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GFONT_VERSION "gfont v0.1.0"
#define GF_MAX_GLYPHS 256
#define GF_ATLAS_WIDTH 512
#define GF_ATLAS_HEIGHT 512
#define GF_DEFAULT_PIXEL_HEIGHT 32
#define GF_MAX_KERN_PAIRS 512

typedef struct GFContext GFContext;

typedef enum {
    GF_OK = 0,
    GF_ERR_ARG,
    GF_ERR_FORMAT,
    GF_ERR_MEMORY,
    GF_ERR_ATLAS_FULL
} GFResult;

typedef struct {
    uint32_t codepoint;
    float x;
    float y;
    float kern;
    float advance;
    int atlas_x;
    int atlas_y;
    int width;
    int height;
} GFGlyphPlacement;

GFResult GF_Create(GFContext **out, const void *ttf_data, size_t ttf_size,
                   int pixel_height, const uint32_t *codepoints, int count);
void GF_Destroy(GFContext *ctx);

int GF_GlyphCount(const GFContext *ctx);
int GF_GetGlyph(const GFContext *ctx, uint32_t codepoint,
                GFGlyphPlacement *out);
const unsigned char *GF_Atlas(const GFContext *ctx, int *w, int *h);
float GF_Ascent(const GFContext *ctx);
float GF_Descent(const GFContext *ctx);
float GF_LineHeight(const GFContext *ctx);

int GF_MeasureUtf8(const GFContext *ctx, const char *text, float spacing,
                   float *width, float *height);
int GF_LayoutUtf8(const GFContext *ctx, const char *text,
                  float x, float baseline_y, float spacing,
                  GFGlyphPlacement *out, int cap);
void GF_DrawUtf8(const GFContext *ctx, const char *text,
                 float x, float baseline_y, float spacing,
                 unsigned char *target, int target_w, int target_h,
                 unsigned char alpha);

#ifdef __cplusplus
}
#endif

#endif
