// demo 3D de rlight3d: patio de mazmorra en 3D con antorchas y una luz que
// orbita dejando estela en el suelo.
//
// Uso:
//   build/demo3d                            # ventana normal
//   build/demo3d --shot out.png 90          # 90 frames, captura y sale
//   build/demo3d --trail 0.9                # estela larga en el suelo
//   build/demo3d --quality 5                # escalones retro

#include "../src/rlight3d.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 960
#define H 540

#define MUNDO 20.0f // el rect de mundo de la rejilla: [-MUNDO/2, MUNDO/2]^2

static void draw_scene(void)
{
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ MUNDO, MUNDO }, (Color){ 96, 92, 88, 255 });

    // columnas alrededor
    Color wall = { 74, 60, 48, 255 };
    for (int i = -2; i <= 2; i++) {
        DrawCube((Vector3){ i * 7.0f, 1.5f, -9.0f }, 1.5f, 3.0f, 1.5f, wall);
        DrawCubeWires((Vector3){ i * 7.0f, 1.5f, -9.0f }, 1.5f, 3.0f, 1.5f, (Color){ 50, 40, 32, 255 });
        DrawCube((Vector3){ i * 7.0f, 1.5f, 9.0f }, 1.5f, 3.0f, 1.5f, wall);
    }
    // un par de bloques de color para leer la orientacion
    DrawCube((Vector3){ -6.0f, 1.0f, 0.0f }, 2.0f, 2.0f, 2.0f, (Color){ 180, 40, 40, 255 });
    DrawCube((Vector3){ 6.0f, 1.0f, 0.0f }, 2.0f, 2.0f, 2.0f, (Color){ 40, 60, 180, 255 });
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 120, quality = 0;
    const char *shotPath = "shot3d.png";
    float trail = 0.0f;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--quality") && i + 1 < argc) quality = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--trail") && i + 1 < argc) trail = (float)atof(argv[++i]);
    }

    InitWindow(W, H, "rlight3d demo");
    SetTargetFPS(60);

    RL3D_Init(-MUNDO/2, -MUNDO/2, MUNDO/2, MUNDO/2, 120, (Color){ 10, 10, 28, 255 });
    if (quality > 0) RL3D_SetQuality(quality);
    if (trail > 0.0f) RL3D_SetTrail(trail);

    RL3D_AddTorch((Vector3){ -6.0f, 2.0f, -5.0f }, 6.0f, (Color){ 255, 150, 40, 255 }, 1.0f, 0.22f);
    RL3D_AddTorch((Vector3){ 6.0f, 2.0f, 5.0f }, 7.0f, (Color){ 70, 180, 255, 255 }, 0.9f, 0.15f);
    int orb = RL3D_AddLight((Vector3){ 0, 1.5f, 0 }, 5.0f, (Color){ 255, 240, 200, 255 }, 1.0f);

    Camera cam = {
        .position = (Vector3){ 0.0f, 13.0f, 16.0f },
        .target = (Vector3){ 0.0f, 0.0f, 0.0f },
        .up = (Vector3){ 0.0f, 1.0f, 0.0f },
        .fovy = 45.0f,
        .projection = CAMERA_PERSPECTIVE,
    };

    int f = 0;
    while (!WindowShouldClose()) {
        float t = (float)GetTime();

        if (!shot || f < frames) {
            RL3D_Get(orb)->x = cosf(t * 0.9f) * 8.0f;
            RL3D_Get(orb)->z = sinf(t * 0.9f) * 8.0f;
        }

        BeginDrawing();
            ClearBackground((Color){ 10, 10, 28, 255 });
            BeginMode3D(cam);
                draw_scene();
                RL3D_ApplyFloor();
                RL3D_ApplyGlows(cam);
            EndMode3D();
            RL3D_ApplyVeil();
        EndDrawing();

        f++;
        if (shot && f >= frames + 30) { // +30 frames congelado: captura fiable
            TakeScreenshot(shotPath);
            break;
        }
    }

    RL3D_Shutdown();
    CloseWindow();
    return 0;
}
