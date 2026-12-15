// demo.c — demo de Camara (modulo 3): "el plato".
// Una escena 2D vista por un sistema de tomas al estilo direccion de fotografia:
//   1 2 3        corte seco a la toma (Resident Evil)
//   B            fundido a la toma siguiente (Cinemachine, 1 s)
//   ESPACIO      trauma -> sacudida traumatica (trauma^2, decae sola)
//   H            handheld on/off de la toma activa
//   WASD         mueve la toma activa (plano en movimiento)
//   F1           modo demonio con telemetria en verde (semaforo)
// El demo SE MIDE con Telemetria (14) por su API publica (dependencia declarada).

#include "rlc.h"
#include "rlc_raylib.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEMO_VERSION "camera v0.1.0"

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "/tmp/camera_demo.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    RLC_Init();
    RLC_SetShake(1.2f, 14.0f, 2.5f);          // decae, offset max, rot max

    int wide = RLC_AddShot2D("wide", 480, 270, 1.0f, 0.0f);
    int close = RLC_AddShot2D("close", 700, 380, 2.0f, 0.0f);
    int tilted = RLC_AddShot2D("dutch", 300, 200, 1.4f, 12.0f);
    RLC_Handheld(close, 1);                    // la toma corta tiembla sola
    RLC_Go(wide, 0);
    (void)tilted;

    RLT_Init(16.6);
    RLT_Budget("camera_tick", 0.01f);

    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(960, 540, "ProtoLab camera — " DEMO_VERSION " (el plato)");
    SetTargetFPS(60);
    RLTO_SetQuality(2);
    RLTO_SetScale(20.0f);

    Camera2D cam = { 0 };
    cam.offset.x = 480; cam.offset.y = 270;

    long frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        RLTO_Hotkeys();

        if (IsKeyPressed(KEY_ONE)) RLC_Go(wide, 0);
        if (IsKeyPressed(KEY_TWO)) RLC_Go(close, 0);
        if (IsKeyPressed(KEY_THREE)) RLC_Go(tilted, 0);
        if (IsKeyPressed(KEY_B)) { int nxt = (RLC_ActiveShot() + 1) % 3; RLC_Go(nxt, 1.0f); }
        if (IsKeyPressed(KEY_SPACE)) RLC_Trauma(0.8f);
        if (IsKeyPressed(KEY_H)) { static int on = 1; on = !on; RLC_Handheld(RLC_ActiveShot(), on); }
        if (IsKeyDown(KEY_A)) RLC_MoveShot(RLC_ActiveShot(), -4, 0, 0);
        if (IsKeyDown(KEY_D)) RLC_MoveShot(RLC_ActiveShot(), 4, 0, 0);
        if (IsKeyDown(KEY_W)) RLC_MoveShot(RLC_ActiveShot(), 0, -4, 0);
        if (IsKeyDown(KEY_S)) RLC_MoveShot(RLC_ActiveShot(), 0, 4, 0);

        RLT_FrameBegin();
        { RLT_SCOPE(z, "camera_tick");
            RLC_Tick(GetFrameTime());
        RLT_ENDZ(z); }

        RLT_Begin("render");
        RLC_Apply2D(&cam);
        BeginMode2D(cam);
            ClearBackground((Color){ 18, 20, 30, 255 });

            // el plato: pared de focos y un actor circulando
            for (int i = 0; i < 10; i++) {
                float x = 80 + i * 90;
                float h = 100 + 70 * sinf((float)frame * 0.02f + i * 0.8f);
                DrawRectangle((int)x, 540 - (int)h, 50, (int)h,
                              (Color){ 90 + i * 8, 100, 140 + i * 6, 255 });
            }
            float ax = 480 + 350 * sinf((float)frame * 0.017f);
            float ay = 300 + 140 * sinf((float)frame * 0.023f + 1.0f);
            DrawCircle((int)ax, (int)ay, 34, (Color){ 240, 200, 110, 255 });
            DrawCircleLines((int)ax, (int)ay, 40, (Color){ 255, 240, 200, 255 });
            DrawRectangle(0, 510, 960, 30, (Color){ 40, 34, 50, 255 });
        EndMode2D();

        // cartel de la toma activa (fuera de la camara, fijo en pantalla)
        const char *names[3] = { "wide", "close (handheld)", "dutch 12" };
        int act = RLC_ActiveShot();
        DrawText(TextFormat("toma: %s   trauma: %.2f", act >= 0 ? names[act] : "-",
                            (double)RLC_TraumaLevel()), 12, 12, 18,
                 (Color){ 200, 220, 255, 255 });
        DrawText("1/2/3 corte   B funde   ESPACIO trauma   H handheld   WASD mueve",
                 12, 34, 16, (Color){ 150, 160, 190, 255 });

        RLTO_Draw();
        EndDrawing();
        RLT_End();

        RLT_Gauge("toma_activa", (double)act);
        RLT_Gauge("trauma", (double)RLC_TraumaLevel());
        RLT_FrameEnd();
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        frame++;
    }

    RLC_Shutdown();
    RLT_Shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
