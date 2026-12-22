#define _GNU_SOURCE
/* demo_visual.c — demo visual de gtime (módulo 22, P-19).
 * TODO lo que se pinta sale del reloj: 4 capas con escalas distintas
 * (una PAUSADA, su barra queda congelada y atenuada), un timer infinito
 * de 1 s que enciende pulsos, una alarma de 2.5 s (destello del marco) y
 * un tween BACK_OUT en bucle que recorre la pista inferior. El dt de
 * entrada es FIJO (1/60) para que la captura sea determinista.
 * Uso: ./demo_visual [--shot captura.png] [--frames N]
 */
#include "gtime.h"
#include "raylib.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W_DUR 4.0 /* periodo de la barra de capas (s de capa) */

static Color layer_color(int i, bool pausada)
{
    Color c[4] = {
        { 120, 220, 255, 255 }, /* ui    2x   (cyan)    */
        { 140, 255, 140, 255 }, /* fx    0.5x (verde)   */
        { 255, 180, 90, 255 },  /* lenta 0.25x (naranja) */
        { 255, 120, 120, 255 }, /* pausa 1x   (rojo)     */
    };
    Color r = c[i % 4];
    if (pausada) {
        r.r = (unsigned char)(r.r * 55 / 100);
        r.g = (unsigned char)(r.g * 55 / 100);
        r.b = (unsigned char)(r.b * 55 / 100);
    }
    return r;
}

int main(int argc, char** argv)
{
    const char* shot = NULL;
    int frames = 240;
    for (int i = 1; i < argc - 1; i++) {
        if (!strcmp(argv[i], "--shot")) shot = argv[i + 1];
        if (!strcmp(argv[i], "--frames")) frames = atoi(argv[i + 1]);
    }

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(960, 540, "gtime — reloj maestro (BETA)");
    SetTargetFPS(60);

    GTMConfig cfg = { 0 };
    GTMWorld* w = GTM_New(&cfg);

    int l_ui = GTM_AddLayer(w, "ui", 2.0);
    int l_fx = GTM_AddLayer(w, "fx", 0.5);
    int l_slow = GTM_AddLayer(w, "lenta", 0.25);
    int l_pause = GTM_AddLayer(w, "pausa", 1.0);
    GTM_SetLayerPaused(w, l_pause, true);

    (void)GTM_TimerStart(w, 0, 1.0, -1); /* 1 disparo/s, infinito */
    GTM_AlarmSet(w, 77, 0, 2.5);                    /* destello del marco    */

    float t_x = 0.0f;
    uint32_t tw = GTM_TweenStart(w, l_fx, 0.0, 1.0, 2.0, GTM_EASE_BACK_OUT);
    GTM_TweenBind(w, tw, &t_x);
    bool in_vuelta = false;

    double coste_ms = 0.0;
    uint64_t pulsos = 0;
    uint32_t vueltas = 0;

    for (int f = 0; f < frames && !WindowShouldClose(); f++) {
        double t0 = GetTime();
        GTM_Tick(w, 1.0 / 60.0); /* dt FIJO: captura determinista */
        coste_ms += (GetTime() - t0) * 1000.0;
        pulsos += GTM_TimersFiredCount(w);
        if (GTM_AlarmFired(w, 77, 0)) in_vuelta = true;

        /* tween en bucle: al aterrizar, se relanza */
        vueltas += GTM_TweensFinishedCount(w);
        if (GTM_TweensFinishedCount(w) > 0) {
            tw = GTM_TweenStart(w, l_fx, 0.0, 1.0, 2.0, GTM_EASE_BACK_OUT);
            GTM_TweenBind(w, tw, &t_x);
        }

        BeginDrawing();
        ClearBackground((Color) { 12, 14, 22, 255 });

        /* HUD */
        DrawText("gtime — reloj maestro de paso fijo (1/60) + capas + timers + tweens",
                 16, 14, 20, (Color) { 255, 220, 200, 255 });
        GTMStats st;
        GTM_GetStats(w, &st);
        DrawText(TextFormat("pasos fijos: %llu   tiempo: %.2f s   alpha: %.3f   fps: %d",
                            (unsigned long long)GTM_TickCount(w), GTM_Time(w),
                            GTM_Alpha(w), GetFPS()),
                 16, 40, 18, (Color) { 160, 170, 190, 255 });

        /* capas: 4 pistas, el llenado va al ritmo de la escala de capa */
        DrawText("capas (llenan en 4 s de SU capa):", 16, 92, 18,
                 (Color) { 200, 200, 210, 255 });
        for (int i = 0; i < 4; i++) {
            int ly = 120 + i * 58;
            int idx[4] = { l_ui, l_fx, l_slow, l_pause };
            bool pausada = GTM_LayerPaused(w, idx[i]);
            double frac = fmod(GTM_LayerTime(w, idx[i]), W_DUR) / W_DUR;
            DrawText(TextFormat("%-6s x%.2f%s", GTM_LayerName(w, idx[i]),
                                GTM_LayerScale(w, idx[i]),
                                pausada ? "  [PAUSA]" : ""),
                     24, ly + 6, 17, layer_color(i, false));
            DrawRectangle(180, ly, 560, 30, (Color) { 30, 34, 48, 255 });
            Color cc = layer_color(i, pausada);
            DrawRectangle(180, ly, (int)(560.0 * frac), 30, cc);
            DrawRectangleLines(180, ly, 560, 30, (Color) { 70, 76, 96, 255 });
        }

        /* timer infinito de 1 s: 8 pulsos alrededor del tiempo de capa fx */
        DrawText("timer 1.0s (infinito):", 24, 366, 17,
                 (Color) { 200, 200, 210, 255 });
        double tf = fmod(GTM_LayerTime(w, 0), 1.0); /* master */
        for (int i = 0; i < 8; i++) {
            double marca = i / 8.0;
            double d = fabs(tf - marca);
            if (d > 0.5) d = 1.0 - d;
            float s = 1.0f - (float)(d / 0.125);
            if (s < 0.15f) s = 0.15f;
            Color pc = { (unsigned char)(140 * s + 20),
                         (unsigned char)(220 * s + 20),
                         (unsigned char)(255 * s + 30), 255 };
            DrawRectangle(200 + i * 70, 392, 40, 40, pc);
        }
        DrawText(TextFormat("disparos: %llu   activos: t=%u a=%.0f/%s",
                            (unsigned long long)pulsos, st.activeTimers,
                            GTM_AlarmRemaining(w, 77, 0) < 0
                                ? -1.0
                                : GTM_AlarmRemaining(w, 77, 0),
                            "s"),
                 24, 448, 16, (Color) { 160, 170, 190, 255 });

        /* tween BACK_OUT en la pista inferior */
        DrawText("tween BACK_OUT (bucle 2.0s, capa x0.5):", 24, 480, 17,
                 (Color) { 200, 200, 210, 255 });
        DrawRectangle(420, 484, 480, 24, (Color) { 30, 34, 48, 255 });
        double px = t_x;
        if (px < -0.1) px = -0.1;
        if (px > 1.1) px = 1.1;
        DrawRectangle(420 + (int)(px * 440.0), 484, 40, 24,
                      (Color) { 255, 200, 80, 255 });
        DrawRectangleLines(420, 484, 480, 24, (Color) { 70, 76, 96, 255 });

        /* destello del marco al disparar la alarma (2.5 s) */
        if (in_vuelta) {
            DrawRectangleLinesEx((Rectangle) { 2, 2, 956, 536 }, 3,
                                 (Color) { 255, 90, 90, 255 });
            in_vuelta = false;
        }

        EndDrawing();
    }

    double per_frame = frames > 0 ? coste_ms / frames : 0.0;
    printf("rendimiento: %d frames, tick medio del mundo = %.4f ms (contrato <= 0.05)\n",
           frames, per_frame);
    printf("pasos fijos: %llu  tiempo: %.3f s  pulsos del timer: %llu  vueltas del tween: %u\n",
           (unsigned long long)GTM_TickCount(w), GTM_Time(w),
           (unsigned long long)pulsos, vueltas);
    printf("capas: ui=%.3f fx=%.3f lenta=%.3f pausa=%.3f (congelada)\n",
           GTM_LayerTime(w, l_ui), GTM_LayerTime(w, l_fx),
           GTM_LayerTime(w, l_slow), GTM_LayerTime(w, l_pause));

    if (shot) {
        TakeScreenshot(shot);
        printf("captura: %s\n", shot);
    }

    GTM_Free(w);
    CloseWindow();
    return 0;
}
