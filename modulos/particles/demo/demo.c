// demo.c — demo de Particulas (modulo 1): "la forja".
// Un yunque central: humo (alpha, sube, crece y se apaga), chispas del
// golpe (aditivas, gravedad, friccion) y lluvia de la nave (recta, cae).
//   ESPACIO  golpe del martillo: burst de chispas + trauma a la camara (API)
//   R        lluvia on/off        H  humo on/off
//   F2/F3/F4 escalones de calidad 0-3 de particulas (presupuesto visible)
// El demo SE MIDE con Telemetria (14) por su API publica (dependencia
// declarada) y SACUDE con Camara (3) por su API publica.

#include "rlpt.h"
#include "rlpt_raylib.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "rlc.h"
#include "rlc_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DEMO_VERSION "particles v0.1.0"

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "/tmp/particles_shot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    RLPT_Init(20261215u);                      // semilla fija: mismo guion
    RLPT_SetQuality(3);

    // humo de la fragua: alpha, sube lento, crece y se apaga
    RLPT_Emitter smoke;
    memset(&smoke, 0, sizeof smoke);
    smoke.pos[0] = 480; smoke.pos[1] = 400;
    smoke.dir[1] = -1.0f;
    smoke.spread = 0.35f;
    smoke.speed = 40.0f; smoke.speedJitter = 0.3f;
    smoke.rate = 25.0f;
    smoke.life0 = 1.6f; smoke.life1 = 2.4f;
    smoke.size0 = 6.0f; smoke.size1 = 26.0f;
    smoke.col0[0] = 0.45f; smoke.col0[1] = 0.45f; smoke.col0[2] = 0.5f; smoke.col0[3] = 0.55f;
    smoke.col1[0] = 0.2f;  smoke.col1[1] = 0.2f;  smoke.col1[2] = 0.25f; smoke.col1[3] = 0.0f;
    smoke.drag = 0.8f;
    smoke.maxLive = 160;
    int idSmoke = RLPT_AddEmitter(&smoke);

    // chispas del martillo: aditivas, explotan y caen con gravedad
    RLPT_Emitter sparks;
    memset(&sparks, 0, sizeof sparks);
    sparks.pos[0] = 480; sparks.pos[1] = 430;
    sparks.dir[1] = -1.0f;
    sparks.spread = 1.1f;
    sparks.speed = 260.0f; sparks.speedJitter = 0.6f;
    sparks.rate = 0.0f; sparks.burst = 60;
    sparks.life0 = 0.4f; sparks.life1 = 0.9f;
    sparks.size0 = 3.5f; sparks.size1 = 0.5f;
    sparks.col0[0] = 1.0f; sparks.col0[1] = 0.9f; sparks.col0[2] = 0.4f; sparks.col0[3] = 1.0f;
    sparks.col1[0] = 1.0f; sparks.col1[1] = 0.25f; sparks.col1[2] = 0.05f; sparks.col1[3] = 0.0f;
    sparks.gravity[1] = 500.0f;
    sparks.drag = 1.5f;
    sparks.maxLive = 120;
    int idSparks = RLPT_AddEmitter(&sparks);

    // lluvia de la nave: rayo recto hacia abajo, muere al "suelo"
    RLPT_Emitter rain;
    memset(&rain, 0, sizeof rain);
    rain.pos[0] = 480; rain.pos[1] = -20;
    rain.area[0] = 480.0f;                 // llueve a lo ancho de la nave
    rain.dir[1] = 1.0f;
    rain.speed = 700.0f; rain.speedJitter = 0.15f;
    rain.rate = 120.0f;
    rain.life0 = 0.85f; rain.life1 = 0.85f;
    rain.size0 = 2.0f; rain.size1 = 2.0f;
    rain.col0[0] = 0.5f; rain.col0[1] = 0.7f; rain.col0[2] = 1.0f; rain.col0[3] = 0.55f;
    rain.col1[0] = 0.5f; rain.col1[1] = 0.7f; rain.col1[2] = 1.0f; rain.col1[3] = 0.1f;
    rain.maxLive = 130;
    int idRain = RLPT_AddEmitter(&rain);

    // camara del laboratorio: plano fijo con trauma al martillazo
    RLC_Init();
    RLC_SetShake(1.5f, 12.0f, 2.0f);
    int camId = RLC_AddShot2D("forja", 480, 270, 1.0f, 0.0f);
    RLC_Go(camId, 0);

    RLT_Init(16.6);
    RLT_Budget("particles_tick", 0.05f);

    InitWindow(960, 540, "ProtoLab particles — " DEMO_VERSION " (la forja)");
    SetTargetFPS(60);
    RLTO_SetQuality(shot ? 0 : 2);
    RLTO_SetScale(20.0f);

    Camera2D cam = { 0 };
    cam.offset.x = 480; cam.offset.y = 270;

    long frame = 0;
    int rainOn = 1;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        RLTO_Hotkeys();
        if (IsKeyPressed(KEY_SPACE)) { RLPT_Burst(idSparks); RLC_Trauma(0.6f); }
        if (IsKeyPressed(KEY_R)) rainOn = !rainOn;
        if (IsKeyPressed(KEY_H)) { static int on = 1; on = !on; RLPT_SetEmitterPos(idSmoke, on ? (float[3]){480,400,0} : (float[3]){480,9999,0}); }
        if (IsKeyPressed(KEY_F2)) RLPT_SetQuality(0);
        if (IsKeyPressed(KEY_F3)) RLPT_SetQuality(2);
        if (IsKeyPressed(KEY_F4)) RLPT_SetQuality(3);
        RLPT_SetEmitterPos(idRain, rainOn ? (float[3]){480,-20,0} : (float[3]){480,9999,0});

        const float dt = shot ? 1.0f / 60.0f : GetFrameTime();
        RLT_FrameBegin();
        { RLT_SCOPE(z, "particles_tick");
            RLPT_Tick(dt);
            RLC_Tick(dt);
        RLT_ENDZ(z); }

        RLT_Begin("render");
        RLC_Apply2D(&cam);
        BeginMode2D(cam);
            ClearBackground((Color){ 14, 13, 18, 255 });

            // la nave: pared y suelo de la fragua
            DrawRectangle(0, 500, 960, 40, (Color){ 40, 34, 30, 255 });
            DrawRectangle(0, 0, 960, 30, (Color){ 30, 28, 36, 255 });
            // el yunque
            DrawRectangle(430, 430, 100, 24, (Color){ 70, 70, 78, 255 });
            DrawRectangle(450, 454, 60, 46, (Color){ 55, 55, 62, 255 });

            // lluvia DETRAS del humo (alpha normal, sin additive)
            RLPT_Draw2D(0);
            // chispas ENCIMA con blending aditivo (el truco de la epoca)
            RLPT_Draw2D(1);
        EndMode2D();

        DrawText(TextFormat("vivas: %d   calidad: %d   lluvia: %s",
                            RLPT_LiveCount(), RLPT_Quality(), rainOn ? "ON" : "OFF"),
                 12, 12, 18, (Color){ 200, 220, 255, 255 });
        DrawText("ESPACIO martillazo   R lluvia   F2/F3/F4 calidad",
                 12, 34, 16, (Color){ 150, 160, 190, 255 });

        RLTO_Draw();
        EndDrawing();
        RLT_End();

        RLT_Gauge("particulas_vivas", (double)RLPT_LiveCount());
        RLT_Gauge("trauma", (double)RLC_TraumaLevel());
        RLT_FrameEnd();
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        frame++;
    }

    RLPT_Shutdown();
    RLC_Shutdown();
    RLT_Shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
