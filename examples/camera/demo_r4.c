// demo_r4.c — demo de Camara v0.3.0 (R4): orbita + entorno.
// Escena 3D de la epoca: grid terreno, cubos con niebla lineal por objeto
// (CPU, backend de shaders de RLSW pendiente), cielo por gradiente y tonemap.
//   Orbita  : la camara gira 20 grados/s alrededor del centro (toma reutilizada)
//   Teclas  : +/- radio, flechas elevacion, T tonemap, F niebla on/off
//   --shot  : captura al frame N (determinista x2 con cmp)
#include "rlc.h"
#include "rlc_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DEMO_VERSION "camera v0.6.0 (R4: orbita+entorno)"

int main(int argc, char **argv)
{
    int shot = 0, frames = 120;
    const char *shotPath = "/tmp/camera_r4.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    RLC_Init();

    // entorno: niebla gris-azulada, cielo de tarde, tonemap reinhard
    RLC_Env env;
    memset(&env, 0, sizeof env);
    env.fogColor[0] = 0.55f; env.fogColor[1] = 0.62f; env.fogColor[2] = 0.72f; env.fogColor[3] = 1.0f;
    env.fogNear = 12.0f; env.fogFar = 70.0f;
    env.skyTop[0] = 0.25f; env.skyTop[1] = 0.45f; env.skyTop[2] = 0.80f; env.skyTop[3] = 1.0f;
    env.skyBottom[0] = 0.85f; env.skyBottom[1] = 0.75f; env.skyBottom[2] = 0.60f; env.skyBottom[3] = 1.0f;
    env.tonemap = 1; env.exposure = 1.1f;
    RLC_SetEnv(&env);

    InitWindow(960, 540, "ProtoLab camera — " DEMO_VERSION);
    SetTargetFPS(60);

    Camera3D cam = { 0 };
    cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };   // RLC_Apply3D no toca 'up'
    float radius = 24.0f, elevation = 18.0f;

    long frame = 0;
    const float dt = 1.0f / 60.0f;   // paso fijo: determinismo byte a byte
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) radius -= 2.0f;
        if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) radius += 2.0f;
        if (IsKeyDown(KEY_UP)) elevation += 40.0f * dt;
        if (IsKeyDown(KEY_DOWN)) elevation -= 40.0f * dt;
        if (IsKeyPressed(KEY_T)) { env.tonemap = (env.tonemap + 1) % 3; RLC_SetEnv(&env); }
        if (IsKeyPressed(KEY_F)) {
            if (env.fogFar > 0.0f) env.fogFar = 0.0f; else env.fogFar = 70.0f;
            RLC_SetEnv(&env);
        }
        if (radius < 6.0f) radius = 6.0f;
        if (radius > 60.0f) radius = 60.0f;

        // orbita: 20 grados/s; la toma "orb" se REUTILIZA por nombre (sin realloc)
        RLC_Orbit orb;
        memset(&orb, 0, sizeof orb);
        orb.target[0] = 0.0f; orb.target[1] = 1.0f; orb.target[2] = 0.0f;
        orb.radius = radius;
        orb.azimuthDeg = 20.0f * dt * (float)frame;
        orb.elevationDeg = elevation;
        orb.fov = 60.0f;
        RLC_SetOrbitShot("orb", &orb);
        RLC_Tick(dt);

        BeginDrawing();
        RLC_Apply3D(&cam);
        RLC_ApplyEnv3D(&cam);          // clear color = cielo segun la vista
        BeginMode3D(cam);
            // terreno: grid de losetas, cada una con su niebla por distancia
            for (int gx = -6; gx <= 6; gx++) {
                for (int gz = -6; gz <= 6; gz++) {
                    float x = gx * 4.0f, z = gz * 4.0f;
                    float dist = sqrtf(x * x + z * z);
                    Color tile = ((gx + gz) & 1) ? (Color){ 70, 120, 80, 255 }
                                                 : (Color){ 90, 140, 95, 255 };
                    DrawCube((Vector3){ x, -0.25f, z }, 3.8f, 0.5f, 3.8f,
                             RLC_ObjectFog(tile, dist));
                }
            }
            // pilares de prueba de niebla: cuanto mas lejos, mas del color de niebla
            for (int i = 0; i < 5; i++) {
                float x = 10.0f + i * 9.0f;
                float dist = sqrtf(x * x);
                Color pil = (Color){ 200, 80, 60, 255 };
                DrawCube((Vector3){ x, 2.0f, -8.0f }, 2.0f, 4.0f, 2.0f,
                         RLC_ObjectFog(pil, dist));
                DrawCubeWires((Vector3){ x, 2.0f, -8.0f }, 2.0f, 4.0f, 2.0f,
                              RLC_ObjectFog((Color){ 40, 20, 20, 255 }, dist));
            }
            // actor central girando sobre si mismo
            float spin = (float)frame * 1.5f;
            DrawCube((Vector3){ 0, 1.0f, 0 }, 1.6f, 1.6f, 1.6f,
                     RLC_ObjectFog((Color){ 240, 200, 110, 255 }, 1.0f));
            DrawCubeWires((Vector3){ 0, 1.0f, 0 }, 1.7f, 1.7f, 1.7f,
                          (Color){ 255, 240, 200, 255 });
            (void)spin;
        EndMode3D();

        const RLC_Env *cur = RLC_GetEnv();
        DrawText(TextFormat("orbita: az=%.0f el=%.0f r=%.0f   niebla %.0f->%.0f   tonemap %d",
                            (double)orb.azimuthDeg, (double)elevation, (double)radius,
                            (double)cur->fogNear, (double)cur->fogFar, cur->tonemap),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText("+/- radio   flechas elevacion   T tonemap   F niebla",
                 12, 34, 16, (Color){ 150, 160, 190, 255 });
        if (shot && frame == frames - 1) TakeScreenshot(shotPath); // EndDrawing lo vuelca
        EndDrawing();
        frame++;
    }

    RLC_Shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
