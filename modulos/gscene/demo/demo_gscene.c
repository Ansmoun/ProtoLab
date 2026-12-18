#include "gscene.h"

#include <stdio.h>
#include <string.h>

#define DW 160
#define DH 120
#define RAW_CAP (DH * (1 + DW * 3))

typedef struct Canvas {
    uint8_t rgb[DW * DH * 3];
} Canvas;

typedef struct Pos {
    float x;
    float y;
} Pos;

typedef struct DrawCtx {
    Pos pos[5];
    int parents[5];
} DrawCtx;

static Canvas g_canvas;
static Canvas g_first;
static uint8_t g_raw[RAW_CAP];
static uint8_t g_z[RAW_CAP + 64];

static void set_pixel(int x, int y, uint8_t r, uint8_t g, uint8_t b)
{
    size_t o;
    if (x < 0 || x >= DW || y < 0 || y >= DH) return;
    o = ((size_t)y * DW + (size_t)x) * 3;
    g_canvas.rgb[o] = r;
    g_canvas.rgb[o + 1] = g;
    g_canvas.rgb[o + 2] = b;
}

static void fill_rect(int cx, int cy, int w, int h,
                      uint8_t r, uint8_t g, uint8_t b)
{
    int x;
    int y;
    for (y = cy - h / 2; y <= cy + h / 2; y++) {
        for (x = cx - w / 2; x <= cx + w / 2; x++) set_pixel(x, y, r, g, b);
    }
}

static void world_to_canvas(Pos p, int *px, int *py)
{
    *px = (int)((p.x + 1.5f) / 3.0f * DW);
    *py = (int)((3.0f - p.y) / 3.5f * DH);
}

static void draw_line(Pos a, Pos b, uint8_t cr, uint8_t cg, uint8_t cb)
{
    int x0;
    int y0;
    int x1;
    int y1;
    int dx;
    int dy;
    int adx;
    int ady;
    int steps;
    int i;
    world_to_canvas(a, &x0, &y0);
    world_to_canvas(b, &x1, &y1);
    dx = x1 - x0;
    dy = y1 - y0;
    adx = dx < 0 ? -dx : dx;
    ady = dy < 0 ? -dy : dy;
    steps = adx > ady ? adx : ady;
    if (steps == 0) steps = 1;
    for (i = 0; i <= steps; i++) {
        int x = x0 + dx * i / steps;
        int y = y0 + dy * i / steps;
        set_pixel(x, y, cr, cg, cb);
    }
}

static int draw_cb(int id, uint32_t depth, void *user)
{
    DrawCtx *ctx = (DrawCtx *)user;
    int px;
    int py;
    (void)depth;
    if (ctx->parents[id] >= 0) {
        draw_line(ctx->pos[ctx->parents[id]], ctx->pos[id], 200, 200, 200);
    }
    world_to_canvas(ctx->pos[id], &px, &py);
    if (id == 3) {
        fill_rect(px, py, 7, 7, 220, 80, 60);
    } else if (id == 4) {
        fill_rect(px, py, 7, 7, 60, 200, 120);
    } else if (id == 0) {
        fill_rect(px, py, 5, 5, 120, 120, 120);
    } else {
        fill_rect(px, py, 5, 5, 70, 120, 250);
    }
    return 0;
}

static GSCTransform transform_at(float x, float y, float z, float angle)
{
    GSCTransform t;
    t.position.x = x;
    t.position.y = y;
    t.position.z = z;
    t.rotation.x = 0.0f;
    t.rotation.y = 0.0f;
    t.rotation.z = angle;
    t.rotation.w = 1.0f;
    t.scale.x = 1.0f;
    t.scale.y = 1.0f;
    t.scale.z = 1.0f;
    return t;
}

static int add_node(const char *name, int parent, GSCTransform local)
{
    GSCNodeDef def;
    def.name = name;
    def.parent = parent;
    def.local = local;
    return GSC_AddNode(&def);
}

static void render_scene(void)
{
    DrawCtx ctx;
    int i;
    for (i = 0; i < DW * DH; i++) set_pixel(i % DW, i / DW, 12, 16, 24);
    for (i = 0; i < 5; i++) {
        GSCMat4 world;
        GSC_GetWorld(i, &world);
        ctx.pos[i].x = world.m[3];
        ctx.pos[i].y = world.m[7];
    }
    ctx.parents[0] = -1;
    ctx.parents[1] = 0;
    ctx.parents[2] = 1;
    ctx.parents[3] = 2;
    ctx.parents[4] = 2;
    GSC_Walk(0, draw_cb, &ctx);
}

static uint32_t crc_update(uint32_t crc, const uint8_t *data, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) {
        int bit;
        crc ^= data[i];
        for (bit = 0; bit < 8; bit++) {
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xEDB88320u : 0u);
        }
    }
    return crc;
}

static uint32_t adler32_buf(const uint8_t *data, size_t n)
{
    uint32_t a = 1;
    uint32_t b = 0;
    size_t i;
    for (i = 0; i < n; i++) {
        a = (a + data[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

static void put_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static int write_chunk(FILE *f, const char type[4],
                       const uint8_t *data, size_t n)
{
    uint8_t header[8];
    uint8_t crcBuf[4];
    uint32_t crc = 0xFFFFFFFFu;
    put_be32(header, (uint32_t)n);
    memcpy(header + 4, type, 4);
    if (fwrite(header, 1, sizeof header, f) != sizeof header) return -1;
    if (n > 0 && fwrite(data, 1, n, f) != n) return -1;
    crc = crc_update(crc, (const uint8_t *)type, 4);
    if (n > 0) crc = crc_update(crc, data, n);
    crc ^= 0xFFFFFFFFu;
    put_be32(crcBuf, crc);
    if (fwrite(crcBuf, 1, sizeof crcBuf, f) != sizeof crcBuf) return -1;
    return 0;
}

static int write_png(const char *path)
{
    static const uint8_t signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    uint8_t ihdr[13] = {0};
    FILE *f;
    size_t y;
    size_t pos = 0;
    size_t zp = 0;
    uint32_t adler;
    int rc = -1;

    for (y = 0; y < DH; y++) {
        size_t row = y * (1 + DW * 3);
        g_raw[row] = 0;
        memcpy(g_raw + row + 1, g_canvas.rgb + y * DW * 3, DW * 3);
    }
    g_z[zp++] = 0x78;
    g_z[zp++] = 0x01;
    while (pos < RAW_CAP) {
        size_t chunk = RAW_CAP - pos;
        uint16_t len;
        uint16_t nlen;
        if (chunk > 65535) chunk = 65535;
        len = (uint16_t)chunk;
        nlen = (uint16_t)~len;
        g_z[zp++] = (pos + chunk == RAW_CAP) ? 1 : 0;
        g_z[zp++] = (uint8_t)len;
        g_z[zp++] = (uint8_t)(len >> 8);
        g_z[zp++] = (uint8_t)nlen;
        g_z[zp++] = (uint8_t)(nlen >> 8);
        memcpy(g_z + zp, g_raw + pos, chunk);
        zp += chunk;
        pos += chunk;
    }
    adler = adler32_buf(g_raw, RAW_CAP);
    put_be32(g_z + zp, adler);
    zp += 4;
    put_be32(ihdr, DW);
    put_be32(ihdr + 4, DH);
    ihdr[8] = 8;
    ihdr[9] = 2;
    f = fopen(path, "wb");
    if (!f) return -1;
    if (fwrite(signature, 1, sizeof signature, f) != sizeof signature) goto done;
    if (write_chunk(f, "IHDR", ihdr, sizeof ihdr) != 0) goto done;
    if (write_chunk(f, "IDAT", g_z, zp) != 0) goto done;
    if (write_chunk(f, "IEND", (const uint8_t *)"", 0) != 0) goto done;
    rc = 0;
done:
    if (fclose(f) != 0) rc = -1;
    return rc;
}

int main(int argc, char **argv)
{
    const char *shot = NULL;
    int autoMode = 0;
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--auto") == 0) {
            autoMode = 1;
        } else if (strcmp(argv[i], "--shot") == 0 && i + 1 < argc) {
            shot = argv[++i];
        } else {
            fprintf(stderr, "gscene demo: argumentos invalidos\n");
            return 2;
        }
    }
    if (!autoMode && !shot) autoMode = 1;
    GSC_Init();
    if (add_node("root", -1, transform_at(0.0f, 0.0f, 0.0f, 0.0f)) != 0) return 3;
    if (add_node("bone", 0, transform_at(0.0f, 1.0f, 0.0f, 0.70710678f)) != 1) return 3;
    if (add_node("hand", 1, transform_at(1.0f, 0.0f, 0.0f, 0.0f)) != 2) return 3;
    if (add_node("weapon", 2, transform_at(0.0f, -0.5f, 0.0f, 0.0f)) != 3) return 3;
    if (add_node("camera", 2, transform_at(0.5f, 0.0f, 0.0f, 0.0f)) != 4) return 3;
    if (GSC_Attach(3, 2) != GSC_OK || GSC_Attach(4, 2) != GSC_OK) return 4;
    render_scene();
    g_first = g_canvas;
    render_scene();
    if (memcmp(&g_first, &g_canvas, sizeof g_canvas) != 0) {
        fprintf(stderr, "gscene demo: H2 fallo\n");
        return 5;
    }
    if (shot) {
        if (write_png(shot) != 0) return 6;
    } else {
        printf("DEMO_OK nodes=%d H2=OK\n", GSC_Count());
    }
    GSC_Shutdown();
    return 0;
}
