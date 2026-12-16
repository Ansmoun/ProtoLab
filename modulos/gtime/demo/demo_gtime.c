/* demo_gtime.c — demo de 8 fases del módulo gtime (sin ventana).
 * Sale 0 solo si TODAS las fases pasan. */
#include "gtime.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int fases_ok = 0, fases_tot = 0;

#define INICIO(n) fases_tot++; printf("F%d %s: ", n, #n)
#define OK(cond)                                                        \
    do {                                                                \
        if (cond) { fases_ok++; printf("OK\n"); }                       \
        else printf("FALLO\n");                                         \
    } while (0)

static bool near(double a, double b, double eps) { return fabs(a - b) <= eps; }

static uint32_t golpes;
static void contar(GTMWorld* w, uint32_t h, void* ud)
{
    (void)w; (void)h;
    golpes += (uint32_t)(uintptr_t)ud;
}

int main(void)
{
    /* F1: reloj maestro de paso fijo con interpolación */
    {
        INICIO(1);
        GTMWorld* w = GTM_New(NULL);
        for (int f = 0; f < 60; f++)
            GTM_Tick(w, 1.0 / 60.0);
        bool ok = GTM_TickCount(w) == 60 && near(GTM_Time(w), 1.0, 1e-9)
               && GTM_StepsThisFrame(w) == 1;
        /* un frame lento (0.5 s) con dt reales fraccionados: alpha sirve */
        for (int f = 0; f < 30; f++)
            GTM_Tick(w, 1.0 / 60.0); /* 0.5 s más: 30 pasos */
        ok = ok && GTM_TickCount(w) == 90;
        OK(ok);
        GTM_Free(w);
    }

    /* F2: guardia anti-espiral (frame de hambre) */
    {
        INICIO(2);
        GTMConfig cfg = {0};
        cfg.maxStepsPerFrame = 5;
        GTMWorld* w = GTM_New(&cfg);
        GTM_Tick(w, 1.0); /* 60 pasos pedidos */
        bool ok = GTM_StepsThisFrame(w) == 5 && GTM_TickCount(w) == 5;
        GTM_Tick(w, 0.0); /* el frame siguiente arranca limpio */
        ok = ok && GTM_StepsThisFrame(w) == 0;
        OK(ok);
        GTM_Free(w);
    }

    /* F3: escalas — slowmo global, capa congelada, capa acelerada */
    {
        INICIO(3);
        GTMWorld* w = GTM_New(NULL);
        GTM_SetTimeScale(w, 0.5);
        for (int f = 0; f < 60; f++)
            GTM_Tick(w, 1.0 / 60.0);
        bool ok = GTM_TickCount(w) == 30 && near(GTM_RealTime(w), 1.0, 1e-9);
        int congelada = GTM_AddLayer(w, "menu", 0.0);
        int rapida = GTM_AddLayer(w, "fast", 2.0);
        for (int f = 0; f < 60; f++)
            GTM_Tick(w, 1.0 / 60.0);
        ok = ok && near(GTM_LayerTime(w, congelada), 0.0, 0.0)
           && near(GTM_LayerTime(w, rapida), 2.0, 1e-9);
        OK(ok);
        GTM_Free(w);
    }

    /* F4: timers GameMaker (one-shot, repite, infinito, callback) */
    {
        INICIO(4);
        GTMWorld* w = GTM_New(NULL);
        golpes = 0;
        uint32_t inf = GTM_TimerStart(w, 0, 0.25, -1);
        GTM_TimerSetCallback(w, inf, contar, (void*)(uintptr_t)1);
        for (int f = 0; f < 64; f++)
            GTM_Tick(w, 1.0 / 64.0); /* 4 disparos exactos */
        bool ok = golpes == 4 && GTM_TimerActive(w, inf);
        GTM_TimerCancel(w, inf);
        ok = ok && !GTM_TimerActive(w, inf);
        for (int f = 0; f < 32; f++)
            GTM_Tick(w, 1.0 / 64.0);
        ok = ok && golpes == 4; /* cancelado: no vuelve a disparar */
        OK(ok);
        GTM_Free(w);
    }

    /* F5: alarms — banco por dueño, convención -1 = apagada */
    {
        INICIO(5);
        GTMWorld* w = GTM_New(NULL);
        GTM_AlarmSet(w, 7, 0, 0.5);
        GTM_AlarmSet(w, 7, 5, 1.0);
        for (int f = 0; f < 30; f++)
            GTM_Tick(w, 1.0 / 60.0);
        bool ok = !GTM_AlarmFired(w, 7, 0); /* 1.04e-16 de resto aún */
        GTM_Tick(w, 1.0 / 60.0);
        ok = ok && GTM_AlarmFired(w, 7, 0)
           && GTM_AlarmRemaining(w, 7, 0) == -1.0;
        bool fired5 = false; /* el flag es del frame: cazarlo en vuelo    */
        for (int f = 0; f < 60 && !fired5; f++) {
            GTM_Tick(w, 1.0 / 60.0);
            fired5 = GTM_AlarmFired(w, 7, 5);
        }
        ok = ok && fired5;
        OK(ok);
        GTM_Free(w);
    }

    /* F6: tweens — aterrizaje exacto, capa lenta, bind a variable */
    {
        INICIO(6);
        GTMWorld* w = GTM_New(NULL);
        float x = -1.0f;
        uint32_t tw = GTM_TweenStart(w, 0, 0.0, 8.0, 1.0, GTM_EASE_BACK_OUT);
        GTM_TweenBind(w, tw, &x);
        for (int f = 0; f < 59; f++)
            GTM_Tick(w, 1.0 / 60.0);
        bool ok = GTM_TweenActive(w, tw) && (double)x > 8.0; /* overshoot */
        GTM_Tick(w, 1.0 / 60.0);
        ok = ok && !GTM_TweenActive(w, tw) && x == 8.0f; /* aterrizaje exacto */
        int slow = GTM_AddLayer(w, "slow", 0.25);
        uint32_t tw2 = GTM_TweenStart(w, slow, 0.0, 1.0, 1.0, GTM_EASE_LINEAR);
        for (int f = 0; f < 60; f++)
            GTM_Tick(w, 1.0 / 60.0);
        ok = ok && near(GTM_TweenValue(w, tw2), 0.25, 1e-9);
        OK(ok);
        GTM_Free(w);
    }

    /* F7: determinismo — dos mundos gemelos, misma foto bit a bit */
    {
        INICIO(7);
        GTMWorld* a = GTM_New(NULL);
        GTMWorld* b = GTM_New(NULL);
        GTMWorld* mundos[2] = { a, b };
        GTMStats fotos[2];
        for (int i = 0; i < 2; i++) {
            GTMWorld* w = mundos[i];
            GTM_AddLayer(w, "ui", 1.0);
            GTM_AddLayer(w, "fx", 0.5);
            GTM_TimerStart(w, 0, 0.4, 2);
            GTM_TweenStart(w, 1, 3.0, -2.0, 1.3, GTM_EASE_CUBIC_INOUT);
            GTM_AlarmSet(w, 9, 1, 0.8);
            for (int f = 0; f < 180; f++) {
                double dt = 1.0 / 60.0;
                if (f % 23 == 0)
                    dt = 1.0 / 20.0; /* frames con hambre idénticos */
                GTM_Tick(w, dt);
            }
            GTM_GetStats(w, &fotos[i]);
        }
        OK(memcmp(&fotos[0], &fotos[1], sizeof(GTMStats)) == 0);
        GTM_Free(a);
        GTM_Free(b);
    }

    /* F8: coste — 256 timers + 256 tweens vivos, tick barato */
    {
        INICIO(8);
        GTMWorld* w = GTM_New(NULL);
        for (int i = 0; i < 256; i++)
            GTM_TimerStart(w, 0, 0.5 + 0.001 * i, -1);
        for (int i = 0; i < 256; i++)
            GTM_TweenStart(w, 0, 0.0, 100.0 + i, 200.0, GTM_EASE_SINE_INOUT);
        clock_t t0 = clock();
        for (int f = 0; f < 10000; f++)
            GTM_Tick(w, 1.0 / 60.0);
        double ms = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC;
        double por_tick = ms / 10000.0;
        GTMStats st;
        GTM_GetStats(w, &st);
        bool ok = st.activeTimers == 256 && st.activeTweens == 256
               && por_tick < 0.05; /* contrato: tick completo < 0.05 ms */
        printf("(%.4f ms/tick) ", por_tick);
        OK(ok);
        GTM_Free(w);
    }

    /* F9: pausa por capa — el mundo sigue, el menú se congela */
    {
        INICIO(9);
        GTMWorld* w = GTM_New(NULL);
        int menu = GTM_AddLayer(w, "menu", 1.0);
        GTM_SetLayerPaused(w, menu, true);
        uint32_t tm = GTM_TimerStart(w, menu, 0.05, 0);
        (void)tm;
        uint32_t tma = GTM_TimerStart(w, 0, 0.05, 0);
        bool menuFired = false;
        for (int f = 0; f < 10; f++) {
            GTM_Tick(w, 1.0 / 120.0);
            for (uint32_t k = 0; k < GTM_TimersFiredCount(w); k++)
                if (GTM_TimersFiredAt(w, k) == tm)
                    menuFired = true;
        }
        bool masterFired = GTM_TimerRemaining(w, tma) <= 0.0;
        OK(!menuFired && masterFired &&
           GTM_LayerTime(w, menu) == 0.0 && GTM_TickCount(w) > 0);
        GTM_Free(w);
    }

    printf("\ngtime demo: %d/%d fases OK\n", fases_ok, fases_tot);
    return (fases_ok == fases_tot) ? 0 : 1;
}
