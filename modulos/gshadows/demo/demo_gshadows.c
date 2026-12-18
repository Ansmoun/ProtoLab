#include "gshadows.h"

#include <stdio.h>
#include <string.h>

#define DW 160
#define DH 120
#define RAW_CAP (DH * (1 + DW * 3))

typedef struct Canvas {
    uint8_t rgb[DW * DH * 3];
} Canvas;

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

static void world_to_canvas(float x, float y, int *px, int *py)
{
    *px = (int)((x + 2.0f) / 4.0f * DW);
    *py = (int)((2.0f - y) / 4.0f * DH);
}

static void fill_world_rect(float cx, float cy, float w, float h,
                            uint8_t r, uint8_t g, uint8_t b)
{
    int x0;
    int y0;
    int x1;
    int y1;
    int px;
    int py;
    world_to_canvas(cx - w * 0.5f, cy + h * 0.5f, &x0, &y0);
    world_to_canvas(cx + w * 0.5f, cy - h * 0.5f, &x1, &y1);
    for (py = y0; py <= y1; py++) {
        for (px = x0; px <= x1; px++) set_pixel(px, py, r, g, b);
    }
}

static void render_scene(void)
{
    int px;
    int py;
    GSH_BuildAll();
    for (py = 0; py < DH; py++) {
        for (px = 0; px < DW; px++) {
            float x = -2.0f + ((float)px + 0.5f) / DW * 4.0f;
            float y = 2.0f - ((float)py + 0.5f) / DH * 4.0f;
            int test = GSH_Test(x, y, 4.0f);
            if (test == 0) {
                set_pixel(px, py, 40, 44, 58);
            } else if (test == 1) {
                set_pixel(px, py, 180, 190, 200);
            } else {
                set_pixel(px, py, 12, 16, 24);
            }
        }
    }
    fill_world_rect(-0.5f, -0.3f, 0.5f, 0.4f, 220, 80, 60);
    fill_world_rect(0.4f, 0.2f, 0.4f, 0.5f, 60, 200, 120);
}

static void add_rect(GSHTriangle *tris, int index, float cx, float cy,
                     float w, float h, float z)
{
    float x0 = cx - w * 0.5f;
    float x1 = cx + w * 0.5f;
    float y0 = cy - h * 0.5f;
    float y1 = cy + h * 0.5f;
    GSHTriangle *a = &tris[index];
    GSHTriangle *b = &tris[index + 1];
    a->v[0].x = x0;
    a->v[0].y = y0;
    a->v[0].z = z;
    a->v[1].x = x1;
    a->v[1].y = y0;
    a->v[1].z = z;
    a->v[2].x = x0;
    a->v[2].y = y1;
    a->v[2].z = z;
    b->v[0].x = x1;
    b->v[0].y = y0;
    b->v[0].z = z;
    b->v[1].x = x1;
    b->v[1].y = y1;
    b->v[1].z = z;
    b->v[2].x = x0;
    b->v[2].y = y1;
    b->v[2].z = z;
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
    GSHConfig cfg;
    GSHTriangle tris[4];
    const char *shot = NULL;
    int autoMode = 0;
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--auto") == 0) {
            autoMode = 1;
        } else if (strcmp(argv[i], "--shot") == 0 && i + 1 < argc) {
            shot = argv[++i];
        } else {
            fprintf(stderr, "gshadows demo: argumentos invalidos\n");
            return 2;
        }
    }
    if (!autoMode && !shot) autoMode = 1;
    GSH_Init();
    cfg.size = 128;
    cfg.direction.x = 0.35f;
    cfg.direction.y = 0.2f;
    cfg.direction.z = 1.0f;
    cfg.left = -2.0f;
    cfg.right = 2.0f;
    cfg.bottom = -2.0f;
    cfg.top = 2.0f;
    cfg.near = 0.0f;
    cfg.far = 10.0f;
    cfg.bias = 0.002f;
    if (GSH_Config(&cfg) != GSH_OK) return 3;
    if (GSH_SetCascadeCount(2) != GSH_OK) return 3;
    cfg.left = -4.0f;
    cfg.right = 4.0f;
    cfg.bottom = -4.0f;
    cfg.top = 4.0f;
    if (GSH_ConfigCascade(1, &cfg) != GSH_OK) return 3;
    add_rect(tris, 0, -0.5f, -0.3f, 0.5f, 0.4f, 2.0f);
    add_rect(tris, 2, 0.4f, 0.2f, 0.4f, 0.5f, 2.0f);
    if (GSH_SetTriangles(tris, 4) != GSH_OK) return 4;
    render_scene();
    g_first = g_canvas;
    render_scene();
    if (memcmp(&g_first, &g_canvas, sizeof g_canvas) != 0) {
        fprintf(stderr, "gshadows demo: H2 fallo\n");
        return 5;
    }
    if (shot) {
        if (write_png(shot) != 0) return 6;
    } else {
        const GSHStats *stats = GSH_Stats();
        const GSHStats *stats1 = GSH_StatsCascade(1);
        printf("DEMO_OK builds=%u/%u tested=%u written=%u\n",
               (unsigned)stats->builds, (unsigned)stats1->builds,
               (unsigned)stats->pixelsTested, (unsigned)stats->pixelsWritten);
    }
    GSH_Shutdown();
    return 0;
}
