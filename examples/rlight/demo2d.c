// demo 2D de rlight2d — "la sala oscura": prueba de construccion de la
// iluminacion 2D. SOLO el puntero es una fuente de luz en una sala a oscuras:
//   - mover el mouse ilumina alrededor (la luz ES el campo del nucleo)
//   - moverse rapido deja estela mas larga (decaimiento por frame, gratis)
//   - las columnas bloquean la luz -> sombras suaves con el mismo acabado
//     que la luz (lightmap bilinear, Diablo)
// Sin sistemas especiales: AddTorch + Move + SetTrail + CarveOccluder.
//
// Telemetria: F1 panel, F2 liberar FPS, F3 lightmap suave/bloques.
// Uso: build/demo2d [--shot out.png n] [--scale f] [--trail f]

#include "../../modulos/rlight/src/rlight2d.h"
#include "telemetry.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 960
#define H 540
#define TILE 40

static Rectangle colA = { 300, 150, 70, 70 };
static Rectangle colB = { 620, 330, 70, 70 };

static void draw_room(void)
{
    for (int y = 0; y < H / TILE; y++)
        for (int x = 0; x < W / TILE; x++)
            DrawRectangle(x*TILE, y*TILE, TILE, TILE,
                          ((x + y) % 2 == 0) ? (Color){ 92, 88, 84, 255 }
                                             : (Color){ 80, 76, 72, 255 });

    Color wall = { 70, 58, 46, 255 };
    DrawRectangle(0, 0, W, TILE, wall);
    DrawRectangle(0, H - TILE, W, TILE, wall);
    DrawRectangle(0, 0, TILE, H, wall);
    DrawRectangle(W - TILE, 0, TILE, H, wall);

    DrawRectangleRec(colA, wall);
    DrawRectangleRec(colB, wall);
    DrawRectangleLinesEx(colA, 2, (Color){ 48, 38, 30, 255 });
    DrawRectangleLinesEx(colB, 2, (Color){ 48, 38, 30, 255 });
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 120;
    const char *shotPath = "shot.png";
    float scale = 0.5f, trail = 0.9f;
    int quieto = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc) scale = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--trail") && i + 1 < argc) trail = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--quieto")) quieto = 1;
    }

    InitWindow(W, H, "rlight2d " RLIGHT_VERSION " - la sala oscura (el puntero es la luz)");
    SetTargetFPS(60);

    RL2D_Init(W, H, scale, (Color){ 4, 4, 10, 255 }); // casi negro: sala a oscuras
    RL2D_SetTrail(trail); // persistencia: cuanto mas rapido mueves, mas estela

    RL2D_CarveOccluder((Rectangle){ 0, 0, W, TILE });
    RL2D_CarveOccluder((Rectangle){ 0, H - TILE, W, TILE });
    RL2D_CarveOccluder((Rectangle){ 0, 0, TILE, H });
    RL2D_CarveOccluder((Rectangle){ W - TILE, 0, TILE, H });
    RL2D_CarveOccluder(colA);
    RL2D_CarveOccluder(colB);

    // el puntero: una unica luz punto, calida, sin ningun tratamiento especial
    int idLamp = RL2D_AddTorch((Vector2){ W/2, H/2 }, 210, (Color){ 255, 235, 190, 255 }, 1.0f, 0.12f);

    RLTelemetry tl;
    RLT_Init(&tl);
    snprintf(tl.extra[0], 160, "mueve el mouse: iluminas; rapido = estela");

    int f = 0;
    while (!WindowShouldClose()) {
        Vector2 p;
        if (quieto) // luz estatica: los defectos del halo no se promedian
            p = (Vector2){ 640, 270 };
        else if (shot) // captura headless: puntero simulado en un recorrido
            p = (Vector2){ W/2 + cosf(f * 0.05f) * 260.0f, H/2 + sinf(f * 0.08f) * 120.0f };
        else
            p = GetMousePosition();
        RL2D_Move(idLamp, p);

        BeginDrawing();
            ClearBackground(BLACK);
            draw_room();
            RL2D_ApplyDarkness(); // velo con sombras de columnas (bilinear)
            RL2D_ApplyGlows();    // brillo aditivo del puntero
            RLT_Update(&tl, 1, 1);
            DrawText(RLIGHT_VERSION, W - MeasureText(RLIGHT_VERSION, 16) - 12,
                     H - 24, 16, (Color){ 210, 210, 210, 255 });
        EndDrawing();

        f++;
        if (shot && f >= frames + 30) { TakeScreenshot(shotPath); break; }
    }

    RL2D_Shutdown();
    CloseWindow();
    return 0;
}
