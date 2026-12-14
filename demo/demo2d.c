// demo 2D de rlight2d: mazmorra procedural, 3 antorchas de colores y una luz
// que sigue al jugador (recorrido automatico).
//
// Uso:
//   build/demo2d                            # ventana normal
//   build/demo2d --shot out.png 90          # 90 frames, captura y sale
//   build/demo2d --quality 5 --trail 0.85   # escalones retro + estela
//   build/demo2d --scale 0.5                # lightmap a media resolucion

#include "../src/rlight2d.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 960
#define H 540
#define TILE 40

static void draw_scene(void)
{
    for (int y = 0; y < H / TILE; y++) {
        for (int x = 0; x < W / TILE; x++) {
            Color c = ((x + y) % 2 == 0) ? (Color){ 96, 92, 88, 255 }
                                         : (Color){ 82, 78, 74, 255 };
            DrawRectangle(x*TILE, y*TILE, TILE, TILE, c);
        }
    }
    Color wall = { 74, 60, 48, 255 };
    DrawRectangle(0, 0, W, TILE, wall);
    DrawRectangle(0, H - TILE, W, TILE, wall);
    DrawRectangle(0, 0, TILE, H, wall);
    DrawRectangle(W - TILE, 0, TILE, H, wall);
    for (int i = 1; i <= 3; i++) {
        DrawRectangle(i*220, 200, TILE*2, TILE*2, wall);
        DrawRectangleLinesEx((Rectangle){ i*220, 200, TILE*2, TILE*2 }, 2,
                             (Color){ 50, 40, 32, 255 });
    }
    DrawCircle(860, 480, 10, (Color){ 220, 214, 190, 255 });
    DrawCircle(856, 478, 2, BLACK);
    DrawCircle(864, 478, 2, BLACK);
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 90, quality = 0;
    const char *shotPath = "shot.png";
    float scale = 0.25f, trail = 0.0f;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--quality") && i + 1 < argc) quality = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc) scale = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--trail") && i + 1 < argc) trail = (float)atof(argv[++i]);
    }

    InitWindow(W, H, "rlight2d demo");
    SetTargetFPS(60);

    RL2D_Init(W, H, scale, (Color){ 10, 10, 28, 255 }); // azul nocturno
    if (quality > 0) RL2D_SetQuality(quality);
    if (trail > 0.0f) RL2D_SetTrail(trail);

    RL2D_AddTorch((Vector2){ 200, 150 }, 160, (Color){ 255, 150, 40, 255 }, 1.0f, 0.22f);
    RL2D_AddTorch((Vector2){ 740, 400 }, 200, (Color){ 70, 180, 255, 255 }, 0.9f, 0.15f);
    RL2D_AddTorch((Vector2){ 560, 130 }, 130, (Color){ 255, 70, 150, 255 }, 0.8f, 0.25f);
    int player = RL2D_AddLight((Vector2){ W/2, H/2 }, 230, (Color){ 255, 240, 200, 255 }, 0.9f);

    int f = 0;
    while (!WindowShouldClose()) {
        float t = (float)GetTime();

        if (!shot || f < frames) {
            Vector2 pp = { W/2 + cosf(t * 0.7f) * 180.0f, H/2 + sinf(t * 1.1f) * 100.0f };
            RL2D_Get(player)->x = pp.x;
            RL2D_Get(player)->y = pp.y;
        }

        BeginDrawing();
            ClearBackground(BLACK);
            draw_scene();
            RL2D_Composite();
        EndDrawing();

        f++;
        if (shot && f >= frames + 30) { // +30 frames congelado: captura fiable
            TakeScreenshot(shotPath);
            break;
        }
    }

    RL2D_Shutdown();
    CloseWindow();
    return 0;
}
