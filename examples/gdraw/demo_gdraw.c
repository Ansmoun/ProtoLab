/* demo_gdraw.c — demo autónoma de gdraw (puerta 7, U-5).
 *
 * MUESTRA el sistema (no un cartel): una escena de debug determinista
 * con las 5 prims canónicas; el render software (C99 puro, sin
 * raylib/X11/zlib: rasteriza y escribe PNG con deflate stored +
 * CRC32/adler32 propios) hace de CONSUMIDOR y expande cada prim
 * (línea → Bresenham, AABB/OBB → 12 aristas, esfera → polígono de
 * `segmentos` lados, texto → barra): una esfera SIGUE siendo 1 prim en
 * el pool (techo de la ficha). Las persistentes llevan marca blanca y
 * el HUD muestra instantáneas vs persistentes: el techo se VE.
 *
 * Modos:
 *   --auto            6 fases headless con checks + captura, H2 ×2:
 *                     el PNG de dos corridas completas se compara
 *                     byte a byte. EXIT 0 solo si TODO pasó.
 *   --shot <ruta.png> escribe la captura (implícito en --auto).
 *
 * La salida es función pura de la escena fija: misma entrada, mismo
 * PNG byte a byte. */
#include "../../modulos/gdraw/src/gdraw.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define W 640
#define H 360

/* ---------------- PNG writer mínimo (8-bit RGB, deflate stored) -------- */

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

static uint32_t crc32b(const uint8_t *p, size_t n)
{
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) c = crc_tab[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static uint8_t png[1 << 20];
static size_t png_n;

static void chunk(const char *tipo, const uint8_t *datos, size_t n)
{
    uint8_t cab[8];
    cab[0] = (uint8_t)(n >> 24); cab[1] = (uint8_t)(n >> 16);
    cab[2] = (uint8_t)(n >> 8);  cab[3] = (uint8_t)n;
    memcpy(cab + 4, tipo, 4);
    memcpy(png + png_n, cab, 8);
    png_n += 8;
    if (n) { memcpy(png + png_n, datos, n); png_n += n; }
    uint32_t c = crc32b((const uint8_t *)tipo, 4);
    if (n) c = crc32b(datos, n);
    uint8_t cd[4];
    cd[0] = (uint8_t)(c >> 24); cd[1] = (uint8_t)(c >> 16);
    cd[2] = (uint8_t)(c >> 8);  cd[3] = (uint8_t)c;
    memcpy(png + png_n, cd, 4);
    png_n += 4;
}

static int escribe_png_mem(uint8_t *dst, const uint8_t *img)
{
    static const uint8_t firma[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    memcpy(png, firma, 8);
    png_n = 8;
    uint8_t ihdr[13];
    ihdr[0] = (uint8_t)(W >> 24); ihdr[1] = (uint8_t)(W >> 16);
    ihdr[2] = (uint8_t)(W >> 8);  ihdr[3] = (uint8_t)W;
    ihdr[4] = (uint8_t)(H >> 24); ihdr[5] = (uint8_t)(H >> 16);
    ihdr[6] = (uint8_t)(H >> 8);  ihdr[7] = (uint8_t)H;
    ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
    chunk("IHDR", ihdr, 13);

    /* IDAT: raw = por scanline un byte de filtro 0 + W*3, zlib stored */
    size_t raw = (size_t)H * (1 + W * 3);
    uint8_t *buf = malloc(raw);
    if (!buf) return -1;
    for (int y = 0; y < H; y++) {
        buf[(size_t)y * (1 + W * 3)] = 0;
        memcpy(buf + (size_t)y * (1 + W * 3) + 1, img + (size_t)y * W * 3,
               (size_t)W * 3);
    }
    size_t nb = (raw + 65534) / 65535;
    uint8_t *z = malloc(raw + 5 * nb + 6);
    if (!z) { free(buf); return -1; }
    size_t zn = 0;
    z[zn++] = 0x78; z[zn++] = 0x01;
    size_t off = 0;
    while (off < raw) {
        size_t blk = raw - off > 65535 ? 65535 : raw - off;
        int ultimo = (off + blk == raw);
        z[zn++] = (uint8_t)(ultimo ? 1 : 0);
        z[zn++] = (uint8_t)(blk & 0xFF); z[zn++] = (uint8_t)(blk >> 8);
        z[zn++] = (uint8_t)(~blk & 0xFF); z[zn++] = (uint8_t)((~blk >> 8) & 0xFF);
        memcpy(z + zn, buf + off, blk);
        zn += blk;
        off += blk;
    }
    uint32_t s1 = 1, s2 = 0;
    for (size_t i = 0; i < raw; i++) {
        s1 = (s1 + buf[i]) % 65521u;
        s2 = (s2 + s1) % 65521u;
    }
    uint32_t adler = (s2 << 16) | s1;
    z[zn++] = (uint8_t)(adler >> 24); z[zn++] = (uint8_t)(adler >> 16);
    z[zn++] = (uint8_t)(adler >> 8);  z[zn++] = (uint8_t)adler;
    chunk("IDAT", z, zn);
    chunk("IEND", NULL, 0);
    free(buf); free(z);

    memcpy(dst, png, png_n);
    return (int)png_n;
}

/* ---------------- raster mínimo ---------------------------------------- */

static uint8_t img[H][W][3];

static void px(int x, int y, uint8_t r, uint8_t g, uint8_t b)
{
    if (x < 0 || x >= W || y < 0 || y >= H) return;
    img[y][x][0] = r; img[y][x][1] = g; img[y][x][2] = b;
}

static void rect(int x0, int y0, int w, int h, uint8_t r, uint8_t g, uint8_t b)
{
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++) px(x, y, r, g, b);
}

static void linea2d(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g,
                    uint8_t b)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        px(x0, y0, r, g, b);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* ---------------- escena y render (el demo ES el consumidor) ------------ */

/* mapea (x,z) del mundo [-12,12] a píxeles del panel de escena */
static void mapa(float x, float z, int *px_, int *py_)
{
    *px_ = 20 + (int)((x + 12.0f) / 24.0f * (W - 40.0f));
    *py_ = 20 + (int)((z + 12.0f) / 24.0f * (H - 100.0f));
}

static void seg3d(float ax, float ay, float az, float bx, float by, float bz,
                  uint8_t r, uint8_t g, uint8_t b)
{
    (void)ay; (void)by; /* vista top-down ortográfica */
    int x0, y0, x1, y1;
    mapa(ax, az, &x0, &y0);
    mapa(bx, bz, &x1, &y1);
    linea2d(x0, y0, x1, y1, r, g, b);
}

/* expande una caja (AABB u OBB) a sus 12 aristas y las dibuja */
static void caja3d(const float c[3], const float h[3], const float ejes[9],
                   uint8_t r, uint8_t g, uint8_t b)
{
    float esq[8][3];
    for (int i = 0; i < 8; i++) {
        float sx = (i & 1) ? h[0] : -h[0];
        float sy = (i & 2) ? h[1] : -h[1];
        float sz = (i & 4) ? h[2] : -h[2];
        for (int k = 0; k < 3; k++)
            esq[i][k] = c[k] + sx * ejes[k * 3 + 0] + sy * ejes[k * 3 + 1] +
                        sz * ejes[k * 3 + 2];
    }
    for (int i = 0; i < 8; i++)
        for (int bit = 1; bit < 8; bit <<= 1) {
            int j = i ^ bit;
            if (j > i) continue;
            seg3d(esq[i][0], esq[i][1], esq[i][2], esq[j][0], esq[j][1],
                  esq[j][2], r, g, b);
        }
}

static const float EJES_ID[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };

/* corre UN frame completo de la escena y pinta la captura en img */
static int render_frame(void)
{
    memset(img, 0, sizeof img);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            if ((x / 32 + y / 32) % 2 == 0) px(x, y, 22, 22, 30);

    if (GDR_Init() != GDR_OK) return 1;
    if (GDR_BeginFrame() != GDR_OK) return 2;

    /* ---- instantáneas (mueren en el próximo BeginFrame) ---- */
    for (int k = 0; k < 6; k++) {               /* 6 líneas rojas en abanico */
        float a = 3.1415926f * (float)k / 6.0f;
        float cx = cosf(a) * 9.0f, cz = sinf(a) * 9.0f;
        if (GDR_Linea(-cx, 0, -cz, cx, 0, cz, 255, 0, 0) < 0) return 3;
    }
    {                                           /* 3 AABB verdes */
        if (GDR_AABB(-8, 0, -8, -4, 1, -4, 0, 255, 0) < 0) return 3;
        if (GDR_AABB(4, 0, -8, 8, 1, -5, 0, 255, 0) < 0) return 3;
        if (GDR_AABB(-8, 0, 5, -5, 1, 8, 0, 255, 0) < 0) return 3;
    }
    {                                           /* 2 esferas azules wireframe */
        if (GDR_Esfera(0, 0, -9, 2.0f, 20, 0, 128, 255) < 0) return 3;
        if (GDR_Esfera(7, 0, 7, 1.5f, 12, 0, 128, 255) < 0) return 3;
    }
    {                                           /* 1 OBB naranja rotada 45° */
        float ejes[9] = { 0.7071f, 0, 0.7071f, 0, 1, 0,
                          -0.7071f, 0, 0.7071f };
        if (GDR_OBB(-6, 0, 0, 2, 1, 1, ejes, 230, 126, 34) < 0) return 3;
    }
    {                                           /* 2 textos amarillos */
        if (GDR_Texto(1, 0, 3, "spawn", 255, 255, 0) < 0) return 3;
        if (GDR_Texto(5, 0, -2, "ruta", 255, 255, 0) < 0) return 3;
    }

    /* ---- persistentes (sobreviven con id estable) ---- */
    int ids[5];
    if ((ids[0] = GDR_LineaP(9, 0, -2, 11, 0, -2, 0, 255, 255)) < 0) return 4;
    if ((ids[1] = GDR_LineaP(9, 0, 0, 11, 0, 0, 0, 255, 255)) < 0) return 4;
    if ((ids[2] = GDR_AABBP(8, 0, 4, 11, 1, 7, 255, 0, 255)) < 0) return 4;
    if ((ids[3] = GDR_OBBP(10, 0, -8, 1, 1, 1, EJES_ID, 155, 89, 182)) < 0)
        return 4;
    if ((ids[4] = GDR_TextoP(9, 0, 9, "waypoint", 255, 255, 255)) < 0) return 4;

    /* expande CADA prim del pool (persistentes primero, orden de alta) */
    int n = GDR_Count();
    for (int i = 0; i < n; i++) {
        GDRPrim p;
        if (GDR_GetPrim(i, &p) != GDR_OK) return 5;
        switch (p.type) {
        case GDR_T_LINEA:
            seg3d(p.a[0], p.a[1], p.a[2], p.b2[0], p.b2[1], p.b2[2], p.r, p.g,
                  p.b);
            break;
        case GDR_T_AABB: {
            float c[3] = { (p.a[0] + p.b2[0]) / 2, (p.a[1] + p.b2[1]) / 2,
                           (p.a[2] + p.b2[2]) / 2 };
            float h[3] = { (p.b2[0] - p.a[0]) / 2, (p.b2[1] - p.a[1]) / 2,
                           (p.b2[2] - p.a[2]) / 2 };
            caja3d(c, h, EJES_ID, p.r, p.g, p.b);
            break;
        }
        case GDR_T_OBB:
            caja3d(p.a, p.b2, p.ejes, p.r, p.g, p.b);
            break;
        case GDR_T_ESFERA: {  /* polígono de `segmentos` lados: 1 prim */
            int prevx = 0, prevy = 0;
            for (int k = 0; k <= p.segmentos; k++) {
                float ang = 6.2831853f * (float)k / (float)p.segmentos;
                int sx, sy;
                mapa(p.a[0] + cosf(ang) * p.radio, p.a[2] + sinf(ang) * p.radio,
                     &sx, &sy);
                if (k) linea2d(prevx, prevy, sx, sy, p.r, p.g, p.b);
                prevx = sx; prevy = sy;
            }
            break;
        }
        default: {  /* TEXTO: barra del color (expansión del consumidor) */
            int sx, sy;
            mapa(p.a[0], p.a[2], &sx, &sy);
            rect(sx, sy, 24, 3, p.r, p.g, p.b);
            break;
        }
        }
        if (p.persistente) {  /* marca blanca: la persistente se VE */
            int sx, sy;
            if (p.type == GDR_T_TEXTO || p.type == GDR_T_ESFERA ||
                p.type == GDR_T_OBB)
                mapa(p.a[0], p.a[2], &sx, &sy);
            else
                mapa(p.a[0], p.a[2], &sx, &sy);
            rect(sx - 4, sy - 5, 3, 3, 255, 255, 255);
        }
    }

    /* HUD: dos barras — instantáneas (gris) vs persistentes (verde) */
    {
        const GDRStats *st = GDR_Stats();
        int wi = (int)st->instantaneas * 8;
        int wp = (int)st->persistentes * 8;
        rect(20, H - 46, W - 40, 8, 60, 60, 70);
        if (wi > 0) rect(20, H - 46, wi, 8, 150, 150, 160);
        rect(20, H - 30, W - 40, 8, 60, 60, 70);
        if (wp > 0) rect(20, H - 30, wp, 8, 46, 204, 113);
    }
    return 0;
}

static uint8_t png_a[1 << 20], png_b[1 << 20];

int main(int argc, char **argv)
{
    crc_init();
    int auto_mode = 0;
    const char *ruta = "../../examples/gdraw/captura_final.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--auto")) auto_mode = 1;
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) ruta = argv[++i];
    }

    if (!auto_mode) {
        if (render_frame() != 0) { printf("DEMO_FALLO render\n"); return 1; }
        if (escribe_png_mem(png_a, (const uint8_t *)img) < 0) {
            printf("DEMO_FALLO png\n");
            return 1;
        }
        FILE *f = fopen(ruta, "wb");
        if (!f) { printf("DEMO_FALLO fopen %s\n", ruta); return 1; }
        fwrite(png_a, 1, png_n, f);
        fclose(f);
        printf("DEMO_OK captura=%s prims=%d (inst=%u pers=%u)\n", ruta,
               GDR_Count(), GDR_Stats()->instantaneas,
               GDR_Stats()->persistentes);
        GDR_Shutdown();
        return 0;
    }

    printf("demo_gdraw --auto\n");
    int fallos = 0;

    /* fase 1: ciclo completo del frame de la escena */
    int rc = render_frame();
    printf("FASE 1 %s (Init+19 prims canónicas+render, rc=%d)\n",
           rc == 0 ? "OK" : "FALLO", rc);
    fallos += (rc != 0);

    /* fase 2: stats exactas y coherentes entre sí */
    const GDRStats *st = GDR_Stats();
    int ok = (GDR_Count() == 19) && (st->instantaneas == 14) &&
             (st->persistentes == 5) && (st->lineas == 8) && (st->cajas == 6) &&
             (st->esferas == 2) && (st->textos == 3) && (st->dropped == 0);
    printf("FASE 2 %s (Count=19 inst=14 pers=5 lineas=8 cajas=6 esferas=2 "
           "textos=3)\n", ok ? "OK" : "FALLO");
    fallos += !ok;

    /* fase 3: techo — BeginFrame mata SOLO instantáneas, ids estables */
    uint32_t ids_antes[5];
    GDRPrim pers_antes[5];
    for (int i = 0; i < 5; i++) {
        GDR_GetPrim(i, &pers_antes[i]);
        ids_antes[i] = pers_antes[i].id;
    }
    GDR_BeginFrame();
    st = GDR_Stats();
    ok = (GDR_Count() == 5) && (st->instantaneas == 0) &&
         (st->persistentes == 5);
    for (int i = 0; i < 5 && ok; i++) {
        GDRPrim p;
        GDR_GetPrim(i, &p);
        if (p.id != ids_antes[i] || p.r != pers_antes[i].r ||
            memcmp(p.a, pers_antes[i].a, sizeof p.a) != 0)
            ok = 0;
    }
    printf("FASE 3 %s (BeginFrame: 14 instantáneas mueren, 5 persistentes "
           "sobreviven con id y contenido intactos)\n", ok ? "OK" : "FALLO");
    fallos += !ok;

    /* fase 4: Borra por id — baja EXACTAMENTE esa prim; errores honestos */
    uint32_t id_obb = ids_antes[3];
    ok = (GDR_Borra(id_obb) == GDR_OK) && (GDR_Count() == 4) &&
         (GDR_Stats()->persistentes == 4) && (GDR_Borra(id_obb) == GDR_ERR_ARG) &&
         (GDR_Borra(0) == GDR_ERR_ARG) && (GDR_Count() == 4);
    printf("FASE 4 %s (Borra(id) baja 1; re-Borra y Borra(0) = ERR_ARG)\n",
           ok ? "OK" : "FALLO");
    fallos += !ok;
    GDR_Shutdown();

    /* fase 5: H2 ×2 — dos corridas COMPLETAS (render incluido) byte a byte */
    render_frame();
    size_t n1 = (size_t)escribe_png_mem(png_a, (const uint8_t *)img);
    GDR_Shutdown();
    render_frame();
    size_t n2 = (size_t)escribe_png_mem(png_b, (const uint8_t *)img);
    ok = (n1 == n2) && memcmp(png_a, png_b, n1) == 0;
    printf("FASE 5 %s (PNG corrida ×2 byte a byte, %zu bytes)\n",
           ok ? "OK" : "FALLO", n1);
    fallos += !ok;
    GDR_Shutdown();

    /* fase 6: techo del pool — 4096 vivas, la 4097 = ERR_FULL contado */
    GDR_Init();
    GDR_BeginFrame();
    int llenas = 0, rc6 = 0;
    for (int i = 0; i < GDR_MAX_PRIMS; i++) {
        int idp = (i % 5 == 0);
        int r6 = idp ? GDR_LineaP(0, 0, 0, 1, 0, 0, 200, 200, 200)
                     : GDR_Linea(0, 0, 0, 1, 0, 0, 200, 200, 200);
        if (r6 < 0) { rc6 = 1; break; }
        llenas++;
    }
    int rc_extra = GDR_Linea(0, 0, 0, 1, 0, 0, 255, 0, 0);
    ok = (rc6 == 0) && (llenas == GDR_MAX_PRIMS) &&
         (rc_extra == GDR_ERR_FULL) && (GDR_Stats()->dropped == 1) &&
         (GDR_Stats()->droppedTotal == 1) && (GDR_Count() == GDR_MAX_PRIMS);
    printf("FASE 6 %s (pool lleno: 4096 aceptadas, la 4097 = ERR_FULL con "
           "dropped=1 contado, nunca silencio)\n", ok ? "OK" : "FALLO");
    fallos += !ok;
    GDR_Shutdown();

    /* captura del frame de la escena (fase 5, corrida A) */
    FILE *f = fopen(ruta, "wb");
    if (!f) { printf("DEMO_FALLO fopen %s\n", ruta); return 1; }
    fwrite(png_a, 1, n1, f);
    fclose(f);

    printf("demo_gdraw %s captura=%s (%d fallos)\n",
           fallos == 0 ? "DEMO_OK" : "DEMO_FALLO", ruta, fallos);
    return fallos == 0 ? 0 : 1;
}
