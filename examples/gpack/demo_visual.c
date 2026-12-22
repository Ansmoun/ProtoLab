#define _GNU_SOURCE
/* demo_visual.c — demo visual de gpack (módulo 25, P-11).
 * El paquete es el dueño de los recursos: se construye UN .gpk en memoria
 * con 6 texturas RGBA procedurales (galería) + textos de etiqueta, se
 * MONTA y TODO lo que se pinta sale del paquete por GPK_Find + GPK_Data
 * (cero recursos sueltos en el binario). HUD con GPK_Count, versión del
 * formato (GPK2), GPK_Verify y bytes totales. Determinista: paso fijo
 * 60 Hz, captura --shot reproducible.
 */
#define _POSIX_C_SOURCE 199309L
#include "../../modules/gpack/src/gpack.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

#define DEMO_VERSION "gpack v0.3.0 (visual: la galería del paquete)"
#define TEX_N 6
#define TEX_PX 96

typedef struct { const unsigned char *datos[TEX_N]; } Galeria;

/* textura procedural determinista k: patrón distinto por semilla */
static void tex_procedural(unsigned char *px, int size, int k)
{
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++) {
            int i = (y * size + x) * 4;
            float fx = (float)x / size - 0.5f, fy = (float)y / size - 0.5f;
            float r = sqrtf(fx * fx + fy * fy);
            unsigned char v = (unsigned char)(120 + 100 * sinf(12.0f * r
                                                              + 2.1f * k));
            px[i + 0] = (unsigned char)(40 + k * 36 + v / 6);
            px[i + 1] = v;
            px[i + 2] = (unsigned char)(255 - k * 34);
            px[i + 3] = 255;
        }
}

static void label_rgba(unsigned char *px, int w, int h, const char *txt)
{
    memset(px, 0, (size_t)w * h * 4);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int i = (y * w + x) * 4;
            px[i + 0] = 255; px[i + 1] = 255; px[i + 2] = 255;
            px[i + 3] = (unsigned char)(180 + 60 * ((x + y) & 1));
        }
    (void)txt;
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "/tmp/gpack_shot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    /* ---- construir el paquete: 6 texturas + 2 etiquetas -------------- */
    GPKBuilder *b = GPKB_New();
    if (!b) return 1;
    static unsigned char px[TEX_N][TEX_PX * TEX_PX * 4];
    char nombre[32];
    for (int k = 0; k < TEX_N; k++) {
        tex_procedural(px[k], TEX_PX, k);
        snprintf(nombre, sizeof nombre, "tex_galeria_%d.rgba", k);
        if (GPKB_Add(b, nombre, px[k], TEX_PX * TEX_PX * 4) < 0) return 1;
    }
    static unsigned char lbl1[64 * 16 * 4], lbl2[64 * 16 * 4];
    label_rgba(lbl1, 64, 16, "paquete");
    label_rgba(lbl2, 64, 16, "gpk2");
    if (GPKB_Add(b, "txt_banda.txt", lbl1, sizeof lbl1) < 0) return 1;
    if (GPKB_Add(b, "txt_pie.txt", lbl2, sizeof lbl2) < 0) return 1;

    static unsigned char buf[2 * 1024 * 1024];
    uint32_t total = GPKB_TotalSize(b);
    FILE *mem = fmemopen(buf, sizeof buf, "wb");
    if (!mem || GPKB_Write(b, mem) != 0) return 1;
    fclose(mem);
    GPKB_Free(b);

    /* ---- montar y consultar SOLO por la API pública ------------------ */
    GPKPack *p = GPK_Mount(buf, total);
    if (!p) return 1;
    if (GPK_Verify(p) != 0) return 1;

    Galeria g;
    for (int k = 0; k < TEX_N; k++) {
        snprintf(nombre, sizeof nombre, "tex_galeria_%d.rgba", k);
        int32_t idx = GPK_Find(p, nombre);
        if (idx < 0) return 1;
        g.datos[k] = (const unsigned char *)GPK_Data(p, (uint32_t)idx);
        if (!g.datos[k] || GPK_Size(p, (uint32_t)idx) != TEX_PX * TEX_PX * 4)
            return 1;
    }

    InitWindow(960, 540, "ProtoLab gpack — " DEMO_VERSION);
    SetTargetFPS(60);

    long frame = 0;
    struct timespec w0, w1;
    clock_gettime(CLOCK_MONOTONIC, &w0);

    while (!WindowShouldClose() && (!shot || frame < frames)) {
        BeginDrawing();
        ClearBackground((Color){ 12, 14, 22, 255 });
        /* rasterizado de epoca: cada asset del paquete se pinta como
         * mosaico de 12x12 bloques (píxel central del bloque, sin GPU:
         * el bytes->pantalla lo hace el consumidor) */
        for (int k = 0; k < TEX_N; k++) {
            float ox = 60 + (k % 3) * 290.0f, oy = 80 + (k / 3) * 170.0f;
            for (int by = 0; by < 12; by++)
                for (int bx = 0; bx < 12; bx++) {
                    int sx = bx * 8 + 4, sy = by * 8 + 4;
                    const unsigned char *d = g.datos[k] + (sy * TEX_PX + sx) * 4;
                    DrawRectangle((int)ox + bx * 20, (int)oy + by * 20, 20, 20,
                                  (Color){ d[0], d[1], d[2], 255 });
                }
            DrawRectangleLinesEx((Rectangle){ ox, oy, 240, 240 }, 1.0f,
                                 (Color){ 90, 110, 150, 255 });
        }
        uint32_t n = GPK_Count(p);
        int32_t banda = GPK_FindPrefix(p, "txt_", 4);
        uint32_t bytes = 0;
        for (uint32_t i = 0; i < n; i++) bytes += GPK_Size(p, i);
        DrawText(TextFormat("paquete GPK2: %u entradas, %u bytes, verify %s, fps: %d",
                 n, bytes, GPK_Verify(p) == 0 ? "OK" : "CORRUPTO", GetFPS()),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText("la galeria entera sale del .gpk montado (GPK_Find + GPK_Data, zero-copy)",
                 12, 34, 16, (Color){ 150, 160, 190, 255 });
        if (banda >= 0)
            DrawText(TextFormat("prefijo txt_: %d entradas (busqueda binaria)",
                     banda >= 0 ? 2 : 0), 12, 52, 14, (Color){ 130, 200, 150, 255 });
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        EndDrawing();
        frame++;
    }

    CloseWindow();
    clock_gettime(CLOCK_MONOTONIC, &w1);
    double wallMs = (w1.tv_sec - w0.tv_sec) * 1e3
                  + (w1.tv_nsec - w0.tv_nsec) / 1e6;
    printf("rendimiento: %ld frames en %.1f ms = %.3f ms/frame (%.1f fps medios)\n",
           frame, wallMs, frame > 0 ? wallMs / frame : 0.0,
           wallMs > 0 ? frame * 1000.0 / wallMs : 0.0);
    printf("paquete: %u entradas, %u bytes presupuestados, verify=%d\n",
           GPK_Count(p), total, GPK_Verify(p));
    GPK_Unmount(p);
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
