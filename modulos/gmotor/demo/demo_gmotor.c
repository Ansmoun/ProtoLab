/* gmotor — demo headless (sin raylib): un juego mínimo determinista.
 *
 * Una bola rebotando en [0,1] con paso fijo a 60 Hz e interpolación por
 * alpha en el "render" (aquí, impresión). Muestra el loop por defecto
 * GM_Run con reloj falsificado y el reemplazo manual con Tick/Draw.
 * Espejo de la especificación callbacks.lua (fichas L1/L8).
 *
 * Modo NOGAME (--nogame, G3/M1-4): el motor arranca SIN assets — sin
 * load, sin ficheros (medido), demo interna determinista con golden.
 */
#include <stdio.h>
#include <stdint.h>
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

/* ---------------- modo NOGAME (G3): el motor arranca sin assets ---------
 *
 * Sin load, sin ficheros, sin .pak: la demo interna es la propia
 * máquina de estados del motor (atract screen de época). Cero aperturas
 * de fichero MEDIDAS con --wrap=fopen; salida determinista con hash
 * FNV-1a del estado por tick, comparable contra golden.
 */

static long g_fopens;

extern FILE* __real_fopen(const char*, const char*);
FILE* __wrap_fopen(const char* path, const char* mode) {
    g_fopens++;
    return __real_fopen(path, mode);
}

typedef struct { uint64_t tick; uint64_t hash; } Atract;

static void nogame_update(GMotor* m, double dt, void* ud) {
    (void)m; (void)dt;
    Atract* a = (Atract*)ud;
    a->tick++;
    /* órbita determinista: x, y en [0,255] por función del tick */
    uint32_t x = (uint32_t)(a->tick * 7) % 256u;
    uint32_t y = (uint32_t)(a->tick * 13) % 256u;
    a->hash ^= x; a->hash *= 0x01000193u;
    a->hash ^= y; a->hash *= 0x01000193u;
}

static void nogame_render(GMotor* m, double alpha, void* ud) {
    (void)m; (void)alpha;
    Atract* a = (Atract*)ud;
    if (a->tick % 60 == 0)
        printf("nogame frame %llu hash=%08llx\n",
               (unsigned long long)a->tick,
               (unsigned long long)(a->hash & 0xffffffffu));
}

static int modo_nogame(void) {
    GMCfg cfg = GM_DefaultCfg();
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);      /* SIN load: es opcional */
    cbs.update = nogame_update;
    cbs.render = nogame_render;
    Atract a = { 0, 0x811c9dc5u };

    GMotor m;
    if (GM_Init(&m, &cfg, &cbs, &a) != GM_OK) return 1;
    for (int f = 0; f < 600; f++) {   /* 10 s simulados a 60 Hz */
        g_clock += 1.0 / 60.0;
        GM_Tick(&m, 1.0 / 60.0);
        GM_Draw(&m);
    }
    printf("fin nogame: ticks=%llu updates=%llu draws=%llu "
           "ficheros=%ld hash=%08llx\n",
           (unsigned long long)m.stats.ticks,
           (unsigned long long)m.stats.updates,
           (unsigned long long)m.stats.draws,
           g_fopens,
           (unsigned long long)(a.hash & 0xffffffffu));
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 1 && !strcmp(argv[1], "--nogame")) return modo_nogame();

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

    /* Loop manual (reemplazo del default) con reloj falsificado:
     * 120 frames a 60 FPS. */
    double last = 0.0;
    for (int f = 0; f < 120 && !GM_ShouldExit(&m); f++) {
        g_clock += 1.0 / 60.0;
        double dt = reloj(NULL) - last; /* el host mide; aquí constante */
        last = reloj(NULL);
        GM_Tick(&m, dt);
        GM_Draw(&m);
    }

    printf("fin: updates=%llu draws=%llu dt_max=%.6f\n",
           (unsigned long long)m.stats.updates,
           (unsigned long long)m.stats.draws,
           m.stats.dt_max);
    return 0;
}
