/* gmotor — demo headless (sin raylib): un juego mínimo determinista.
 *
 * Una bola rebotando en [0,1] con paso fijo a 60 Hz e interpolación por
 * alpha en el "render" (aquí, impresión). Muestra el loop por defecto
 * GM_Run con reloj falsificado y el reemplazo manual con Tick/Draw.
 * Espejo de la especificación callbacks.lua (fichas L1/L8).
 */
#include <stdio.h>
#include <string.h>

#include "gmotor.h"

typedef struct {
    double x, v;
    double render_x;
    int    rebotes;
} Bola;

static Bola g_bola;

static void juego_load(GMotor* m, void* ud) {
    (void)m; (void)ud;
    g_bola.x = 0.0;
    g_bola.v = 1.0; /* 1 unidad por segundo */
    printf("load: bola en %.3f\n", g_bola.x);
}

static void juego_update(GMotor* m, double dt, void* ud) {
    (void)m; (void)ud;
    g_bola.x += g_bola.v * dt;
    if (g_bola.x >= 1.0) {
        g_bola.x = 2.0 - g_bola.x; /* reflejo determinista */
        g_bola.v = -g_bola.v;
        g_bola.rebotes++;
    } else if (g_bola.x <= 0.0) {
        g_bola.x = -g_bola.x;
        g_bola.v = -g_bola.v;
        g_bola.rebotes++;
    }
}

static void juego_render(GMotor* m, double alpha, void* ud) {
    (void)m; (void)ud;
    /* interpolación: render entre el estado previo y el actual */
    g_bola.render_x = g_bola.x + g_bola.v * (alpha / 60.0);
    printf("draw x=%.4f (alpha=%.3f, rebotes=%d)\n",
           g_bola.render_x, alpha, g_bola.rebotes);
}

static double g_clock;
static double reloj(void* ud) { (void)ud; return g_clock; }

int main(void) {
    GMCfg cfg = GM_DefaultCfg();
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);
    cbs.load = juego_load;
    cbs.update = juego_update;
    cbs.render = juego_render;

    GMotor m;
    GMResult r = GM_Init(&m, &cfg, &cbs, NULL);
    if (r != GM_OK) {
        printf("error de init: %d\n", (int)r);
        return 1;
    }

    /* Loop por defecto con reloj falsificado: 120 frames a 60 FPS. */
    for (int f = 0; f < 120 && !GM_ShouldExit(&m); f++) {
        g_clock += 1.0 / 60.0;
        double dt = 1.0 / 60.0; /* el host mide; aquí es constante */
        GM_Tick(&m, dt);
        GM_Draw(&m);
    }

    printf("fin: updates=%llu draws=%llu dt_max=%.6f\n",
           (unsigned long long)m.stats.updates,
           (unsigned long long)m.stats.draws,
           m.stats.dt_max);
    return 0;
}
