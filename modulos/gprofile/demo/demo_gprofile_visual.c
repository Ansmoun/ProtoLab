/* demo_gprofile_visual.c — demo visual AUTÓNOMA de gprofile (sin raylib,
 * sin X11, sin zlib): rasterizador software propio en C99 que dibuja el
 * PERFIL REAL medido por el núcleo y escribe el PNG (deflate stored).
 *
 * Escena (480x360), reloj GUIONADO inyectado (determinista):
 *  - Izquierda: timeline de 64 "frames de juego" (sim[fisica, ia],
 *    render[hud]) — barra apilada por frame, un color por zona, altura =
 *    selfNs del frame leído de GPR_Stats.
 *  - Derecha: top-5 por selfNs (GPR_Top), barra horizontal por zona.
 *  H2 ×2: dos rasterizados comparados byte a byte antes de escribir.
 *
 *   ./demo_gprofile_visual --shot demo/captura_final.png   (make shot)
 */
#define _POSIX_C_SOURCE 199309L
#include "gprofile.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#define W 480
#define H 360
#define FRAMES 64
#define NZ 5

static unsigned char fb[W * H * 3];
static unsigned char fb2[W * H * 3];

/* reloj guionado: tabla generada una vez, determinista */
static uint64_t g_guion[FRAMES * 10];
static int g_gi;
static uint64_t guion_now(void) { return g_guion[g_gi++]; }

static void generar_guion(void)
{
    /* por frame: sim.b fis.b fis.e ia.b ia.e sim.e ren.b hud.b hud.e ren.e
     * deltas: fis 30, ia 20, sim extra 10 (self 60), hud 15, ren extra 15
     * (ren total 30, self 15) */
    int k = 0;
    for (int f = 0; f < FRAMES; f++) {
        uint64_t b = 1000ull * (uint64_t)(f + 1);
        uint64_t v[10] = {b,        b + 30,  b + 60,  b + 80,
                          b + 100,  b + 110, b + 140, b + 155,
                          b + 170,  b + 200};
        for (int i = 0; i < 10; i++) g_guion[k++] = v[i];
    }
}

/* ---------------- PNG writer (deflate stored, sin zlib) -------------- */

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

    static unsigned char raw[H * (1 + W * 3)];
    static unsigned char idat[2 + 16 * 5 + H * (1 + W * 3) + 4];
    size_t raw_len = (size_t)h * (1 + (size_t)w * 3);
    for (int y = 0; y < h; y++) {
        unsigned char *fila = raw + (size_t)y * (1 + (size_t)w * 3);
        *fila = 0;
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

    unsigned char cabe[13];
    be32(cabe, (uint32_t)w);
    be32(cabe + 4, (uint32_t)h);
    cabe[8] = 8;
    cabe[9] = 2;
    cabe[10] = cabe[11] = cabe[12] = 0;
    unsigned char chunk[32];
    be32(chunk, 13);
    memcpy(chunk + 4, "IHDR", 4);
    memcpy(chunk + 8, cabe, 13);
    be32(chunk + 21, crc32_buf(chunk + 4, 17));
    fwrite(chunk, 1, 25, f);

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

/* paleta por zona (sim, fisica, ia, render, hud) */
static const int PAL[NZ][3] = {
    {235, 80, 60},   /* sim    rojo    */
    {80, 220, 90},   /* fisica verde  */
    {70, 120, 250},  /* ia     azul   */
    {240, 210, 60},  /* render amarillo */
    {60, 230, 220},  /* hud    cian  */
};

static void render(void)
{
    memset(fb, 10, sizeof fb);
    crc_init();

    GPR_Shutdown();
    GPR_Init();
    g_gi = 0;
    generar_guion();
    GPR_SetClock(guion_now);

    int ids[NZ];
    ids[0] = GPR_Zone("sim");
    ids[1] = GPR_Zone("fisica");
    ids[2] = GPR_Zone("ia");
    ids[3] = GPR_Zone("render");
    ids[4] = GPR_Zone("hud");

    /* timeline: selfNs por frame por zona (leído del módulo) */
    static int selfs[FRAMES][NZ];
    for (int f = 0; f < FRAMES; f++) {
        GPR_BeginFrame();
        GPR_ZoneBegin(ids[0]);
        GPR_ZoneBegin(ids[1]);
        GPR_ZoneEnd();
        GPR_ZoneBegin(ids[2]);
        GPR_ZoneEnd();
        GPR_ZoneEnd();
        GPR_ZoneBegin(ids[3]);
        GPR_ZoneBegin(ids[4]);
        GPR_ZoneEnd();
        GPR_ZoneEnd();
        for (int i = 0; i < NZ; i++)
            selfs[f][i] = (int)GPR_Stats(ids[i])->selfNs; /* ns */
    }

    /* panel izquierdo: barras apiladas, bottom = sim */
    const int base_y = 330;
    for (int f = 0; f < FRAMES; f++) {
        int x0 = 8 + f * 4;
        int y = base_y;
        for (int i = 0; i < NZ; i++) {
            int hgt = selfs[f][i]; /* 1 px por ns */
            for (int k = 0; k < hgt; k++, y--)
                for (int x = x0; x < x0 + 3; x++)
                    pixel(x, y, PAL[i][0], PAL[i][1], PAL[i][2]);
        }
    }
    /* baseline del timeline */
    for (int x = 4; x < 264; x++) pixel(x, base_y + 2, 90, 90, 90);

    /* panel derecho: barra horizontal por zona (self del último frame,
     * 2 px por ns), color por id; GPR_Top verifica el orden esperado */
    GPRZoneStats top[NZ];
    int n = GPR_Top(top, NZ);
    static const int selfs_por_id[NZ] = {60, 30, 20, 45, 15}; /* sim,fis,ia,ren,hud */
    static const int selfs_top[NZ] = {60, 45, 30, 20, 15};    /* orden DESC esperado */
    int orden_ok = (n == NZ);
    for (int i = 0; i < n && orden_ok; i++)
        if ((int)top[i].selfNs != selfs_top[i]) orden_ok = 0;
    printf("GPR_Top orden selfNs DESC: %s (60,45,30,20,15)\n",
           orden_ok ? "OK" : "FALLO");
    for (int i = 0; i < n; i++) {
        /* fila i = i-ésima del Top; color por zona (selfs únicos aquí) */
        int color = -1;
        for (int c = 0; c < NZ; c++)
            if ((int)top[i].selfNs == selfs_por_id[c]) color = c;
        if (color < 0) color = 0;
        int len = (int)top[i].selfNs * 2;
        for (int k = 0; k < 14; k++)
            for (int x = 300; x < 300 + len; x++)
                pixel(x, 60 + i * 44 + k, PAL[color][0], PAL[color][1],
                      PAL[color][2]);
    }
    /* separador de paneles */
    for (int y = 0; y < H; y++) pixel(288, y, 70, 70, 70);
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
    GPR_Shutdown();
    return 0;
}
