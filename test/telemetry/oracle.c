// oracle.c — captura determinista de un guion fijo para el oracle.
// Reloj inyectado y manual: la salida es byte a byte reproducible.
// Uso: ./oracle [archivo]   (sin archivo -> stdout; diff contra ../../test/telemetry/golden/)

#include "../../modules/telemetry/src/rlt.h"
#include <stdio.h>

static double g_t = 0.0;
static double fake_clock(void *u) { (void)u; return g_t; }
static void   advance(double ms)  { g_t += ms; }

// guion: por frame, cuanto "trabajo" avanza el reloj en cada fase
static const double AI_MS[]       = { 1.2, 1.4, 1.1, 3.8, 4.2, 1.3, 1.2, 1.1 };
static const double PHYSICS_MS[]   = { 2.0, 2.1, 2.2, 2.0, 2.1, 2.2, 2.0, 2.1 };
static const double RENDER_MS[]   = { 6.0, 6.1, 5.9, 6.2, 6.4, 6.0, 5.8, 6.1 };
static const double RESTO_MS[]    = { 1.5, 1.4, 1.6, 1.5, 1.6, 1.4, 1.5, 1.6 };
static const int    DRAWS[]       = { 120, 118, 121, 124, 130, 119, 117, 120 };
static const int    NPCS[]        = { 8, 8, 9, 12, 12, 9, 8, 8 };
static const double MEMORIA_KB[]  = { 8192, 8192, 8448, 8832, 8832, 8576, 8448, 8320 };
static const int    N_FRAMES = 8;

int main(int argc, char **argv)
{
    FILE *out = (argc > 1) ? fopen(argv[1], "w") : stdout;
    if (!out) { fprintf(stderr, "oracle: no se pudo abrir %s\n", argv[1]); return 2; }

    RLT_Init(16.6);
    RLT_SetClock(fake_clock, NULL);
    RLT_Budget("ai", 3.0);
    RLT_Budget("fisica", 2.5);
    RLT_Budget("render", 8.0);
    RLT_CaptureStart(out, RLT_CAP_PER_FRAME);

    for (int f = 0; f < N_FRAMES; f++) {
        RLT_FrameBegin();
        RLT_Begin("input"); advance(0.4); RLT_End();
        RLT_Begin("update");
            RLT_Begin("ai");      advance(AI_MS[f]);     RLT_End();
            RLT_Begin("fisica");  advance(PHYSICS_MS[f]); RLT_End();
            advance(0.2);
        RLT_End();
        RLT_Begin("render");      advance(RENDER_MS[f]); RLT_End();
        advance(RESTO_MS[f]);
        RLT_Count("draws", DRAWS[f]);
        RLT_Count("npcs", NPCS[f]);
        RLT_Gauge("memoria_kb", MEMORIA_KB[f]);
        RLT_FrameEnd();
    }

    RLT_CaptureStop();
    RLT_Shutdown();
    if (out != stdout) fclose(out);
    return 0;
}
