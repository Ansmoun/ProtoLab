#include "gdemo.h"

#include <stdio.h>
#include <string.h>

#define DW 160
#define DH 120
#define RAW_CAP (DH * (1 + DW * 3))

typedef struct Canvas {
    uint8_t rgb[DW * DH * 3];
} Canvas;

typedef struct DemoUser {
    Canvas *canvas;
    int scene;
} DemoUser;

static Canvas g_canvas;
static uint8_t g_raw[RAW_CAP];
static uint8_t g_z[RAW_CAP + 64];

static void clear_canvas(uint8_t r, uint8_t g, uint8_t b)
{
    size_t i;
    for (i = 0; i < DW * DH; i++) {
        g_canvas.rgb[i * 3] = r;
        g_canvas.rgb[i * 3 + 1] = g;
        g_canvas.rgb[i * 3 + 2] = b;
    }
}

static void fill_rect(int x, int y, int w, int h,
                      uint8_t r, uint8_t g, uint8_t b)
{
    int yy;
    int xx;
    for (yy = y; yy < y + h; yy++) {
        if (yy < 0 || yy >= DH) continue;
        for (xx = x; xx < x + w; xx++) {
            size_t o;
            if (xx < 0 || xx >= DW) continue;
            o = ((size_t)yy * DW + (size_t)xx) * 3;
            g_canvas.rgb[o] = r;
            g_canvas.rgb[o + 1] = g;
            g_canvas.rgb[o + 2] = b;
        }
    }
}

static int demo_cb(GDMEvent event, uint32_t step, void *user)
{
    DemoUser *u = (DemoUser *)user;
    (void)u->canvas;
    if (event == GDM_EVENT_INIT) {
        if (u->scene == 0) {
            clear_canvas(18, 24, 38);
        } else {
            fill_rect(0, 0, DW, 8, 40, 60, 90);
        }
    } else if (event == GDM_EVENT_STEP) {
        int x = 8 + u->scene * 36 + (int)step * 8;
        int y = 30 + u->scene * 24;
        if (u->scene == 0) {
            fill_rect(x, y, 20, 20, 220, 80, 60);
        } else {
            fill_rect(x, y, 20, 20, 60, 200, 120);
        }
    }
    return 0;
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
    static const char *names[2] = {"base", "overlay"};
    static const uint32_t steps[2] = {4, 3};
    static DemoUser users[2];
    GDMSceneDef def;
    char log1[GDM_LOG_CAP];
    char log2[GDM_LOG_CAP];
    int n1;
    int n2;
    int i;

    if (GDM_Init() != GDM_OK) return 2;
    for (i = 0; i < 2; i++) {
        users[i].canvas = &g_canvas;
        users[i].scene = i;
        def.name = names[i];
        def.steps = steps[i];
        def.callback = demo_cb;
        def.user = &users[i];
        if (GDM_AddScene(&def) != GDM_OK) {
            GDM_Shutdown();
            return 3;
        }
    }
    if (GDM_ParseArgs(argc, argv) != GDM_OK) {
        fprintf(stderr, "gdemo demo: argumentos invalidos\n");
        GDM_Shutdown();
        return 2;
    }
    if (GDM_GetMode() == GDM_MODE_LIST) {
        char list[4096];
        int n = GDM_List(list, sizeof list);
        if (n > 0 && fwrite(list, 1, (size_t)n, stdout) != (size_t)n) {
            GDM_Shutdown();
            return 4;
        }
        GDM_Shutdown();
        return 0;
    }
    if (GDM_Run() != GDM_OK) {
        GDM_Shutdown();
        return 5;
    }
    n1 = GDM_Log(log1, sizeof log1);
    if (GDM_Run() != GDM_OK) {
        GDM_Shutdown();
        return 5;
    }
    n2 = GDM_Log(log2, sizeof log2);
    if (n1 != n2 || memcmp(log1, log2, (size_t)n1) != 0) {
        fprintf(stderr, "gdemo demo: determinismo H2 fallo\n");
        GDM_Shutdown();
        return 6;
    }
    if (GDM_GetMode() == GDM_MODE_SHOT) {
        const char *path = GDM_GetShotPath();
        if (!path || write_png(path) != 0) {
            fprintf(stderr, "gdemo demo: no se pudo escribir la captura\n");
            GDM_Shutdown();
            return 7;
        }
    } else if (n1 > 0 && fwrite(log1, 1, (size_t)n1, stdout) != (size_t)n1) {
        GDM_Shutdown();
        return 4;
    }
    if (GDM_GetMode() == GDM_MODE_AUTO) {
        char profile[4096];
        int pn = GDM_Profile(profile, sizeof profile);
        if (pn > 0 && fwrite(profile, 1, (size_t)pn, stdout) != (size_t)pn) {
            GDM_Shutdown();
            return 4;
        }
    }
    GDM_Shutdown();
    return 0;
}
