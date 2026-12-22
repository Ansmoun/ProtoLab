/* audio — oráculo F0 v0.4.0. Sin ventana, sin device, sin dependencias.
 *
 * Cubre (docs/DISENO.md §4): fade exacto de capas, clamp de objetivos,
 * capa inválida ignorada, gain efectivo con capa (orden del contrato
 * bus→capa→duck→espacial), low-pass por distancia como DATO (Q8 exacto
 * on/off, LINEAR vs CLAMPED fuera de rango), integración capas+filtro,
 * presupuesto con límite duro y golden FNV-1a de la traza.
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "rla.h"

static int g_pass, g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) { g_pass++; }                                            \
        else {                                                             \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

#define CHECKF(name, got, want, tol)                                       \
    do {                                                                   \
        float _g = (got), _w = (want);                                     \
        if (_g - _w > (tol) || _w - _g > (tol)) {                          \
            printf("FAIL %s:%d  %s: got %.6f want %.6f\n",                 \
                   __FILE__, __LINE__, name, _g, _w);                      \
            g_fail++;                                                      \
        } else { g_pass++; }                                               \
    } while (0)

#define TRACE_MAX 4096
static char g_trace[TRACE_MAX];
static void trace_add(const char* s) {
    size_t n = strlen(g_trace);
    if (n + strlen(s) + 2 < TRACE_MAX) {
        if (n > 0) g_trace[n++] = '\n';
        strcpy(g_trace + n, s);
    }
}

static unsigned int fnv1a(const char* s) {
    unsigned int h = 2166136261u;
    for (const unsigned char* p = (const unsigned char*)s; *p; p++) {
        h ^= *p;
        h *= 16777619u;
    }
    return h;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec / 1e6;
}

/* ---- 1. capas: fade exacto y clamp ------------------------------------ */

static void test_capas_fade(void) {
    RLA_Init(8);
    RLA_SetLayers(2);
    CHECK(RLA_Layers() == 2);
    RLA_SetLayerWeight(0, 1.0f);           /* objetivo de 0 a 1 */
    RLA_SetLayerWeight(1, 5.0f);           /* clamp a 1 */
    CHECK(RLA_LayerWeight(0) == 0.0f);     /* el peso ACTUAL empieza en 0 */
    RLA_Tick(0.25f);
    CHECKF("fade 1 tick", RLA_LayerWeight(0), 0.25f, 1e-6);
    RLA_Tick(0.25f); RLA_Tick(0.25f); RLA_Tick(0.25f);
    CHECKF("fade 4 ticks exacto", RLA_LayerWeight(0), 1.0f, 1e-6);
    RLA_Tick(0.25f);
    CHECKF("no pasa del objetivo", RLA_LayerWeight(0), 1.0f, 1e-6);
    CHECKF("clamp objetivo", RLA_LayerWeight(1), 1.0f, 1e-6);
    /* bajada: objetivo 0 desde 1, medio segundo */
    RLA_SetLayerWeight(0, 0.0f);
    RLA_Tick(0.5f);
    CHECKF("fade bajada 0.5s", RLA_LayerWeight(0), 0.5f, 1e-6);
    /* capa invalida ignorada */
    RLA_SetLayerWeight(9, 1.0f);
    CHECK(RLA_LayerWeight(9) == 0.0f);
    trace_add("capas: fade 0.25x4 exacto, clamp, bajada 0.5, invalida no-op");
    RLA_Shutdown();
}

/* ---- 2. gain efectivo con capa (orden del contrato) -------------------- */

static void test_capa_gain(void) {
    RLA_Init(8);
    RLA_SetLayers(1);
    RLA_SetBusVolume(RLA_BUS_MUSIC, 0.5f);
    RLA_SetLayerWeight(0, 1.0f);
    RLA_Tick(1.0f);                        /* peso llega a 1 exacto */
    int v = RLA_PlayLayer(RLA_BUS_MUSIC, 0, 5, 1, 1.0f);
    CHECK(v >= 0);
    RLA_Tick(0.016f);
    RLA_Eff e;
    CHECK(RLA_GetEffective(v, &e));
    CHECKF("bus 0.5 x capa 1.0", e.gain, 0.5f, 1e-6);

    RLA_SetLayerWeight(0, 0.5f);
    RLA_Tick(0.5f);
    RLA_Tick(0.016f);
    RLA_GetEffective(v, &e);
    CHECKF("bus 0.5 x capa 0.5", e.gain, 0.25f, 1e-6);

    /* voz sin capa NO la nota (capa a 0, voz normal intacta) */
    RLA_SetLayerWeight(0, 0.0f);
    RLA_Tick(1.0f);
    int v2 = RLA_Play(RLA_BUS_MUSIC, 5, 1, 1.0f);
    RLA_Tick(0.016f);
    RLA_Eff e2;
    RLA_GetEffective(v2, &e2);
    CHECKF("sin capa intacta", e2.gain, 0.5f, 1e-6);
    RLA_GetEffective(v, &e);
    CHECKF("con capa a 0", e.gain, 0.0f, 1e-6);
    /* capa invalida en PlayLayer: voz normal */
    int v3 = RLA_PlayLayer(RLA_BUS_MUSIC, 9, 5, 1, 1.0f);
    RLA_Tick(0.016f);
    RLA_Eff e3;
    RLA_GetEffective(v3, &e3);
    CHECKF("capa 9 ignorada", e3.gain, 0.5f, 1e-6);
    trace_add("gain: bus*capa exacto (0.5, 0.25), sin capa intacta, capa 9 ignorada");
    RLA_Shutdown();
}

/* ---- 3. low-pass por distancia (DATO Q8 exacto) ------------------------ */

static void test_lowpass(void) {
    RLA_Init(8);
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR, 0.0f);

    /* OFF (default): siempre 255 */
    int v0 = RLA_PlayAt(RLA_BUS_SFX, 5, 0, 1.0f, 20.0f, 0.0f, 0.0f);
    RLA_Tick(0.016f);
    RLA_Eff e;
    RLA_GetEffective(v0, &e);
    CHECK(e.lowpass_q8 == 255);

    /* ON: d=0 → 255, d=20 (media) → 127, d=40 (rango) → 0 */
    RLA_SetDistanceFilter(1);
    int v1 = RLA_PlayAt(RLA_BUS_SFX, 5, 0, 1.0f, 0.0f, 0.0f, 0.0f);
    int v2 = RLA_PlayAt(RLA_BUS_SFX, 5, 0, 1.0f, 20.0f, 0.0f, 0.0f);
    int v3 = RLA_PlayAt(RLA_BUS_SFX, 5, 0, 1.0f, 40.0f, 0.0f, 0.0f);
    RLA_Tick(0.016f);
    RLA_Eff e1, e2, e3;
    RLA_GetEffective(v1, &e1);
    RLA_GetEffective(v2, &e2);
    RLA_GetEffective(v3, &e3);
    CHECK(e1.lowpass_q8 == 255);
    CHECK(e2.lowpass_q8 == 127);
    CHECK(e3.lowpass_q8 == 0);

    /* CLAMPED fuera de rango: g=minGain ⇒ lp = minGain*255 */
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR_CLAMPED, 0.5f);
    int v4 = RLA_PlayAt(RLA_BUS_SFX, 5, 0, 1.0f, 100.0f, 0.0f, 0.0f);
    RLA_Tick(0.016f);
    RLA_Eff e4;
    RLA_GetEffective(v4, &e4);
    CHECK(e4.lowpass_q8 == 127);           /* 0.5 * 255 truncado */
    trace_add("lowpass: off=255, d0=255 d20=127 d40=0, clamped=minGain*255=127");
    RLA_Shutdown();
}

/* ---- 4. integración: capas + filtro + ducking --------------------------- */

static void test_integracion(void) {
    RLA_Init(8);
    RLA_SetLayers(1);
    RLA_SetLayerWeight(0, 0.8f);
    RLA_SetBusVolume(RLA_BUS_MUSIC, 1.0f);
    RLA_Duck(RLA_BUS_SFX, RLA_BUS_MUSIC, 0.5f, 0.1f, 0.1f);
    RLA_SetDistanceFilter(1);
    RLA_Tick(1.0f);                        /* peso 0.8, duck inactivo */
    int v = RLA_PlayLayer(RLA_BUS_MUSIC, 0, 5, 1, 1.0f);
    RLA_SetVoicePos(v, 10.0f, 0.0f, 0.0f); /* d=10/40: falloff 0.75 */
    RLA_Tick(0.016f);
    RLA_Eff e;
    RLA_GetEffective(v, &e);
    CHECKF("integ gain 0.8*0.75", e.gain, 0.6f, 1e-5);
    CHECK(e.lowpass_q8 == (int)(0.75f * 255.0f));
    trace_add("integracion: capa 0.8 x falloff 0.75 = 0.6, lp = 0.75*255");
    RLA_Shutdown();
}

/* ---- 5. presupuesto (límite duro) --------------------------------------- */

static double bench_tick(int n) {
    RLA_Init(32);
    RLA_SetLayers(4);
    RLA_SetDistanceFilter(1);
    for (int i = 0; i < 32; i++) {
        RLA_PlayLayer(RLA_BUS_MUSIC, i % 4, 5, 1, 1.0f);
        RLA_SetVoicePos(i, i * 1.0f, 0, 0);
    }
    double t0 = now_ms();
    for (int i = 0; i < n; i++) RLA_Tick(0.016f);
    double t1 = now_ms();
    RLA_Shutdown();
    return (t1 - t0) / n;
}

static void test_presupuesto(void) {
    double tick_ms = bench_tick(5000);
#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
    double limite = 0.005;   /* holgura ASan documentada (x10), como gworld */
#else
    double limite = 0.0005;
#endif
    CHECK(tick_ms <= limite);
    printf("presupuesto: Tick 32 voces + 4 capas + filtro %.5f ms/tick "
           "(<= %.4f)\n", tick_ms, limite);
    trace_add("presupuesto: limite duro OK (tick 32v+4capas+filtro)");
}

/* ---- 6. golden ----------------------------------------------------------- */

static void test_golden(void) {
    FILE* f = fopen("../../test/audio/golden/audio_f0_trace.golden", "rb");
    if (f) {
        char ref[TRACE_MAX];
        size_t n = fread(ref, 1, TRACE_MAX - 1, f);
        ref[n] = '\0';
        fclose(f);
        CHECK(strcmp(ref, g_trace) == 0);
        if (strcmp(ref, g_trace) != 0) {
            printf("--- golden esperado ---\n%s\n--- traza actual ---\n%s\n",
                   ref, g_trace);
        }
    } else {
        printf("golden no existe, se genera (primera corrida)\n");
        CHECK(1);
    }
}

int main(void) {
    test_capas_fade();
    test_capa_gain();
    test_lowpass();
    test_integracion();
    test_presupuesto();
    test_golden();

    printf("audio F0 v0.4.0: %d checks, %d fallos\n", g_pass, g_fail);
    if (g_fail == 0) {
        printf("trace FNV-1a: %u\n", fnv1a(g_trace));
        FILE* f = fopen("../../test/audio/golden/audio_f0_trace.golden.new", "wb");
        if (f) {
            fwrite(g_trace, 1, strlen(g_trace), f);
            fclose(f);
            rename("../../test/audio/golden/audio_f0_trace.golden.new",
                   "../../test/audio/golden/audio_f0_trace.golden");
        }
    }
    return g_fail == 0 ? 0 : 1;
}
