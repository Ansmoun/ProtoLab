// demo 2D de rlight2d — "sala del motor": todo lo que brilla es un objeto.
//   - antorcha de muro (spot) con light style de Quake -> sombras detras de columnas
//   - brasero A que sube y baja (fade automatico) y brasero B fluorescente
//   - lava emisiva: se ve brillante porque se dibuja ENCIMA del velo
//   - lampara que se apaga y enciende (fade)
//   - luz del jugador orbitando con estela
//
// Uso:
//   build/demo2d                            # ventana normal
//   build/demo2d --shot out.png 90          # captura y sale
//   build/demo2d --quality 5 --trail 0.85   # escalones retro + estela

#include "../src/rlight2d.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 960
#define H 540
#define TILE 40

static Rectangle colA = { 660, 200, 80, 80 };  // columna bajo la antorcha
static Rectangle colB = { 300, 340, 80, 80 };
static Rectangle lava  = { 380, 460, 240, 36 };
static Vector2 brmA = { 140, 170 };
static Vector2 brmB = { 220, 430 };
static Vector2 torch = { 740, 70 };
static Vector2 lamp  = { 840, 160 };

static int idBrmA, idBrmB, idTorch, idLava, idLamp, idOrb;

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

    // columnas (ocultan luz)
    DrawRectangleRec(colA, wall);
    DrawRectangleRec(colB, wall);
    DrawRectangleLinesEx(colA, 2, (Color){ 50, 40, 32, 255 });
    DrawRectangleLinesEx(colB, 2, (Color){ 50, 40, 32, 255 });

    // peanas de los braseros y cuerpo de la lampara (sin brillo: el brillo
    // es emisivo y se dibuja despues del velo)
    DrawCircleV(brmA, 16, (Color){ 60, 50, 40, 255 });
    DrawCircleV(brmB, 16, (Color){ 60, 50, 40, 255 });
    DrawRectangle(lamp.x - 4, lamp.y, 8, 30, (Color){ 55, 45, 36, 255 });

    // roca bajo la lava
    DrawRectangleRec(lava, (Color){ 45, 32, 28, 255 });
}

// emisores: se dibujan ENCIMA del velo (auto-iluminados, tecnica retro)
static void draw_emissives(float t)
{
    // lava
    DrawRectangleRec(lava, (Color){ 255, 110, 20, 255 });
    for (int i = 0; i < 9; i++) {
        float bx = lava.x + 16 + i * 25 + sinf(t * 1.3f + i * 2.1f) * 6;
        float by = lava.y + 18 + cosf(t * 1.7f + i * 1.3f) * 5;
        DrawCircle((int)bx, (int)by, 5, (Color){ 255, 200, 60, 255 });
    }

    // llamas de braseros (tamano segun intensidad efectiva)
    float eA = RLC_Effective(RL2D_Get(idBrmA), t);
    float eB = RLC_Effective(RL2D_Get(idBrmB), t);
    DrawCircleV(brmA, 6 + 8 * eA, (Color){ 255, 170, 40, 255 });
    DrawCircleV(brmB, 6 + 8 * eB, (Color){ 255, 190, 90, 255 });

    // bombilla de la lampara
    float eL = RLC_Effective(RL2D_Get(idLamp), t);
    if (eL > 0.05f)
        DrawCircleV(lamp, 10, (Color){ (unsigned char)(120 + 135 * eL), 220, 255, 255 });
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

    InitWindow(W, H, "rlight2d demo - sala del motor");
    SetTargetFPS(60);

    RL2D_Init(W, H, scale, (Color){ 10, 10, 28, 255 });
    if (quality > 0) RL2D_SetQuality(quality);
    if (trail > 0.0f) RL2D_SetTrail(trail);

    // oclusores: muros + columnas (proyectan sombras reales en el velo)
    RL2D_CarveOccluder((Rectangle){ 0, 0, W, TILE });
    RL2D_CarveOccluder((Rectangle){ 0, H - TILE, W, TILE });
    RL2D_CarveOccluder((Rectangle){ 0, 0, TILE, H });
    RL2D_CarveOccluder((Rectangle){ W - TILE, 0, TILE, H });
    RL2D_CarveOccluder(colA);
    RL2D_CarveOccluder(colB);

    // antorcha de muro: SPOT con light style de Quake (flicker irregular)
    idTorch = RL2D_AddTorch(torch, 420, (Color){ 255, 150, 40, 255 }, 1.0f, 0.0f);
    RL2D_SetSpot(idTorch, (Vector2){ 0, 1 }, 0.8f);
    RL2D_PlayStyle(idTorch, RL_STYLE_FLICKER2, 12.0f);

    // brasero A: sube y baja solo (fade)
    idBrmA = RL2D_AddTorch(brmA, 210, (Color){ 255, 160, 50, 255 }, 0.9f, 0.0f);
    RL2D_SetOwner(idBrmA, 1);

    // brasero B: fluorescente de Quake
    idBrmB = RL2D_AddTorch(brmB, 180, (Color){ 255, 180, 70, 255 }, 0.9f, 0.0f);
    RL2D_PlayStyle(idBrmB, RL_STYLE_FLUORESCENT, 12.0f);

    // lava emisiva: su luz no es bloqueada (brilla desde el suelo)
    idLava = RL2D_AddTorch((Vector2){ lava.x + lava.width/2, lava.y }, 150,
                           (Color){ 255, 120, 20, 255 }, 0.8f, 0.0f);
    RL2D_SetBlocked(idLava, false);

    // lampara: se apaga y enciende (fade); despejada de sombras para el demo
    idLamp = RL2D_AddTorch(lamp, 260, (Color){ 120, 220, 255, 255 }, 0.95f, 0.0f);
    RL2D_SetBlocked(idLamp, false);

    // jugador orbitando con estela
    idOrb = RL2D_AddTorch((Vector2){ W/2, H/2 }, 190, (Color){ 255, 240, 200, 255 }, 0.9f, 0.0f);

    int f = 0;
    while (!WindowShouldClose()) {
        float t = (float)GetTime();

        // brasero A: ciclo respirar (sube y baja)
        float ph = fmodf(t, 10.0f);
        if (ph < 5.0f && !RL2D_Get(idBrmA)->fading && RL2D_Get(idBrmA)->intensity < 0.8f)
            RL2D_Fade(idBrmA, 0.9f, 2.0f);
        else if (ph >= 5.0f && !RL2D_Get(idBrmA)->fading && RL2D_Get(idBrmA)->intensity > 0.2f)
            RL2D_Fade(idBrmA, 0.1f, 2.0f);

        // lampara: apagar y encender
        float pl = fmodf(t, 14.0f);
        if (pl < 1.0f && !RL2D_Get(idLamp)->fading && RL2D_Get(idLamp)->intensity > 0.5f)
            RL2D_Fade(idLamp, 0.02f, 1.5f);
        else if (pl >= 7.0f && pl < 8.0f && !RL2D_Get(idLamp)->fading && RL2D_Get(idLamp)->intensity < 0.5f)
            RL2D_Fade(idLamp, 0.95f, 1.5f);

        Vector2 pp = { W/2 + cosf(t * 0.7f) * 170.0f, H/2 + sinf(t * 1.1f) * 90.0f };
        RL2D_Move(idOrb, pp);

        BeginDrawing();
            ClearBackground(BLACK);
            draw_scene();
            RL2D_ApplyDarkness();  // velo con sombras de columnas
            draw_emissives(t);     // emisores ENCIMA del velo
            RL2D_ApplyGlows();     // brillo aditivo
        EndDrawing();

        f++;
        if (shot && f >= frames + 30) {
            TakeScreenshot(shotPath);
            break;
        }
    }

    RL2D_Shutdown();
    CloseWindow();
    return 0;
}
