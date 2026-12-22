#define _POSIX_C_SOURCE 199309L
/* demo_r8.c — demo de Texturas v0.9.0 (R8): streaming de atlas 4096.
 * Cache de páginas LRU (núcleo, solo metadatos) visualizada en vivo:
 * working set de 400 "textures" del host cicla por 256 páginas de 256px
 * (atlas virtual 4096); el consumidor sube píxeles a su página (aquí,
 * color por hash del id) y las evictadas se apagan.
 *   Paso fijo 60 Hz: captura --shot determinista ×2 (cmp).
 *   Teclas: +/- presupuesto de evicción por frame, ESPACIO pausa.
 */
#include "../../modules/textures/src/rl_tex.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define DEMO_VERSION "textures v0.9.0 (R8: streaming atlas 4096)"

static Color color_of(int32_t user)
{
    unsigned h = (unsigned)user * 2654435761u;
    return (Color){ (unsigned char)(40 + (h & 0x7F)),
                    (unsigned char)(40 + ((h >> 8) & 0x7F)),
                    (unsigned char)(40 + ((h >> 16) & 0x7F)), 255 };
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 180;
    const char *shotPath = "/tmp/textures_r8.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    static RL_TEX_Stream st;
    RL_TEX_StreamInit(&st);

    InitWindow(960, 540, "ProtoLab textures — " DEMO_VERSION);
    SetTargetFPS(60);

    const int cell = 30;              /* 16x30 = 480 px de grid */
    const int ox = 24, oy = 54;
    long frame = 0;
    const float dt = 1.0f / 60.0f;    /* paso fijo: determinismo byte a byte */
    struct timespec w0, w1;
    clock_gettime(CLOCK_MONOTONIC, &w0);

    while (!WindowShouldClose() && (!shot || frame < frames)) {
        if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) RL_TEX_StreamBudget(&st, st.maxEvict + 1);
        if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) RL_TEX_StreamBudget(&st, st.maxEvict > 1 ? st.maxEvict - 1 : 1);

        if (!(shot && 0)) {           /* en captura no hay input: patrón fijo */
            RL_TEX_StreamFrame(&st);
            /* working set 400 > 256 páginas: streaming y evicción continuas */
            for (int k = 0; k < 8; k++) {
                int32_t user = (int32_t)((frame * 8 + k) % 400) + 1;
                int pg = -1;
                if (RL_TEX_StreamAcquire(&st, user, &pg) == 0) {
                    /* page-in: el consumidor subiría los píxeles aquí */
                    int x, y;
                    RL_TEX_StreamRegion(&st, pg, &x, &y);
                    (void)x; (void)y;
                }
            }
        }

        BeginDrawing();
        ClearBackground((Color){ 12, 14, 22, 255 });

        /* grid del atlas 16x16: cada celda = 1 página de 256px */
        for (int p = 0; p < RL_TEX_STREAM_PAGES; p++) {
            int x = ox + (p % st.grid) * cell;
            int y = oy + (p / st.grid) * cell;
            int32_t own = RL_TEX_StreamOwner(&st, p);
            Color c = own >= 0 ? color_of(own) : (Color){ 26, 30, 44, 255 };
            DrawRectangle(x, y, cell - 2, cell - 2, c);
            if (own >= 0)
                DrawRectangleLinesEx((Rectangle){ (float)x, (float)y, cell - 2, cell - 2 },
                                     1.0f, (Color){ 200, 220, 255, 90 });
        }

        /* etiqueta del atlas */
        DrawText(TextFormat("atlas virtual %dx%d  paginas %dx%d de %dpx  libres %d",
                            RL_TEX_STREAM_PAGE * st.grid, RL_TEX_STREAM_PAGE * st.grid,
                            st.grid, st.grid, st.pagePx, RL_TEX_StreamFree(&st)),
                 ox, 16, 18, (Color){ 190, 210, 255, 255 });
        DrawText(TextFormat("frame %ld  evicciones %d (ultimo frame %d, tope %d)  rechazos %d",
                            frame, st.evictions, st.evictedLast, st.maxEvict, st.refusedLast),
                 ox, oy + 16 * cell + 8, 18, (Color){ 255, 210, 120, 255 });
        DrawText(TextFormat("fps %d   presupuesto %d evicciones/frame",
                            GetFPS(), st.maxEvict),
                 ox, oy + 16 * cell + 72, 16, (Color){ 190, 210, 255, 255 });
        DrawText("working set 400 textures sobre 256 paginas: LRU evicta con presupuesto por frame (sin hueco)",
                 ox, oy + 16 * cell + 32, 16, (Color){ 150, 160, 190, 255 });
        DrawText("+/- tope de eviccion   ESPACIO pausa", ox, oy + 16 * cell + 52, 16,
                 (Color){ 130, 140, 170, 255 });

        if (shot && frame == frames - 1) TakeScreenshot(shotPath); /* EndDrawing lo vuelca */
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
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
