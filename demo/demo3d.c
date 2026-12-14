// demo 3D de rlight3d — "el corredor de cubos": prueba de construccion de la
// iluminacion 3D. Todo lo que brilla es un objeto:
//   - 6 cubos de color en fila, cada uno EMISOR con su luz atada y su propio
//     efecto (pulso lento, fluorescente, flicker, strobe, vela, suave) y con
//     el color ciclando por HSV
//   - de vez en cuando TODOS se apagan a la vez (blackout con fade colectivo)
//   - una esfera oscura pasa rodando por delante: su huella XZ se talla como
//     oclusor cada frame -> sombras moviles sobre el suelo
// Sin sistemas especiales: AddTorch + Move/Fade/PlayStyle + CarveColumn.
//
// Telemetria: F1 panel, F2 liberar FPS, F3 lightmap suave/bloques.
// Uso: build/demo3d [--shot out.png n] [--t0 s] [--trail f] [--quality n]
//                    [--noblackout] [--steady]   (capturas deterministas)

#include "../src/rlight3d.h"
#include "telemetry.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 960
#define H 540

#define NCUBOS 6
static const float cuboX[NCUBOS] = { -8.0f, -4.8f, -1.6f, 1.6f, 4.8f, 8.0f };
#define CUBO_Z (-2.0f)
#define ESF_Z 0.5f

static int ids[NCUBOS];
static const char *styles[NCUBOS] = {
    RL_STYLE_SLOW_PULSE, RL_STYLE_FLUORESCENT, RL_STYLE_FLICKER2,
    RL_STYLE_FAST_STROBE, RL_STYLE_CANDLE, RL_STYLE_GENTLE_PULSE
};

static Color hsv(float h, float v)
{
    return ColorFromHSV(fmodf(h, 360.0f), 0.85f, v);
}

static void draw_scene(void)
{
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ 26, 22 }, (Color){ 96, 92, 88, 255 });
    DrawPlane((Vector3){ 0, 0.01f, ESF_Z }, (Vector2){ 26, 1.2f },
              (Color){ 60, 56, 52, 255 }); // carril de la esfera
}

// emisores: 2a pasada, ENCIMA del velo (el brillo es del objeto)
static void draw_emissives(float t, Color *cols)
{
    for (int i = 0; i < NCUBOS; i++) {
        float e = RLC_Effective(RL3D_Get(ids[i]), t);
        if (e < 0.02f) continue;
        Color c = cols[i];
        c.r = (unsigned char)(c.r * e);
        c.g = (unsigned char)(c.g * e);
        c.b = (unsigned char)(c.b * e);
        DrawCube((Vector3){ cuboX[i], 0.8f, CUBO_Z }, 1.0f, 1.0f, 1.0f, c);
    }
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 120, quality = 0;
    const char *shotPath = "shot3d.png";
    float trail = 0.0f, t0 = 0.0f;
    int noblackout = 0, steady = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--quality") && i + 1 < argc) quality = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--trail") && i + 1 < argc) trail = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--t0") && i + 1 < argc) t0 = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--noblackout")) noblackout = 1;
        else if (!strcmp(argv[i], "--steady")) steady = 1;
    }

    InitWindow(W, H, "rlight3d - corredor de cubos (F1 telemetria)");
    SetTargetFPS(60);

    RL3D_Init(-13, -11, 13, 11, 144, (Color){ 6, 6, 14, 255 });
    if (quality > 0) RL3D_SetQuality(quality);
    if (trail > 0.0f) RL3D_SetTrail(trail);
    RL3D_SetVeil(0.35f); // velo mas ligero: los efectos se tienen que VER

    for (int i = 0; i < NCUBOS; i++) {
        ids[i] = RL3D_AddTorch((Vector3){ cuboX[i], 0.6f, CUBO_Z }, 9.0f,
                               (Color){ 255, 255, 255, 255 }, 1.0f, 0.0f);
        RL3D_Get(ids[i])->selfR = 0.65f; // el cubo no se hace sombra a si mismo
        RL3D_SetOwner(ids[i], i + 1);
        RL3D_PlayStyle(ids[i], steady ? RL_STYLE_NORMAL : styles[i], 12.0f);
    }

    Camera cam = {
        .position = (Vector3){ 0.0f, 10.0f, 14.5f },
        .target = (Vector3){ 0.0f, 0.8f, -1.0f },
        .up = (Vector3){ 0.0f, 1.0f, 0.0f },
        .fovy = 45.0f,
        .projection = CAMERA_PERSPECTIVE,
    };

    RLTelemetry tl;
    RLT_Init(&tl);
    snprintf(tl.extra, 160, "F1 telemetria | blackout cada 14 s | esfera = sombra movil");

    Color cols[NCUBOS];
    int lastPhase = -1, prevSmooth = 1;
    int f = 0;
    while (!WindowShouldClose()) {
        // en captura headless todo va por frame (determinista); en vivo, por tiempo
        float t = shot ? (float)f / 60.0f + t0 : (float)GetTime() + t0;

        // color ciclando por cubo (cada uno va a su ritmo): luz Y emisor
        for (int i = 0; i < NCUBOS; i++) {
            cols[i] = hsv(t * 24.0f + i * 47.0f, 1.0f);
            RL3D_Get(ids[i])->color = cols[i];
        }

        // blackout colectivo: [9..9.8] fade out, [11.5..13] fade in
        float ph = fmodf(t, 14.0f);
        if (!noblackout) {
            if (ph >= 9.0f && ph < 9.8f && lastPhase < 9)
                for (int i = 0; i < NCUBOS; i++) RL3D_Fade(ids[i], 0.0f, 0.8f);
            else if (ph >= 11.5f && ph < 12.3f && (lastPhase < 11 || lastPhase > ph))
                for (int i = 0; i < NCUBOS; i++) RL3D_Fade(ids[i], 0.9f, 1.5f);
        }
        lastPhase = (int)ph;

        if (tl.smooth != prevSmooth) { RL3D_SetSmooth(tl.smooth); prevSmooth = tl.smooth; }

        // esfera que pasa rodando por delante de los cubos
        float sx = sinf(t * 0.45f) * 9.0f;

        // oclusores del frame: cubos + esfera (huella XZ -> sombras moviles)
        RL3D_ClearOccluders();
        for (int i = 0; i < NCUBOS; i++)
            RL3D_CarveColumn(cuboX[i] - 0.55f, CUBO_Z - 0.55f, 1.1f, 1.1f);
        RL3D_CarveColumn(sx - 0.55f, ESF_Z - 0.55f, 1.1f, 1.1f);

        BeginDrawing();
            ClearBackground((Color){ 6, 6, 14, 255 });
            BeginMode3D(cam);
                draw_scene();
                DrawSphere((Vector3){ sx, 0.9f, ESF_Z }, 0.9f, (Color){ 30, 32, 38, 255 });
                DrawSphereWires((Vector3){ sx, 0.9f, ESF_Z }, 0.9f, 6, 8, (Color){ 70, 74, 84, 255 });
                RL3D_ApplyFloor();    // charcos con sombras (cubos + esfera)
                RL3D_ApplyGlows(cam); // billboards aditivos (presencia)
            EndMode3D();
            RL3D_ApplyVeil();         // velo de oscuridad
            BeginMode3D(cam);         // 2a pasada: emisores ENCIMA del velo
                draw_emissives(t, cols);
            EndMode3D();
            snprintf(tl.extra, 160, "esfera x=%+.1f  fase=%.1f/14 s  (apagon en 9.0-11.5)",
                     sx, ph);
            RLT_Update(&tl, NCUBOS, 144);
        EndDrawing();

        f++;
        if (shot && f >= frames + 30) { TakeScreenshot(shotPath); break; }
    }

    RL3D_Shutdown();
    CloseWindow();
    return 0;
}
