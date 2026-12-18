/* demo_gbatch.c — demo autónoma de gbatch (puerta 7, U-3).
 *
 * MUESTRA el sistema (no un cartel): una escena determinista de
 * drawables candidatos se cullea contra el frustum-caja y se agrupa en
 * lotes; el render software (C99 puro, sin raylib/X11/zlib: rasteriza
 * y escribe PNG con deflate stored + CRC32/adler32 propios) pinta
 * top-down cada drawable VISIBLE coloreado con el color de SU lote,
 * los CULLeados como puntos grises fuera de la caja, y una fila de
 * bloques de lote (uno por lote, ancho proporcional a count, mismo
 * color) — el batching se VE: mismo color = mismo lote = mismos
 * cambios de estado ahorrados.
 *
 * Modos:
 *   --auto            6 fases headless con checks + captura, H2 ×2:
 *                     el PNG de dos corridas completas se compara
 *                     byte a byte. EXIT 0 solo si TODO pasó.
 *   --shot <ruta.png> escribe la captura (implícito en --auto).
 *
 * La salida es función pura de la semilla de la escena: misma entrada,
 * mismo PNG byte a byte. */
#include "../src/gbatch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    uint32_t c = crc32b(cab + 4, 4);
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

/* ---------------- escena y render --------------------------------------- */

#define N_DRAWS 120
#define PALETA 12

/* color determinista del lote i (tabla, sin hash de memoria) */
static const uint8_t pal[PALETA][3] = {
    { 231, 76, 60 }, { 46, 204, 113 }, { 52, 152, 219 },
    { 241, 196, 15 }, { 155, 89, 182 }, { 26, 188, 156 },
    { 230, 126, 34 }, { 149, 165, 166 }, { 192, 57, 43 },
    { 39, 174, 96 }, { 41, 128, 185 }, { 243, 156, 18 }
};

static GBADrawable escena[N_DRAWS];

static const float CAJA[GBA_PLANES][4] = {
    { 1, 0, 0, 10 }, { -1, 0, 0, 10 },
    { 0, 1, 0, 10 }, { 0, -1, 0, 10 },
    { 0, 0, 1, 10 }, { 0, 0, -1, 10 }
};

#define SEMILLA_ESCENA 0x60BA7C1u

static void construye_escena(void)
{
    uint32_t rng = SEMILLA_ESCENA;
#define RND() (rng = rng * 1664525u + 1013904223u)
    for (int i = 0; i < N_DRAWS; i++) {
        memset(&escena[i], 0, sizeof escena[i]);
        escena[i].x = (float)(RND() % 2401) / 100.0f - 12.0f;
        escena[i].z = (float)(RND() % 2401) / 100.0f - 12.0f;
        escena[i].y = 0.0f;
        escena[i].radius = 0.6f;
        escena[i].material = RND() % 4u;
        escena[i].texture = RND() % 3u;
        escena[i].mesh = RND() % 6u;
    }
#undef RND
}

/* mapea (x,z) del mundo [-12,12] a píxeles del panel de escena */
static void mapa(float x, float z, int *px_, int *py_)
{
    *px_ = 20 + (int)((x + 12.0f) / 24.0f * (W - 40.0f));
    *py_ = 20 + (int)((z + 12.0f) / 24.0f * (H - 100.0f));
}

/* corre UN frame completo y pinta la captura en img */
static int render_frame(void)
{
    memset(img, 0, sizeof img);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            if ((x / 32 + y / 32) % 2 == 0) px(x, y, 22, 22, 30);

    if (GBA_Init() != GBA_OK) return 1;
    GBA_BeginFrame();
    for (int i = 0; i < N_DRAWS; i++)
        if (GBA_Add(&escena[i]) != i) return 2;
    if (GBA_Build(CAJA) != GBA_OK) return 3;

    /* caja del frustum top-down */
    int x0, y0, x1, y1;
    mapa(-10, -10, &x0, &y0);
    mapa(10, 10, &x1, &y1);
    for (int x = x0; x <= x1; x++) { px(x, y0, 200, 200, 200); px(x, y1, 200, 200, 200); }
    for (int y = y0; y <= y1; y++) { px(x0, y, 200, 200, 200); px(x1, y, 200, 200, 200); }

    int nb = GBA_BatchCount();
    static GBABatch lotes[GBA_MAX_BATCHES];
    for (int b = 0; b < nb; b++)
        if (GBA_GetBatch(b, &lotes[b]) != GBA_OK) return 4;

    /* culleados: puntos grises 3x3 (lo que el frustum descarta se VE) */
    const uint32_t *ord = GBA_Order();
    static uint8_t visto[N_DRAWS];
    memset(visto, 0, sizeof visto);
    for (uint32_t i = 0; i < GBA_Stats()->visible; i++)
        if (ord[i] < N_DRAWS) visto[ord[i]] = 1;
    for (int i = 0; i < N_DRAWS; i++) {
        if (visto[i]) continue;
        int sx, sy;
        mapa(escena[i].x, escena[i].z, &sx, &sy);
        rect(sx - 1, sy - 1, 3, 3, 90, 90, 100);
    }
    /* visibles: cuadrado 9x9 del color de SU lote */
    for (int b = 0; b < nb; b++) {
        const uint8_t *c = pal[b % PALETA];
        for (uint32_t k = 0; k < lotes[b].count; k++) {
            uint32_t id = ord[lotes[b].first + k];
            if (id >= N_DRAWS) return 5;
            int sx, sy;
            mapa(escena[id].x, escena[id].z, &sx, &sy);
            rect(sx - 4, sy - 4, 9, 9, c[0], c[1], c[2]);
            px(sx - 5, sy - 5, 255, 255, 255);
            px(sx + 5, sy + 5, 255, 255, 255);
        }
    }
    /* fila de lotes: un bloque por lote, ancho proporcional a count,
     * mismo color que en escena: el ahorro de draw calls se VE */
    int bx = 20, fila_y = H - 45;
    for (int b = 0; b < nb; b++) {
        const uint8_t *c = pal[b % PALETA];
        int w = 2 + (int)lotes[b].count * 4;
        if (bx + w > W - 20) break;
        rect(bx, fila_y, w, 14, c[0], c[1], c[2]);
        bx += w + 4;
    }
    /* HUD: barra added/visible */
    {
        int total = (int)GBA_Stats()->added, vis = (int)GBA_Stats()->visible;
        int wv = total ? (W - 40) * vis / total : 0;
        rect(20, H - 20, W - 40, 8, 60, 60, 70);
        if (wv > 0) rect(20, H - 20, wv, 8, 46, 204, 113);
    }
    return 0;
}

static uint8_t png_a[1 << 20], png_b[1 << 20];

static const float ORTO_OCC[16] = {
    1, 0, 0, 0,
    0, 1, 0, 0,
    0, 0, 2, -1,
    0, 0, 0, 1
};

static void mapa_occlusion(float x, float y, int *sx, int *sy)
{
    *sx = 40 + (int)((x + 1.0f) * 0.5f * 260.0f);
    *sy = 40 + (int)((1.0f - (y + 1.0f) * 0.5f) * 260.0f);
}

static int occlusion_demo(int guarda)
{
    float depth[64 * 64];
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++)
            depth[y * 64 + x] = x < 32 ? 0.2f : 1.0f;
    GBAOcclusion occ;
    memset(&occ, 0, sizeof occ);
    occ.depth = depth;
    occ.width = 64;
    occ.height = 64;
    memcpy(occ.viewProj, ORTO_OCC, sizeof ORTO_OCC);
    GBADrawable d[2];
    memset(d, 0, sizeof d);
    d[0].x = -0.5f; d[0].y = 0; d[0].z = 0.8f; d[0].radius = 0.1f;
    d[0].material = 1; d[0].texture = 0; d[0].mesh = 7;
    d[1].x = 0.5f; d[1].y = 0; d[1].z = 0.8f; d[1].radius = 0.1f;
    d[1].material = 1; d[1].texture = 0; d[1].mesh = 7;
    int fallos = 0;
    GBA_Init();
    for (int frame = 1; frame <= 2; frame++) {
        GBA_BeginFrame();
        if (GBA_Add(&d[0]) != 0 || GBA_Add(&d[1]) != 1) fallos++;
        occ.frame = (uint32_t)frame;
        if (GBA_BuildOccluded(CAJA, &occ) != GBA_OK) fallos++;
        if (frame == 1 && GBA_Stats()->visible != 2) fallos++;
        if (frame == 2) {
            if (GBA_Stats()->visible != 1 || GBA_Stats()->occluded != 1) fallos++;
            const uint32_t *ord = GBA_Order();
            if (!ord || ord[0] != 1) fallos++;
        }
    }
    memset(img, 0, sizeof img);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            if ((x / 32 + y / 32) % 2 == 0) px(x, y, 22, 22, 30);
    rect(40, 40, 130, 260, 40, 40, 60);
    const uint32_t *ord = GBA_Order();
    for (uint32_t i = 0; i < GBA_Stats()->visible; i++) {
        uint32_t id = ord[i];
        if (id >= 2) { fallos++; continue; }
        int sx, sy;
        mapa_occlusion(d[id].x, d[id].y, &sx, &sy);
        const uint8_t *c = pal[d[id].material % PALETA];
        rect(sx - 10, sy - 10, 20, 20, c[0], c[1], c[2]);
    }
    rect(40, 320, 100, 8, 46, 204, 113);
    rect(150, 320, 50, 8, 231, 76, 60);
    if (guarda) {
        size_t n = (size_t)escribe_png_mem(png_a, (const uint8_t *)img);
        FILE *f = fopen("demo/captura_occlusion.png", "wb");
        if (!f) return fallos + 1;
        if (fwrite(png_a, 1, n, f) != n) fallos++;
        fclose(f);
    }
    GBA_Shutdown();
    return fallos;
}

int main(int argc, char **argv)
{
    crc_init();
    int auto_mode = 0;
    const char *ruta = "demo/captura_final.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--auto")) auto_mode = 1;
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) ruta = argv[++i];
    }

    if (!auto_mode) {
        construye_escena();
        if (render_frame() != 0) { printf("DEMO_FALLO render\n"); return 1; }
        if (escribe_png_mem(png_a, (const uint8_t *)img) < 0) {
            printf("DEMO_FALLO png\n");
            return 1;
        }
        FILE *f = fopen(ruta, "wb");
        if (!f) { printf("DEMO_FALLO fopen %s\n", ruta); return 1; }
        fwrite(png_a, 1, png_n, f);
        fclose(f);
        printf("DEMO_OK captura=%s lotes=%d visibles=%u drawCalls=%u\n", ruta,
               GBA_BatchCount(), GBA_Stats()->visible, GBA_Stats()->drawCalls);
        GBA_Shutdown();
        int occFallos = occlusion_demo(1);
        if (occFallos) {
            printf("DEMO_FALLO oclusion (%d fallos)\n", occFallos);
            return 1;
        }
        return 0;
    }

    printf("demo_gbatch --auto\n");
    int fallos = 0;

    /* fase 1: ciclo completo del frame de la escena */
    construye_escena();
    int rc = render_frame();
    printf("FASE 1 %s (Init+Add×%d+Build de la escena, rc=%d)\n",
           rc == 0 ? "OK" : "FALLO", N_DRAWS, rc);
    fallos += (rc != 0);
    int nb = GBA_BatchCount();
    uint32_t vis = GBA_Stats()->visible;

    /* fase 2: stats exactas y coherentes entre sí */
    int ok = (GBA_Stats()->added == N_DRAWS) &&
             (vis + GBA_Stats()->culled == N_DRAWS) &&
             (GBA_Stats()->batches == (uint32_t)nb) &&
             (GBA_Stats()->drawCalls >= 1) &&
             (GBA_Stats()->drawCalls <= vis);
    printf("FASE 2 %s (added=%u visible=%u culled=%u lotes=%d drawCalls=%u)\n",
           ok ? "OK" : "FALLO", GBA_Stats()->added, vis, GBA_Stats()->culled,
           nb, GBA_Stats()->drawCalls);
    fallos += !ok;

    /* fase 3: el batching reduce draw calls respecto a 1 draw/drawable */
    ok = (uint32_t)nb < vis;
    printf("FASE 3 %s (batching: %d lotes < %u drawables)\n", ok ? "OK" : "FALLO",
           nb, vis);
    fallos += !ok;

    /* fase 4: H2 primera pasada — Build ×2 idempotente byte a byte */
    static GBABatch lotes1[GBA_MAX_BATCHES];
    static uint32_t ord1[GBA_MAX_DRAWABLES];
    int nv = (int)vis;
    memcpy(ord1, GBA_Order(), sizeof(uint32_t) * (size_t)nv);
    for (int b = 0; b < nb; b++) GBA_GetBatch(b, &lotes1[b]);
    GBA_Init();
    GBA_BeginFrame();
    for (int i = 0; i < N_DRAWS; i++) GBA_Add(&escena[i]);
    GBA_Build(CAJA);
    ok = memcmp(ord1, GBA_Order(), sizeof(uint32_t) * (size_t)nv) == 0;
    printf("FASE 4 %s (orden Build ×2 idéntico)\n", ok ? "OK" : "FALLO");
    fallos += !ok;

    /* fase 5: H2 ×2 — dos corridas COMPLETAS (render incluido) byte a byte */
    size_t n1 = (size_t)escribe_png_mem(png_a, (const uint8_t *)img);
    construye_escena();
    if (render_frame() != 0) fallos++;
    size_t n2 = (size_t)escribe_png_mem(png_b, (const uint8_t *)img);
    ok = (n1 == n2) && memcmp(png_a, png_b, n1) == 0;
    printf("FASE 5 %s (PNG corrida ×2 byte a byte, %zu bytes)\n",
           ok ? "OK" : "FALLO", n1);
    fallos += !ok;

    /* fase 6: instancing techo — 10k del mismo mesh = 1 lote 1 draw */
    GBA_Init();
    GBA_BeginFrame();
    GBADrawable d;
    memset(&d, 0, sizeof d);
    d.radius = 0.5f; d.material = 3; d.texture = 2; d.mesh = 77;
    for (int i = 0; i < 10000; i++) {
        d.x = (float)(i % 100) / 5.0f - 10.0f;
        d.z = (float)(i / 100) / 5.0f - 10.0f;
        if (GBA_Add(&d) != i) { fallos++; break; }
    }
    GBA_Build(CAJA);
    ok = (GBA_Stats()->batches == 1) && (GBA_Stats()->instancedBatches == 1) &&
         (GBA_Stats()->drawCalls == 1) && (GBA_Stats()->visible == 10000);
    printf("FASE 6 %s (10k mismo mesh: 1 lote instanciado, 1 draw call)\n",
           ok ? "OK" : "FALLO");
    fallos += !ok;
    GBA_Shutdown();

    int occ1 = occlusion_demo(0);
    size_t occN1 = (size_t)escribe_png_mem(png_a, (const uint8_t *)img);
    int occ2 = occlusion_demo(0);
    size_t occN2 = (size_t)escribe_png_mem(png_b, (const uint8_t *)img);
    int occOk = (occ1 == 0 && occ2 == 0 && occN1 == occN2 &&
                 memcmp(png_a, png_b, occN1) == 0);
    printf("FASE 7 %s (oclusión anti-flicker + captura H2 ×2)\n",
           occOk ? "OK" : "FALLO");
    fallos += !occOk;
    if (occlusion_demo(1) != 0) fallos++;

    /* captura del frame de la escena (fases 1-5) */
    construye_escena();
    render_frame();
    escribe_png_mem(png_a, (const uint8_t *)img);
    FILE *f = fopen(ruta, "wb");
    if (!f) { printf("DEMO_FALLO fopen %s\n", ruta); return 1; }
    fwrite(png_a, 1, png_n, f);
    fclose(f);

    printf("demo_gbatch %s captura=%s (%d fallos)\n",
           fallos == 0 ? "DEMO_OK" : "DEMO_FALLO", ruta, fallos);
    return fallos == 0 ? 0 : 1;
}
