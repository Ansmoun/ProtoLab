// demo 3D de rlight3d — "el corredor de cubos" v2: prueba de construccion de
// la iluminacion 3D en una sala COMPLETAMENTE oscura (ambient 0, velo opaco):
//   - 6 cubos de color en fila, cada uno EMISOR con su propio efecto (pulso,
//     fluorescente, flicker, strobe, vela, suave); cada cubo MANTIENE su color
//     ~9 s (transicion suave de 1.2 s) para poder comparar efectos
//   - coreografia de 30 s: la esfera cruza (sombras moviles), DESPUES sale del
//     cuadro, los cubos se apagan a la vez y la sala queda a negro total
//     (prueba de la oscuridad base), y al reencender la esfera vuelve a cruzar
//   - el velo se dibuja ANTES que los charcos: la luz se suma sobre la sala
//     negra, como en la 2D; la esfera se ve como silueta contra los charcos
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

#define CICLO 30.0f
#define CRUCE1_INI 0.0f
#define CRUCE1_FIN 11.0f
#define FADE_OUT 11.0f
#define FADE_IN 18.0f
#define CRUCE2_INI 19.5f

static int ids[NCUBOS];
// estilos del demo: efectos de AMPLITUD (nivel entre ~1/3 y maximo) para que
// los 6 cubos se vean a la vez y los efectos se puedan comparar
static const char *styles[NCUBOS] = {
    "nopqrstuvwxyzzyxwvuts", // 1: pulso lento (senoidal)
    "mmmamlmmammlamm",       // 2: fluorescente con trastabillos
    "mkmzmkmmzmkmm",         // 3: flicker doble
    "mzmzmzmmzmz",           // 4: strobe rapido
    0,                       // 5: vela -> flicker analogico del motor
    "uvwxyzabcdedcba",       // 6: respiracion suave
};

static Color hsv(float h, float v)
{
    return ColorFromHSV(fmodf(h, 360.0f), 0.85f, v);
}

static Color mezcla(Color a, Color b, float k)
{
    Color c;
    c.r = (unsigned char)(a.r + (b.r - a.r) * k);
    c.g = (unsigned char)(a.g + (b.g - a.g) * k);
    c.b = (unsigned char)(a.b + (b.b - a.b) * k);
    c.a = 255;
    return c;
}

// cada cubo MANTIENE su color ~9 s; cambio suave de 1.2 s al empezar el ciclo
static Color color_de_cubo(int i, float t)
{
    float ct = fmodf(t + i * 2.5f, 9.0f);
    float hue = (float)(int)(ct / 9.0f) * 53.0f + i * 61.0f;
    float k = (ct < 1.2f) ? ct / 1.2f : 1.0f;
    return mezcla(hsv(hue - 53.0f, 1.0f), hsv(hue, 1.0f), k);
}

static void draw_scene(void)
{
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ 26, 22 }, (Color){ 96, 92, 88, 255 });
    DrawPlane((Vector3){ 0, 0.01f, ESF_Z }, (Vector2){ 26, 1.2f },
              (Color){ 60, 56, 52, 255 }); // carril de la esfera
}

static float esfera_x(float ph)
{
    if (ph < CRUCE1_FIN)
        return -9.0f + 18.0f * ph / (CRUCE1_FIN - CRUCE1_INI);
    if (ph >= CRUCE2_INI)
        return 9.0f - 18.0f * (ph - CRUCE2_INI) / (CICLO - CRUCE2_INI);
    return 99.0f; // fuera de la sala durante el apagon
}

static int esfera_visible(float ph)
{
    return ph < CRUCE1_FIN || ph >= CRUCE2_INI;
}

// emisores: ultima pasada, ENCIMA de todo (el brillo es del objeto)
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
    int noblackout = 0, steady = 0, noesfera = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--quality") && i + 1 < argc) quality = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--trail") && i + 1 < argc) trail = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--t0") && i + 1 < argc) t0 = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--noblackout")) noblackout = 1;
        else if (!strcmp(argv[i], "--steady")) steady = 1;
        else if (!strcmp(argv[i], "--noesfera")) noesfera = 1;
    }

    InitWindow(W, H, "rlight3d - corredor de cubos (F1 telemetria)");
    SetTargetFPS(60);

    RL3D_Init(-13, -11, 13, 11, 144, (Color){ 0, 0, 0, 255 }); // sala oscura
    if (quality > 0) RL3D_SetQuality(quality);
    if (trail > 0.0f) RL3D_SetTrail(trail);
    RL3D_SetVeil(1.0f); // el velo tapa el mundo; la luz se suma ENCIMA (charcos)

    for (int i = 0; i < NCUBOS; i++) {
        ids[i] = RL3D_AddTorch((Vector3){ cuboX[i], 0.6f, CUBO_Z }, 9.0f,
                               (Color){ 255, 255, 255, 255 }, 1.0f, 0.0f);
        RL3D_Get(ids[i])->selfR = 0.65f; // el cubo no se hace sombra a si mismo
        RL3D_SetOwner(ids[i], i + 1);
        if (i == 4) RL3D_Get(ids[i])->flicker = 0.22f; // la vela respira sola
        else if (!steady && styles[i]) RL3D_PlayStyle(ids[i], styles[i], 12.0f);
        else RL3D_PlayStyle(ids[i], RL_STYLE_NORMAL, 12.0f);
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
    snprintf(tl.extra, 160, "cruce 30 s | apagon con sala vacia | F1 telemetria");

    Color cols[NCUBOS];
    float prevPh = -1.0f;
    int prevSmooth = 1;
    int f = 0;
    while (!WindowShouldClose()) {
        // en captura headless todo va por frame (determinista); en vivo, por tiempo
        float t = shot ? (float)f / 60.0f + t0 : (float)GetTime() + t0;
        float ph = fmodf(t, CICLO);

        for (int i = 0; i < NCUBOS; i++) {
            cols[i] = color_de_cubo(i, t);
            RL3D_Get(ids[i])->color = cols[i];
        }

        // apagon SOLO con la sala vacia: fade out al salir la esfera (11 s),
        // negro total hasta los 18 s, fade in y vuelve a cruzar
        if (!noblackout) {
            if (prevPh < FADE_OUT && ph >= FADE_OUT)
                for (int i = 0; i < NCUBOS; i++) RL3D_Fade(ids[i], 0.0f, 0.8f);
            if (prevPh < FADE_IN && ph >= FADE_IN)
                for (int i = 0; i < NCUBOS; i++) RL3D_Fade(ids[i], 0.9f, 1.5f);
        }
        prevPh = ph;

        if (tl.smooth != prevSmooth) { RL3D_SetSmooth(tl.smooth); prevSmooth = tl.smooth; }

        float sx = esfera_x(ph);
        int esfOk = esfera_visible(ph) && !noesfera;

        // oclusores del frame: cubos + esfera (huella XZ -> sombras moviles)
        RL3D_ClearOccluders();
        for (int i = 0; i < NCUBOS; i++)
            RL3D_CarveColumn(cuboX[i] - 0.55f, CUBO_Z - 0.55f, 1.1f, 1.1f);
        if (esfOk)
            RL3D_CarveColumn(sx - 0.55f, ESF_Z - 0.55f, 1.1f, 1.1f);

        BeginDrawing();
            ClearBackground(BLACK);
            BeginMode3D(cam);
                draw_scene(); // queda bajo el velo: sala oscura
            EndMode3D();
            RL3D_ApplyVeil(); // tapa el mundo (ambient 0 -> negro opaco)
            BeginMode3D(cam);
                RL3D_ApplyFloor(); // charcos aditivos SOBRE la sala negra
                if (esfOk) {
                    DrawSphere((Vector3){ sx, 0.9f, ESF_Z }, 0.9f,
                               (Color){ 30, 32, 38, 255 });
                    DrawSphereWires((Vector3){ sx, 0.9f, ESF_Z }, 0.9f, 6, 8,
                                    (Color){ 70, 74, 84, 255 });
                }
                RL3D_ApplyGlows(cam); // billboards aditivos (presencia)
                draw_emissives(t, cols);
            EndMode3D();
            snprintf(tl.extra, 160, "%s  esfera x=%+.1f  t=%.0f/30 s",
                     ph < CRUCE1_FIN ? "cruce I->D (prueba de sombras)" :
                     ph < CRUCE2_INI ? "APAGON: sala completamente oscura" :
                                       "cruce D->I (prueba de sombras)",
                     esfOk ? sx : 0.0f, ph);
            RLT_Update(&tl, NCUBOS, 144);
        EndDrawing();

        f++;
        if (shot && f >= frames + 30) { TakeScreenshot(shotPath); break; }
    }

    RL3D_Shutdown();
    CloseWindow();
    return 0;
}
