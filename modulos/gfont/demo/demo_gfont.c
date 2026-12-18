#include "../src/gfont.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 640
#define H 360

static unsigned char fb1[W * H * 3];
static unsigned char fb2[W * H * 3];
static unsigned char text_mask[W * H];
static uint32_t crc_tab[256];

static uint32_t crc32_buf(const unsigned char *buf, size_t len)
{
    uint32_t c = 0xFFFFFFFFu;
    size_t i;
    for (i = 0; i < len; i++) c = crc_tab[(c ^ buf[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static uint32_t adler32_buf(const unsigned char *buf, size_t len)
{
    uint32_t a = 1;
    uint32_t b = 0;
    size_t i;
    for (i = 0; i < len; i++) {
        a = (a + buf[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

static void be32(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v >> 24);
    p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8);
    p[3] = (unsigned char)v;
}

static void crc_init(void)
{
    uint32_t n;
    for (n = 0; n < 256; n++) {
        uint32_t c = n;
        int k;
        for (k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crc_tab[n] = c;
    }
}

static int write_png(const char *path, const unsigned char *rgb)
{
    static unsigned char raw[H * (1 + W * 3)];
    static unsigned char idat[2 + 16 * 6 + H * (1 + W * 3) + 4];
    static unsigned char crc_tmp[4 + 2 + 16 * 6 + H * (1 + W * 3) + 4];
    FILE *f;
    size_t raw_len = (size_t)H * (1 + (size_t)W * 3);
    size_t blocks = (raw_len + 65534) / 65535;
    size_t idat_len = 2 + blocks * 5 + raw_len + 4;
    size_t pos = 2;
    size_t src = 0;
    int y;
    unsigned char head[13];
    unsigned char chunk[32];
    crc_init();
    for (y = 0; y < H; y++) {
        unsigned char *row = raw + (size_t)y * (1 + (size_t)W * 3);
        row[0] = 0;
        memcpy(row + 1, rgb + (size_t)y * W * 3, (size_t)W * 3);
    }
    idat[0] = 0x78;
    idat[1] = 0x01;
    while (src < raw_len) {
        size_t n = raw_len - src;
        int last;
        if (n > 65535) n = 65535;
        last = src + n == raw_len;
        idat[pos++] = (unsigned char)(last ? 1 : 0);
        idat[pos++] = (unsigned char)(n & 0xFF);
        idat[pos++] = (unsigned char)((n >> 8) & 0xFF);
        idat[pos++] = (unsigned char)((~n) & 0xFF);
        idat[pos++] = (unsigned char)((~n >> 8) & 0xFF);
        memcpy(idat + pos, raw + src, n);
        pos += n;
        src += n;
    }
    be32(idat + pos, adler32_buf(raw, raw_len));
    pos += 4;
    f = fopen(path, "wb");
    if (!f) return -1;
    {
        static const unsigned char signature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
        fwrite(signature, 1, 8, f);
    }
    be32(head, (uint32_t)W);
    be32(head + 4, (uint32_t)H);
    head[8] = 8;
    head[9] = 2;
    head[10] = head[11] = head[12] = 0;
    be32(chunk, 13);
    memcpy(chunk + 4, "IHDR", 4);
    memcpy(chunk + 8, head, 13);
    be32(chunk + 21, crc32_buf(chunk + 4, 17));
    fwrite(chunk, 1, 25, f);
    memcpy(crc_tmp, "IDAT", 4);
    memcpy(crc_tmp + 4, idat, idat_len);
    be32(chunk, (uint32_t)idat_len);
    memcpy(chunk + 4, "IDAT", 4);
    fwrite(chunk, 1, 8, f);
    fwrite(idat, 1, idat_len, f);
    be32(chunk, crc32_buf(crc_tmp, 4 + idat_len));
    fwrite(chunk, 1, 4, f);
    be32(chunk, 0);
    memcpy(chunk + 4, "IEND", 4);
    be32(chunk + 8, crc32_buf(chunk + 4, 4));
    fwrite(chunk, 1, 12, f);
    fclose(f);
    return 0;
}

static uint64_t fnv64(const void *data, size_t n)
{
    const unsigned char *p = (const unsigned char *)data;
    uint64_t h = 1469598103934665603ull;
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}

static int load_font(unsigned char **data, size_t *size)
{
    FILE *f = fopen("tests/assets/test.ttf", "rb");
    long n;
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    *data = (unsigned char *)malloc((size_t)n);
    if (!*data || fread(*data, 1, (size_t)n, f) != (size_t)n) {
        free(*data);
        fclose(f);
        return -1;
    }
    fclose(f);
    *size = (size_t)n;
    return 0;
}

static int headless(GFContext *a, GFContext *b)
{
    GFGlyphPlacement p[16] = {{0}};
    static unsigned char target[128 * 64];
    float w = 0.0f;
    float h = 0.0f;
    int failures = 0;
    int n;
    size_t i;
    int nonzero = 0;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "falla: %s\n", #c); failures++; } } while (0)
    CHECK(GF_GlyphCount(a) > 90);
    n = GF_LayoutUtf8(a, "AB", 0, 32, 0, p, 16);
    CHECK(n == 2);
    CHECK(fabsf(p[1].kern + 3.84f) < 0.001f);
    n = GF_LayoutUtf8(a, "\xC3\x81", 0, 32, 0, p, 16);
    CHECK(n == 1 && p[0].codepoint == 0xC1);
    n = GF_LayoutUtf8(a, "\xC0\xAF", 0, 32, 0, p, 16);
    CHECK(n == 2 && p[0].codepoint == '?' && p[1].codepoint == '?');
    CHECK(GF_MeasureUtf8(a, "A\nB", 0, &w, &h) == 0);
    CHECK(fabsf(w - 22.4f) < 0.001f && fabsf(h - 64.0f) < 0.001f);
    memset(target, 0, sizeof(target));
    GF_DrawUtf8(a, "A", 0, 32, 0, target, 128, 64, 255);
    for (i = 0; i < sizeof(target); i++) if (target[i]) nonzero++;
    CHECK(nonzero > 20);
    CHECK(fnv64(GF_Atlas(a, NULL, NULL), GF_ATLAS_WIDTH * GF_ATLAS_HEIGHT) ==
          fnv64(GF_Atlas(b, NULL, NULL), GF_ATLAS_WIDTH * GF_ATLAS_HEIGHT));
    memset(p, 0, sizeof(p));
    n = GF_LayoutUtf8(a, "AB", 0, 32, 0, p, 1);
    CHECK(n == 2 && p[0].codepoint == 'A');
#undef CHECK
    return failures ? 0 : 1;
}

static void composite(unsigned char *rgb, const unsigned char *mask,
                      int r, int g, int b)
{
    int i;
    for (i = 0; i < W * H; i++) {
        int a = mask[i];
        size_t o = (size_t)i * 3;
        rgb[o] = (unsigned char)((rgb[o] * (255 - a) + r * a + 127) / 255);
        rgb[o + 1] = (unsigned char)((rgb[o + 1] * (255 - a) + g * a + 127) / 255);
        rgb[o + 2] = (unsigned char)((rgb[o + 2] * (255 - a) + b * a + 127) / 255);
    }
}

static void render(GFContext *ctx, unsigned char *rgb)
{
    const unsigned char *atlas = GF_Atlas(ctx, NULL, NULL);
    float ascent = GF_Ascent(ctx);
    int i;
    int x;
    int y;
    for (i = 0; i < W * H; i++) {
        rgb[i * 3] = 12;
        rgb[i * 3 + 1] = 16;
        rgb[i * 3 + 2] = 24;
    }
    memset(text_mask, 0, sizeof(text_mask));
    GF_DrawUtf8(ctx, "ProtoLab", 24, 24 + ascent, 0.5f, text_mask, W, H, 255);
    GF_DrawUtf8(ctx, "gfont U-13", 24, 64 + ascent, 0.5f, text_mask, W, H, 255);
    GF_DrawUtf8(ctx, "UTF-8: \xC3\x81 \xC3\xB1 \xC3\xB3 \xCE\xA9", 24, 104 + ascent,
                0.5f, text_mask, W, H, 255);
    GF_DrawUtf8(ctx, "Kerning AB", 24, 144 + ascent, 0.5f, text_mask, W, H, 255);
    composite(rgb, text_mask, 235, 235, 235);
    for (y = 0; y < 256; y++) {
        for (x = 0; x < 256; x++) {
            int a = atlas[(size_t)y * GF_ATLAS_WIDTH + x];
            size_t o = ((size_t)(y + 40) * W + (size_t)(x + 340)) * 3;
            rgb[o] = (unsigned char)((rgb[o] * (255 - a) + 70 * a + 127) / 255);
            rgb[o + 1] = (unsigned char)((rgb[o + 1] * (255 - a) + 220 * a + 127) / 255);
            rgb[o + 2] = (unsigned char)((rgb[o + 2] * (255 - a) + 140 * a + 127) / 255);
        }
    }
}

int main(int argc, char **argv)
{
    unsigned char *data = NULL;
    size_t size = 0;
    GFContext *a = NULL;
    GFContext *b = NULL;
    int shot = 0;
    const char *path = "demo/captura_final.png";
    int ok;
    if (argc == 3 && strcmp(argv[1], "--shot") == 0) {
        shot = 1;
        path = argv[2];
    } else if (argc != 1 && !(argc == 2 && strcmp(argv[1], "--auto") == 0)) {
        fprintf(stderr, "uso: %s [--auto | --shot ruta.png]\n", argv[0]);
        return 2;
    }
    if (load_font(&data, &size) != 0) return 3;
    if (GF_Create(&a, data, size, 32, NULL, 0) != GF_OK ||
        GF_Create(&b, data, size, 32, NULL, 0) != GF_OK) {
        free(data);
        GF_Destroy(a);
        GF_Destroy(b);
        return 3;
    }
    free(data);
    ok = headless(a, b);
    if (!ok) {
        GF_Destroy(a);
        GF_Destroy(b);
        return 4;
    }
    if (shot) {
        render(a, fb1);
        render(b, fb2);
        if (memcmp(fb1, fb2, sizeof(fb1)) != 0) {
            fprintf(stderr, "H2 fallo: renders difieren\n");
            GF_Destroy(a);
            GF_Destroy(b);
            return 5;
        }
        if (write_png(path, fb1) != 0) {
            GF_Destroy(a);
            GF_Destroy(b);
            return 6;
        }
        printf("captura: %s (H2 x2 identica)\n", path);
    }
    printf("DEMO_OK: 10/10 fases\n");
    GF_Destroy(a);
    GF_Destroy(b);
    return 0;
}
