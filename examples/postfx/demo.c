// demo.c — demo de Post-proceso (modulo 18): "la cantina".
// Escena 2D de muestra (formas en movimiento) tras la cadena de efectos.
//   F1  cuantizar  F2  dither  F3  scanline  F4  vineta  F5  paleta
//   F6  escalon de calidad 0-3     F7  ciclo de presupuesto (degradacion)
// El demo SE MIDE con Telemetria (14) por su API publica (dependencia
// declarada, igual que en audio).

#include "rlp.h"
#include "rlp_raylib.h"
#include "rlt.h"
#include "rlt_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define DEMO_VERSION "postfx v0.5.0"

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "/tmp/postfx_demo.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    RLP_Init();
    RLP_SetQuality(2);
    RLP_Add(RLP_BLOOM, 0.8f, RLP_PRI_MID);   /* F0 v0.5: bloom REAL de backend */
    RLP_SetBudget(0.22f);                    /* toda la cadena + bloom cabe */

    RLT_Init(16.6);
    RLT_Budget("postfx_decide", 0.01f);

    InitWindow(960, 540, "ProtoLab postfx — " DEMO_VERSION " (la cantina)");
    SetTargetFPS(60);
    RLTO_SetQuality(shot ? 0 : 2);
    RLTO_SetScale(20.0f);
    RLPP_Load();

    // toggles de efectos (F1-F5): intensidad 0 = apagado (parametrizado)
    float saved[5] = { 0 };
    int on[5] = { 0 };
    for (int t = 0; t < 5; t++) {
        RLP_Eff e;
        if (RLP_Get(t, &e)) { saved[t] = e.intensity; on[t] = e.intensity > 0.0f; }
    }
    int keys[5] = { KEY_F5, KEY_F1, KEY_F2, KEY_F3, KEY_F4 }; // orden canonico

    long frame = 0;
    while (!WindowShouldClose() && (!shot || frame < frames)) {
        RLTO_Hotkeys();
        for (int t = 0; t < 5; t++) {
            if (IsKeyPressed(keys[t]) && saved[t] > 0.0f) {
                on[t] = !on[t];
                RLP_SetIntensity(t, on[t] ? saved[t] : 0.0f);
            }
        }
        if (IsKeyPressed(KEY_F6)) { static int q = 2; q = (q + 1) % 4; RLP_SetQuality(q); }
        if (IsKeyPressed(KEY_F8)) { static int t = 0; t = (t + 1) % 3;
            if (t) RLPX_Start(t == 1 ? RLPX_FLASH : RLPX_FADE_OUT, 45); }
        if (IsKeyPressed(KEY_F7)) { static int b = 0; b = (b + 1) % 4;
            float budgets[4] = { 0.0f, 0.03f, 0.05f, 0.22f };
            RLP_SetBudget(budgets[b]); }
        if (IsKeyPressed(KEY_B)) { static int on = 1; on = !on;
            RLP_SetIntensity(RLP_BLOOM, on ? 0.8f : 0.0f); }
        // transiciones scriptadas (deterministas en --shot): FLASH al
        // frame 40 y FADE_OUT al 250 (la captura de transicion sale a 275)
        if (shot && frame == 40) RLPX_Start(RLPX_FLASH, 20);
        if (shot && frame == 250) RLPX_Start(RLPX_FADE_OUT, 60);
        RLPX_Tick();

        RLT_FrameBegin();
        { RLT_SCOPE(z, "postfx_decide");
            RLP_Tick();
        RLT_ENDZ(z); }

        RLT_Begin("render");
        RLPP_BeginScene();
            ClearBackground((Color){ 22, 24, 34, 255 });
            // la cantina: barras y focos en movimiento
            for (int i = 0; i < 14; i++) {
                float x = 60 + i * 64;
                float h = 120 + 60 * sinf((float)frame * 0.03f + i * 0.7f);
                DrawRectangle((int)x, 540 - (int)h, 40, (int)h,
                              (Color){ 150 + i * 7, 90, 60 + i * 11, 255 });
            }
            /* fase pi: el sol cruza el centro exacto en el frame 157 (con
             * 0.02) — la captura (160) lo pilla centrado, fuera del alcance
             * de la vineta, para que el oraculo vea el halo de bloom */
            float ox = 480 + 380 * sinf((float)frame * 0.02f);
            float oy = 270 + 180 * sinf((float)frame * 0.02f + 3.14159f);
            DrawCircle((int)ox, (int)oy, 60, (Color){ 250, 210, 120, 255 });
            DrawRectangle(0, 500, 960, 40, (Color){ 60, 40, 30, 255 });
        // overlay de telemetria DENTRO del frame (RLPP_EndScene cierra el
        // BeginDrawing: antes habia un EndDrawing de mas, ver ESTADO)
        RLTO_Draw();
        RLPP_EndScene();
        RLT_End();

        RLT_Gauge("efectos_activos", (double)RLP_ActiveN());
        RLT_Gauge("transicion_alpha", (double)RLPX_AlphaQ8());
        RLT_Gauge("presupuesto_usado", (double)RLP_BudgetUsed());
        RLT_FrameEnd();
        if (shot && frame == frames - 1) TakeScreenshot(shotPath);
        frame++;
    }

    RLPP_Unload();
    RLP_Shutdown();
    RLT_Shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
