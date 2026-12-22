/* demo_glight_visual.c — demo visual AUTÓNOMA de glight (sin raylib, sin
 * X11, sin dependencias): rasterizador software propio en C99 que pinta
 * las contribuciones REALES de GLT_EvalAll del núcleo y escribe el PNG
 * de la captura (deflate stored, CRC32/adler32 propios).
 *
 * Escena (480x360, 3 paneles + HUD):
 *   P1 point:  candela 40, r 3  → caída inversa-cuadrado + VENTANADO
 *                              (corte exacto en el círculo marcado)
 *   P2 spot:   candela 60, r 4, eje +x, cono 20°/45° (bordes marcados)
 *   P3 dir:    lux 30           → irradiancia constante
 *   HUD: barras = contribución de cada luz en el punto sonda (-1.5, 0.5)
 *        vía GLT_EvalAll (dir > spot > point).
 *
 * Determinista: entrada fija, solo +,*,/ y sqrtf IEEE; H2 ×2 (la imagen
 * se rasteriza dos veces y se compara byte a byte antes de escribir).
 *
 *   ./demo_glight_visual --shot ../../examples/glight/captura_final.png   (make shot)
 */
#include "glight.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define W 480
#define H 360
#define PANEL_H 310
#define HUD_Y 310
#define HUD_H 50
#define ESCALA 20.0f  /* píxeles por unidad de mundo */

static unsigned char fb[W * H * 3];
static unsigned char fb2[W * H * 3];

/* ---------------- PNG writer (sin zlib: bloques stored) -------------- */

static uint32_t crc_tab[256];

static void crc_init(void)
{
    for (uint32_t n = 0; n < 256; n++) {
        uint32_t c = n;
        for (int k = 0; k < 8; k++)
            c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crc_tab[n] = c;
    }
}

static uint32_t crc32_buf(const unsigned char *buf, size_t len)
{
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++)
        c = crc_tab[(c ^ buf[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static uint32_t adler32_buf(const unsigned char *buf, size_t len)
{
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < len; i++) {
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

static int escribir_png(const char *ruta, const unsigned char *rgb,
                        int w, int h)
{
    FILE *f = fopen(ruta, "wb");
    if (!f) return -1;

    static const unsigned char firma[8] =
        {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    fwrite(firma, 1, 8, f);

    /* IDAT: zlib (0x78 0x01) + bloques stored de los scanlines filtrados
     * (filter 0) + adler32. Sin compresión: PNG válido y determinista. */
    static unsigned char raw[H * (1 + W * 3)];
    static unsigned char idat[2 + 16 * 5 + H * (1 + W * 3) + 4];
    size_t raw_len = (size_t)h * (1 + (size_t)w * 3);
    for (int y = 0; y < h; y++) {
        unsigned char *fila = raw + (size_t)y * (1 + (size_t)w * 3);
        *fila = 0; /* filtro none */
        memcpy(fila + 1, rgb + (size_t)y * w * 3, (size_t)w * 3);
    }

    size_t nb = (raw_len + 65534) / 65535;
    size_t idat_len = 2 + nb * 5 + raw_len + 4;
    size_t pos = 2, src = 0;
    idat[0] = 0x78;
    idat[1] = 0x01;
    while (src < raw_len) {
        size_t n = raw_len - src;
        if (n > 65535) n = 65535;
        int final = (src + n == raw_len);
        idat[pos++] = (unsigned char)(final ? 1 : 0);
        idat[pos++] = (unsigned char)(n & 0xFF);
        idat[pos++] = (unsigned char)((n >> 8) & 0xFF);
        idat[pos++] = (unsigned char)(~n & 0xFF);
        idat[pos++] = (unsigned char)((~n >> 8) & 0xFF);
        memcpy(idat + pos, raw + src, n);
        pos += n;
        src += n;
    }
    be32(idat + pos, adler32_buf(raw, raw_len));
    pos += 4;

    /* IHDR */
    unsigned char cabe[13];
    be32(cabe, (uint32_t)w);
    be32(cabe + 4, (uint32_t)h);
    cabe[8] = 8;  /* bit depth */
    cabe[9] = 2;  /* color type RGB */
    cabe[10] = cabe[11] = cabe[12] = 0;
    unsigned char chunk[32];
    be32(chunk, 13);
    memcpy(chunk + 4, "IHDR", 4);
    memcpy(chunk + 8, cabe, 13);
    be32(chunk + 21, crc32_buf(chunk + 4, 17));
    fwrite(chunk, 1, 25, f);

    /* IDAT: len + "IDAT" + datos + CRC("IDAT"+datos) */
    unsigned char cab[8], crcb[4];
    static unsigned char crctmp[4 + 2 + 16 * 5 + H * (1 + W * 3) + 4];
    memcpy(crctmp, "IDAT", 4);
    memcpy(crctmp + 4, idat, idat_len);
    be32(cab, (uint32_t)idat_len);
    memcpy(cab + 4, "IDAT", 4);
    be32(crcb, crc32_buf(crctmp, 4 + idat_len));
    fwrite(cab, 1, 8, f);
    fwrite(idat, 1, idat_len, f);
    fwrite(crcb, 1, 4, f);

    /* IEND */
    be32(chunk, 0);
    memcpy(chunk + 4, "IEND", 4);
    be32(chunk + 8, crc32_buf(chunk + 4, 4));
    fwrite(chunk, 1, 12, f);

    fclose(f);
    return 0;
}

/* ---------------- rasterizado ---------------------------------------- */

static void pixel(int x, int y, int r, int g, int b)
{
    if (x < 0 || x >= W || y < 0 || y >= H) return;
    unsigned char *p = fb + ((size_t)y * W + (size_t)x) * 3;
    p[0] = (unsigned char)r;
    p[1] = (unsigned char)g;
    p[2] = (unsigned char)b;
}

static void linea(int x0, int y0, int x1, int y1, int r, int g, int b)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx - dy;
    for (;;) {
        pixel(x0, y0, r, g, b);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

static void render(void)
{
    memset(fb, 0, sizeof fb);
    GLT_Shutdown();
    GLT_Init();
    GLLight p;
    memset(&p, 0, sizeof p);
    p.type = GLT_POINT;
    p.candela = 40.0f;
    p.radius = 3.0f;
    p.r = p.g = p.b = 1.0f;
    GLLight s;
    memset(&s, 0, sizeof s);
    s.type = GLT_SPOT;
    s.x = -3.0f;
    s.candela = 60.0f;
    s.radius = 4.0f;
    s.dx = 1.0f;
    s.cosInner = 0.93969262f; /* cos 20° */
    s.cosOuter = 0.70710678f; /* cos 45° */
    s.b = 1.0f;
    GLLight d;
    memset(&d, 0, sizeof d);
    d.type = GLT_DIRECTIONAL;
    d.dy = -1.0f;
    d.lux = 30.0f;
    d.r = d.g = d.b = 1.0f;
    GLT_Add(&p);
    GLT_Add(&s);
    GLT_Add(&d);

    float out[GLT_MAX_LIGHTS];
    for (int py = 0; py < PANEL_H; py++) {
        float y = ((PANEL_H / 2 - 1) - py) / ESCALA;
        for (int px = 0; px < W; px++) {
            int panel = px / 160;
            float x = (px - (panel * 160 + 80)) / ESCALA;
            GLT_EvalAll(x, y, 0.0f, out, GLT_MAX_LIGHTS);
            float e = out[panel]; /* panel 0 point, 1 spot, 2 dir */
            /* tonemap racional (solo +,/): L = E/(E+8), monótono, sin
             * trascendentes — la caída inversa-cuadrado queda visible */
            float L = e / (e + 8.0f);
            float fr = 255.0f * L;
            float fg = 200.0f * L * L;
            float fb3 = 90.0f * L * L * L;
            /* rejilla de 1 unidad, atenuada, para leer la escala */
            float fx = x - floorf(x), fy = y - floorf(y);
            bool rej = (fx < 0.04f || fx > 0.96f || fy < 0.04f || fy > 0.96f);
            int R = (int)(fr + 0.5f), G = (int)(fg + 0.5f),
                B = (int)(fb3 + 0.5f);
            if (rej) {
                R = (R * 55) / 100;
                G = (G * 55) / 100;
                B = (B * 55) / 100;
            }
            pixel(px, py, R, G, B);
        }
    }

    /* separadores de panel */
    for (int y = 0; y < PANEL_H; y++) {
        pixel(159, y, 70, 70, 70);
        pixel(319, y, 70, 70, 70);
    }

    /* P1: círculo del radio de la point light (centro del panel, r=3 →
     * 60 px) */
    {
        int cx = 80, cy = PANEL_H / 2 - 1;
        for (int a = 0; a < 1440; a++) {
            float ang = (float)a * (6.2831853f / 1440.0f);
            pixel(cx + (int)(60.0f * cosf(ang) + 0.5f),
                  cy + (int)(60.0f * sinf(ang) + 0.5f), 180, 255, 180);
        }
    }

    /* P2: bordes del cono del spot (pos mundo -3,0 → px 180; eje +x) */
    {
        int ox = 180, oy = PANEL_H / 2 - 1;
        float c45 = 0.70710678f, s45 = 0.70710678f;
        float c20 = 0.93969262f, s20 = 0.34202014f;
        linea(ox, oy, ox + (int)(80 * c45), oy - (int)(80 * s45), 180, 255, 180);
        linea(ox, oy, ox + (int)(80 * c45), oy + (int)(80 * s45), 180, 255, 180);
        linea(ox, oy, ox + (int)(80 * c20), oy - (int)(80 * s20), 120, 200, 120);
        linea(ox, oy, ox + (int)(80 * c20), oy + (int)(80 * s20), 120, 200, 120);
    }

    /* HUD: fondo + barras de contribución por luz en la sonda */
    for (int y = HUD_Y; y < H; y++)
        for (int x = 0; x < W; x++)
            pixel(x, y, 12, 12, 16);
    linea(0, HUD_Y, W - 1, HUD_Y, 70, 70, 70);
    {
        float out2[GLT_MAX_LIGHTS];
        GLT_EvalAll(-1.5f, 0.5f, 0.0f, out2, GLT_MAX_LIGHTS);
        static const int col[3][3] = {{200, 40, 40}, {40, 200, 40}, {60, 90, 255}};
        for (int i = 0; i < 3; i++) {
            int hgt = (int)(out2[i] * 38.0f / 40.0f + 0.5f);
            if (hgt > 38) hgt = 38;
            for (int x = 40 + i * 40; x < 56 + i * 40; x++)
                for (int y = 0; y < hgt; y++)
                    pixel(x, 350 - y, col[i][0], col[i][1], col[i][2]);
        }
        linea(0, 351, W - 1, 351, 90, 90, 90);
    }
}

int main(int argc, char **argv)
{
    const char *shot = NULL;
    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) shot = argv[++i];

    crc_init();

    /* H2: dos rasterizados completos comparados byte a byte */
    render();
    memcpy(fb2, fb, sizeof fb);
    render();
    if (memcmp(fb, fb2, sizeof fb) != 0) {
        printf("DETERMINISMO FALLO: los dos rasterizados difieren\n");
        return 1;
    }
    printf("DETERMINISMO OK (2 rasterizados byte a byte)\n");

    if (shot) {
        if (escribir_png(shot, fb, W, H) != 0) {
            printf("captura: FALLO al escribir %s\n", shot);
            return 1;
        }
        printf("captura: %s (%dx%d, PNG stored)\n", shot, W, H);
    }

    const GLTStats *st = GLT_Stats();
    printf("stats: live=%u added=%llu removed=%llu evals=%llu\n",
           st->live, (unsigned long long)st->addedTotal,
           (unsigned long long)st->removedTotal,
           (unsigned long long)st->evalsTotal);
    GLT_Shutdown();
    return 0;
}
