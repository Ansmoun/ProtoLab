// demo 3D de rlight3d — "patio del motor": todo lo que brilla es un objeto.
//   - braseros (cubos emisivos) con su luz ATADA: uno sube y baja (fade
//     automatico) y otro con light style de Quake (fluorescente)
//   - franja de lava emisiva: brilla sola sobre el velo
//   - lampara que se apaga y enciende
//   - columnas talladas como oclusores -> sombras reales en el suelo
//   - luz que orbita dejando estela
//
// Uso:
//   build/demo3d                            # ventana normal
//   build/demo3d --shot out.png 90          # captura y sale
//   build/demo3d --quality 5 --trail 0.85   # escalones retro + estela

#include "../src/rlight3d.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 960
#define H 540

#define MUNDO 20.0f // rect de mundo de la rejilla: [-MUNDO/2, MUNDO/2]^2

static int idBrmA, idBrmB, idLava, idLamp, idOrb;

static void draw_scene(void)
{
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ MUNDO, MUNDO }, (Color){ 96, 92, 88, 255 });

    Color wall = { 74, 60, 48, 255 };
    // muros traseros y frontales (tambien oclusores)
    for (int i = -2; i <= 2; i++) {
        DrawCube((Vector3){ i * 7.0f, 1.5f, -9.0f }, 1.5f, 3.0f, 1.5f, wall);
        DrawCube((Vector3){ i * 7.0f, 1.5f,  9.0f }, 1.5f, 3.0f, 1.5f, wall);
    }

    // columnas (ocultan luz -> sombras en el suelo)
    DrawCube((Vector3){ -6.0f, 1.5f, -5.5f }, 1.5f, 3.0f, 1.5f, wall);
    DrawCube((Vector3){  6.0f, 1.5f,  5.5f }, 1.5f, 3.0f, 1.5f, wall);

    // peanas de braseros y poste de lampara (sin brillo: el brillo es emisivo)
    DrawCylinder((Vector3){ -6.0f, 0.25f, -3.0f }, 0.55f, 0.7f, 0.5f, 10, (Color){ 60, 50, 40, 255 });
    DrawCylinder((Vector3){  6.0f, 0.25f,  3.0f }, 0.55f, 0.7f, 0.5f, 10, (Color){ 60, 50, 40, 255 });
    DrawCylinder((Vector3){  0.0f, 1.5f,  8.5f }, 0.12f, 0.12f, 3.0f, 8, (Color){ 55, 45, 36, 255 });

    // roca bajo la lava
    DrawCube((Vector3){ 3.0f, 0.05f, -7.8f }, 5.0f, 0.1f, 1.2f, (Color){ 45, 32, 28, 255 });
}

// emisores: se dibujan DESPUES de ApplyFloor y ApplyGlows (auto-iluminados,
// tecnica retro), dentro de BeginMode3D para que respeten la camara.
static void draw_emissives(float t)
{
    // lava
    DrawCube((Vector3){ 3.0f, 0.11f, -7.8f }, 5.0f, 0.08f, 1.0f, (Color){ 255, 110, 20, 255 });
    for (int i = 0; i < 5; i++) {
        float bx = 1.2f + i * 0.9f + sinf(t * 1.3f + i * 2.1f) * 0.2f;
        DrawSphere((Vector3){ bx, 0.18f, -7.8f }, 0.12f, (Color){ 255, 200, 60, 255 });
    }

    // fuego de los braseros (tamano segun intensidad efectiva)
    float eA = RLC_Effective(RL3D_Get(idBrmA), t);
    float eB = RLC_Effective(RL3D_Get(idBrmB), t);
    DrawCube((Vector3){ -6.0f, 0.85f, -3.0f }, 0.7f, 0.6f + 0.5f * eA, 0.7f,
             (Color){ 255, 150, 40, 255 });
    DrawCube((Vector3){  6.0f, 0.85f,  3.0f }, 0.7f, 0.6f + 0.5f * eB, 0.7f,
             (Color){ 255, 170, 60, 255 });

    // bombilla de la lampara
    float eL = RLC_Effective(RL3D_Get(idLamp), t);
    DrawSphere((Vector3){ 0.0f, 3.1f, 8.5f }, 0.28f,
               (Color){ (unsigned char)(60 + 195 * eL), 220, 255, 255 });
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

    InitWindow(W, H, "rlight3d demo - patio del motor");
    SetTargetFPS(60);

    RL3D_Init(-MUNDO/2, -MUNDO/2, MUNDO/2, MUNDO/2, 120, (Color){ 10, 10, 28, 255 });
    if (quality > 0) RL3D_SetQuality(quality);
    if (trail > 0.0f) RL3D_SetTrail(trail);

    // oclusores: muros + columnas (huella XZ -> sombras en el suelo)
    for (int i = -2; i <= 2; i++) {
        RL3D_CarveColumn(i * 7.0f - 0.75f, -9.75f, 1.5f, 1.5f);
        RL3D_CarveColumn(i * 7.0f - 0.75f,  8.25f, 1.5f, 1.5f);
    }
    RL3D_CarveColumn(-6.75f, -6.25f, 1.5f, 1.5f);
    RL3D_CarveColumn( 5.25f,  4.75f, 1.5f, 1.5f);

    // brasero A: sube y baja solo (fade); su luz es bloqueada por columnas
    idBrmA = RL3D_AddTorch((Vector3){ -6.0f, 0.9f, -3.0f }, 7.0f,
                           (Color){ 255, 150, 40, 255 }, 0.9f, 0.0f);
    RL3D_SetOwner(idBrmA, 1);

    // brasero B: fluorescente de Quake
    idBrmB = RL3D_AddTorch((Vector3){ 6.0f, 0.9f, 3.0f }, 6.0f,
                           (Color){ 255, 170, 60, 255 }, 0.9f, 0.0f);
    RL3D_PlayStyle(idBrmB, RL_STYLE_FLUORESCENT, 12.0f);

    // lava emisiva: su luz no es bloqueada (brilla desde el suelo)
    idLava = RL3D_AddTorch((Vector3){ 3.0f, 0.3f, -7.8f }, 5.0f,
                           (Color){ 255, 120, 20, 255 }, 0.8f, 0.0f);
    RL3D_SetBlocked(idLava, false);

    // lampara: se apaga y enciende (fade); despejada para leerla mejor
    idLamp = RL3D_AddTorch((Vector3){ 0.0f, 3.0f, 8.5f }, 6.5f,
                           (Color){ 120, 220, 255, 255 }, 0.95f, 0.0f);
    RL3D_SetBlocked(idLamp, false);

    // luz que orbita con estela
    idOrb = RL3D_AddLight((Vector3){ 0, 1.5f, 0 }, 5.0f, (Color){ 255, 240, 200, 255 }, 1.0f);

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

        // brasero A: ciclo respirar (sube y baja)
        float ph = fmodf(t, 10.0f);
        if (ph < 5.0f && !RL3D_Get(idBrmA)->fading && RL3D_Get(idBrmA)->intensity < 0.8f)
            RL3D_Fade(idBrmA, 0.9f, 2.0f);
        else if (ph >= 5.0f && !RL3D_Get(idBrmA)->fading && RL3D_Get(idBrmA)->intensity > 0.2f)
            RL3D_Fade(idBrmA, 0.1f, 2.0f);

        // lampara: apagar y encender
        float pl = fmodf(t, 14.0f);
        if (pl < 1.0f && !RL3D_Get(idLamp)->fading && RL3D_Get(idLamp)->intensity > 0.5f)
            RL3D_Fade(idLamp, 0.02f, 1.5f);
        else if (pl >= 7.0f && pl < 8.0f && !RL3D_Get(idLamp)->fading && RL3D_Get(idLamp)->intensity < 0.5f)
            RL3D_Fade(idLamp, 0.95f, 1.5f);

        RL3D_Move(idOrb, (Vector3){ cosf(t * 0.9f) * 8.0f, 1.5f, sinf(t * 0.9f) * 8.0f });

        BeginDrawing();
            ClearBackground((Color){ 10, 10, 28, 255 });
            BeginMode3D(cam);
                draw_scene();
                RL3D_ApplyFloor();      // charcos con sombras y estela
                RL3D_ApplyGlows(cam);   // billboards aditivos (presencia)
            EndMode3D();
            RL3D_ApplyVeil();           // velo de oscuridad
            BeginMode3D(cam);           // 2a pasada: emisores ENCIMA del velo
                draw_emissives(t);      // (lavas, fuegos, bombillas brillan)
            EndMode3D();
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
