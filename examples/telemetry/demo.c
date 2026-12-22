// demo.c — "la fabrica": demo de Telemetria (modulo 14).
//
// Una escena falsa con 4 subsistemas de trabajo REAL (spin calibrado):
// input, ai (dentro de update), fisica, render. El overlay muestra en vivo
// scopes, contadores, gauges y presupuestos. Teclas:
//   F1  escalon del overlay (0-3)      F2  pico de carga en IA (over de presupuesto)
//   F3  pausa                          F4  captura CSV a captura_demo.csv
//   F5  baja la carga de fisica (ver el cambio en el overlay)
//
// La carga se simula girando la CPU: el tiempo medido por los scopes es
// tiempo real de maquina (reloj por defecto del nucleo).

#define _POSIX_C_SOURCE 199309L

#include "rlt.h"
#include "rlt_raylib.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define DEMO_VERSION "telemetry v0.2.0"

static double wall_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
}

static void busy_until(double deadline)
{
    volatile double acc = 0.0;
    while (wall_ms() < deadline) { for (int i = 0; i < 2000; i++) acc += i * 0.5; }
}

static double busy_ms(double ms)
{
    double t0 = wall_ms();
    busy_until(t0 + ms);
    return wall_ms() - t0;
}

static double load_curve(int frame, double base, double amp, double speed)
{
    return base + amp * (0.5 + 0.5 * sin((double)frame * speed));
}

int main(int argc, char **argv)
{
    int shot = 0, frames = 240;
    const char *shotPath = "/tmp/telemetry_demo.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) { shot = 1; shotPath = argv[++i]; }
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    }

    int paused = 0, spike = 0, easyPhysics = 0, capturing = 0;
    RLT_Init(16.6);
    RLT_Budget("ai", 3.0);
    RLT_Budget("fisica", 2.5);
    RLT_Budget("render", 8.0);

    InitWindow(1024, 600, "ProtoLab telemetry — " DEMO_VERSION " (la fabrica)");
    SetTargetFPS(60);
    RLTO_SetQuality(2); /* overlay SIEMPRE encendido: es la evidencia visual */
    RLTO_SetScale(8.0f);

    FILE *capFile = NULL;
    long frame = 0;
    int draws = 0;

    while (!WindowShouldClose() && (!shot || frame < frames)) {
        RLTO_Hotkeys();
        if (IsKeyPressed(KEY_F2)) spike = !spike;
        if (IsKeyPressed(KEY_F3)) paused = !paused;
        if (IsKeyPressed(KEY_F4)) {
            capturing = !capturing;
            if (capturing) { capFile = fopen("captura_demo.csv", "w"); RLT_CaptureStart(capFile, RLT_CAP_PER_FRAME | RLT_CAP_SUMMARY); }
            else { RLT_CaptureStop(); if (capFile) fclose(capFile); capFile = NULL; }
        }
        if (IsKeyPressed(KEY_F5)) easyPhysics = !easyPhysics;

        RLT_FrameBegin();
        RLT_Begin("input");
            busy_ms(0.3);
        RLT_End();

        if (!paused) {
            RLT_Begin("update");
                RLT_Begin("ai");
                    busy_ms(spike ? 4.5 : load_curve((int)frame, 1.2, 0.9, 0.07));
                RLT_End();
                RLT_Begin("fisica");
                    busy_ms(easyPhysics ? 0.8 : load_curve((int)frame, 1.6, 0.7, 0.11));
                RLT_End();
                busy_ms(0.2);
            RLT_End();
        }

        RLT_Begin("render");
            BeginDrawing();
                ClearBackground((Color){ 24, 26, 34, 255 });
                // cinta de cajas: cada caja = 1 draw de este frame
                draws = 40 + (int)(load_curve((int)frame, 20.0, 20.0, 0.05));
                for (int i = 0; i < draws; i++) {
                    float t = (float)(((int)(frame * 1.7) + i * 37) % 1024);
                    float yy = 120.0f + 60.0f * sinf((float)frame * 0.02f + i * 0.4f);
                    DrawRectangle((int)t, (int)yy, 26, 16, (Color){ 90, 110, 150, 255 });
                }
                busy_ms(load_curve((int)frame, 4.5, 1.2, 0.09));
                DrawText(DEMO_VERSION, 12, 566, 16, (Color){ 90, 110, 150, 255 });
                RLTO_Draw();
            EndDrawing();
        RLT_End();

        RLT_Count("draws", draws + 4);
        RLT_Count("npcs", spike ? 24 : 9);
        RLT_Gauge("memoria_kb", 8192.0 + (frame % 60) * 4.0);
        RLT_FrameEnd();
        frame++;
    }

    if (shot) TakeScreenshot(shotPath); /* fuera del bucle: overlay ya pintado */

    if (capFile) { RLT_CaptureStop(); fclose(capFile); }
    RLT_Shutdown();
    CloseWindow();
    if (shot) printf("captura: %s\n", shotPath);
    return 0;
}
