/* test_gtime.c — ORÁCULO del módulo gtime sobre gtest (framework de la casa).
 * Migración F0: mismos escenarios y checks que el oráculo clásico, ahora
 * contabilizados por GTTester (un fallo jamás aborta; GT_ExitCode decide).
 * Golden: misma secuencia de dt => mismo estado (determinismo bit a bit). */
#include "gtime.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------- 1. acumulador fijo */

static void test_acumulador(GTTester* t)
{
    GTMWorld* w = GTM_New(NULL); /* 1/60, 5 pasos, escala 1 */
    GT_Check(t, w != NULL, "mundo creado");
    GT_CheckEqF64(t, GTM_FixedDt(w), 1.0 / 60.0, 1e-12, "FixedDt por defecto");

    const double dt = 1.0 / 60.0;
    for (int f = 0; f < 1000; f++)
        GTM_Tick(w, dt);

    GT_CheckEqU64(t, GTM_TickCount(w), 1000, "TickCount 1000 frames");
    GT_CheckEqF64(t, GTM_Time(w), 1000.0 / 60.0, 1e-9, "Time acumulado");
    GT_CheckEqF64(t, GTM_RealTime(w), 1000.0 / 60.0, 1e-9, "RealTime acumulado");
    GT_CheckEqI64(t, GTM_StepsThisFrame(w), 1, "1 paso este frame");

    /* dt incompleto: sin pasos, alpha acumulando */
    GTM_Tick(w, dt / 3.0);
    GT_CheckEqU64(t, GTM_TickCount(w), 1000, "dt incompleto no da paso");
    GT_CheckEqI64(t, GTM_StepsThisFrame(w), 0, "0 pasos con dt/3");
    GT_CheckEqF64(t, GTM_Alpha(w), 1.0 / 3.0, 1e-9, "alpha 1/3");

    /* completar el paso con dt fraccionado */
    GTM_Tick(w, dt / 3.0);
    GTM_Tick(w, dt / 3.0);
    GT_CheckEqU64(t, GTM_TickCount(w), 1001, "paso completado a los 3 dt/3");
    GT_CheckEqI64(t, GTM_StepsThisFrame(w), 1, "1 paso tras completar");
    GT_CheckEqF64(t, GTM_Alpha(w), 0.0, 1e-12, "alpha 0 tras paso exacto");

    /* varias llamadas con dt 0: nada cambia */
    for (int i = 0; i < 10; i++)
        GTM_Tick(w, 0.0);
    GT_CheckEqU64(t, GTM_TickCount(w), 1001, "dt 0 no cambia nada");

    GTM_Free(w);
}

/* -------------------------------------------- 2. guardia anti-espiral */

static void test_espiral(GTTester* t)
{
    GTMConfig cfg = {0};
    cfg.maxStepsPerFrame = 5;
    GTMWorld* w = GTM_New(&cfg);

    GTM_Tick(w, 1.0); /* 1 s = 60 pasos, cap 5 */
    GT_CheckEqI64(t, GTM_StepsThisFrame(w), 5, "cap de 5 pasos");
    GT_CheckEqU64(t, GTM_TickCount(w), 5, "solo 5 ticks con hambre");
    GT_Check(t, GTM_Alpha(w) < 1.0, "excedente descartado: alpha < 1");
    GTM_Tick(w, 1.0 / 1000.0);
    GT_CheckEqU64(t, GTM_TickCount(w), 5, "0.001 s < 1/60: nada");

    /* dt negativo y NaN se tragan (defensivo) */
    GTM_Tick(w, -1.0);
    GTM_Tick(w, NAN);
    GT_CheckEqU64(t, GTM_TickCount(w), 5, "dt negativo/NaN se descartan");

    GTM_Free(w);
}

/* -------------------------------------------------------- 3. escalas */

static void test_escalas(GTTester* t)
{
    GTMWorld* w = GTM_New(NULL);

    /* escala global (capa master) al 50%: la mitad de pasos */
    GTM_SetTimeScale(w, 0.5);
    for (int f = 0; f < 60; f++)
        GTM_Tick(w, 1.0 / 60.0);
    GT_CheckEqU64(t, GTM_TickCount(w), 30, "escala 0.5: 30 pasos de 60");
    GT_CheckEqF64(t, GTM_Time(w), 0.5, 1e-9, "Time con escala 0.5");
    GT_CheckEqF64(t, GTM_RealTime(w), 1.0, 1e-9, "RealTime sin escala");

    /* escala 0 = congelado */
    GTM_SetTimeScale(w, 0.0);
    for (int f = 0; f < 60; f++)
        GTM_Tick(w, 1.0 / 60.0);
    GT_CheckEqU64(t, GTM_TickCount(w), 30, "escala 0: congelado");
    GT_CheckEqF64(t, GTM_TimeScale(w), 0.0, 1e-12, "TimeScale leído");

    /* capas: ui a 1.0 sigue, world congelada, slowmo a 0.25 */
    int ui = GTM_AddLayer(w, "ui", 1.0);
    int world = GTM_AddLayer(w, "world", 0.0);
    int slow = GTM_AddLayer(w, "slowmo", 0.25);
    GT_Check(t, ui == 1 && world == 2 && slow == 3, "índices de capas 1,2,3");
    GT_CheckEqI64(t, GTM_AddLayer(w, "ui", 2.0), 1, "duplicado: devuelve existente");
    GT_Check(t, strcmp(GTM_LayerName(w, 2), "world") == 0, "nombre de capa 2");
    GT_CheckEqI64(t, GTM_AddLayer(w, NULL, 1.0), -1, "NULL: capa rechazada");
    GT_CheckEqI64(t, GTM_LayerByName(w, "noexiste"), -1, "capa inexistente: -1");

    double ui0 = GTM_LayerTime(w, ui);
    for (int f = 0; f < 60; f++)
        GTM_Tick(w, 1.0 / 60.0);
    GT_CheckEqF64(t, GTM_LayerTime(w, ui) - ui0, 1.0, 1e-9, "ui avanza 1 s");
    GT_CheckEqF64(t, GTM_LayerTime(w, world), 0.0, 1e-12, "world congelada");
    GT_CheckEqF64(t, GTM_LayerTime(w, slow), 0.25, 1e-9, "slowmo a 0.25");

    /* cambiar escala de capa en caliente */
    GTM_SetLayerScale(w, slow, 2.0);
    GTM_Tick(w, 0.5);
    GT_CheckEqF64(t, GTM_LayerTime(w, slow), 1.25, 1e-9, "escala en caliente");

    /* capa fuera de rango: segura */
    GT_CheckEqF64(t, GTM_LayerTime(w, 99), 0.0, 1e-12, "capa 99: 0.0");
    GT_CheckEqF64(t, GTM_LayerScale(w, -1), 0.0, 1e-12, "capa -1: 0.0");
    GT_Check(t, GTM_LayerName(w, 99) == NULL, "capa 99: NULL");

    GTM_Free(w);
}

/* --------------------------------------------------------- 4. timers */

static uint32_t cb_calls;
static void on_timer(GTMWorld* w, uint32_t h, void* ud)
{
    (void)w;
    (void)h;
    cb_calls += (uint32_t)(uintptr_t)ud;
}

static void test_timers(GTTester* t)
{
    GTMWorld* w = GTM_New(NULL);

    /* one-shot: dispara exactamente una vez */
    uint32_t t1 = GTM_TimerStart(w, 0, 1.0, 0);
    GT_Check(t, t1 != 0, "handle de timer válido");
    GT_Check(t, GTM_TimerActive(w, t1), "timer activo al instante");
    GT_CheckEqF64(t, GTM_TimerDuration(w, t1), 1.0, 1e-12, "duración");
    GT_CheckEqF64(t, GTM_TimerRemaining(w, t1), 1.0, 1e-12, "restante inicial");

    for (int f = 0; f < 59; f++) {
        GTM_Tick(w, 1.0 / 60.0);
        GT_CheckEqU64(t, GTM_TimersFiredCount(w), 0, "sin disparos antes de 1 s");
    }
    GTM_Tick(w, 1.0 / 60.0);
    GT_CheckEqU64(t, GTM_TimersFiredCount(w), 1, "dispara exactamente a 1 s");
    GT_Check(t, GTM_TimersFiredAt(w, 0) == t1, "fired[0] es el timer");
    GT_Check(t, !GTM_TimerActive(w, t1), "one-shot se libera");
    GT_CheckEqF64(t, GTM_TimerRemaining(w, t1), -1.0, 1e-12, "liberado: -1");

    /* repetitivo finito: 1 s x (2 extra + 1) */
    uint32_t t2 = GTM_TimerStart(w, 0, 0.5, 2);
    int fires2 = 0;
    for (int f = 0; f < 200; f++) {
        GTM_Tick(w, 1.0 / 60.0);
        fires2 += (int)GTM_TimersFiredCount(w);
    }
    GT_CheckEqI64(t, fires2, 3, "repetitivo finito: 3 disparos");
    GT_Check(t, !GTM_TimerActive(w, t2), "finito muere tras repeticiones");

    /* infinito: -1, sigue disparando y nunca muere */
    uint32_t t3 = GTM_TimerStart(w, 0, 0.25, -1);
    GT_CheckEqI64(t, GTM_TimerRepeats(w, t3), -1, "repeats -1 = infinito");
    int fires3 = 0;
    for (int f = 0; f < 64; f++) {
        GTM_Tick(w, 1.0 / 64.0); /* 1/64 es binario exacto: cero deriva */
        fires3 += (int)GTM_TimersFiredCount(w);
    }
    GT_CheckEqI64(t, fires3, 4, "infinito: 4 disparos en 1 s exacto");
    GT_Check(t, GTM_TimerActive(w, t3), "infinito nunca muere");
    GTM_TimerCancel(w, t3);
    GT_Check(t, !GTM_TimerActive(w, t3), "cancelación del infinito");

    /* callback con contador y userdata */
    cb_calls = 0;
    uint32_t t4 = GTM_TimerStart(w, 0, 0.1, 0);
    GTM_TimerSetCallback(w, t4, on_timer, (void*)(uintptr_t)7);
    for (int f = 0; f < 20; f++)
        GTM_Tick(w, 1.0 / 60.0);
    GT_CheckEqU64(t, cb_calls, 7, "callback con userdata 7");

    /* timer en capa congelada no avanza; en capa 2x avanza doble */
    int frozen = GTM_AddLayer(w, "frozen", 0.0);
    int fast = GTM_AddLayer(w, "fast", 2.0);
    uint32_t tf = GTM_TimerStart(w, frozen, 0.5, 0);
    uint32_t tt = GTM_TimerStart(w, fast, 0.5, 0);
    for (int f = 0; f < 45; f++)
        GTM_Tick(w, 1.0 / 60.0);
    GT_Check(t, GTM_TimerActive(w, tf), "capa congelada: timer intacto");
    GT_Check(t, !GTM_TimerActive(w, tt), "capa 2x: 45 frames = 1.5 s");

    /* handles inválidos y cancelaciones dobles: seguras */
    GTM_TimerCancel(w, 0);
    GTM_TimerCancel(w, 999999);
    GT_Check(t, !GTM_TimerActive(w, 0), "handle 0 nunca activo");
    GT_CheckEqU64(t, GTM_TimerStart(w, -5, 1.0, 0), 0, "capa inválida: 0");
    GT_CheckEqU64(t, GTM_TimerStart(w, 0, 0.0, 0), 0, "duración 0: 0");
    GT_CheckEqU64(t, GTM_TimerStart(w, 0, -1.0, 0), 0, "duración negativa: 0");

    /* generación: cancelar y recrear en el mismo slot mata el handle viejo */
    uint32_t t5 = GTM_TimerStart(w, 0, 2.0, 0);
    GTM_TimerCancel(w, t5);
    uint32_t t6 = GTM_TimerStart(w, 0, 2.0, 0);
    GT_Check(t, !GTM_TimerActive(w, t5), "handle viejo muerto tras reuso");
    GT_Check(t, GTM_TimerActive(w, t6), "handle nuevo vivo");

    GTM_Free(w);
}

/* --------------------------------------------------------- 5. alarms */

static void test_alarms(GTTester* t)
{
    GTMWorld* w = GTM_New(NULL);

    GT_Check(t, GTM_AlarmSet(w, 42, 0, 0.5), "alarma 0 set");
    GT_Check(t, GTM_AlarmSet(w, 42, 3, 1.0), "alarma 3 set");
    GT_CheckEqF64(t, GTM_AlarmRemaining(w, 42, 0), 0.5, 1e-12, "restante alarma 0");
    GT_CheckEqF64(t, GTM_AlarmRemaining(w, 42, 1), -1.0, 1e-12, "sin set: apagada");
    GT_CheckEqF64(t, GTM_AlarmRemaining(w, 7, 0), -1.0, 1e-12, "dueño sin banco");

    GT_CheckEqU64(t, GTM_AlarmFiredMask(w, 42), 0, "mask inicial 0");
    for (int f = 0; f < 30; f++) {
        GTM_Tick(w, 1.0 / 60.0);
        GT_Check(t, GTM_AlarmFired(w, 42, 0) == false, "alarma 0 no dispara antes");
    }
    GTM_Tick(w, 1.0 / 60.0);
    GT_Check(t, GTM_AlarmFired(w, 42, 0), "alarma 0 disparó este frame");
    GT_Check(t, !GTM_AlarmFired(w, 42, 3), "alarma 3 aún no");
    GT_CheckEqF64(t, GTM_AlarmRemaining(w, 42, 0), -1.0, 1e-12, "convención -1");
    GT_CheckEqU64(t, GTM_AlarmFiredMask(w, 42), 0x01, "mask 0x01");

    GTM_Tick(w, 0.5);
    GT_Check(t, GTM_AlarmFired(w, 42, 3), "alarma 3 disparó (1 s consumido)");

    /* rearmar y apagar con segundos <= 0 */
    GT_Check(t, GTM_AlarmSet(w, 42, 1, 0.25), "rearmar alarma 1");
    GTM_Tick(w, 0.25);
    GT_Check(t, GTM_AlarmFired(w, 42, 1), "alarma 1 disparó");
    GT_Check(t, GTM_AlarmSet(w, 42, 2, 5.0), "alarma 2 set");
    GT_Check(t, GTM_AlarmSet(w, 42, 2, 0.0), "set <= 0 apaga");
    GT_CheckEqF64(t, GTM_AlarmRemaining(w, 42, 2), -1.0, 1e-12, "alarma 2 apagada");

    /* slots y dueños inválidos: falsos, no crash */
    GT_Check(t, !GTM_AlarmSet(w, 42, -1, 1.0), "slot -1 rechazado");
    GT_Check(t, !GTM_AlarmSet(w, 42, GTM_ALARM_SLOTS, 1.0), "slot fuera de rango");
    GT_Check(t, !GTM_AlarmFired(w, 42, 99), "fired fuera de rango: false");
    GT_CheckEqF64(t, GTM_AlarmRemaining(w, 42, -3), -1.0, 1e-12, "slot -3: -1");

    GTM_Free(w);
}

/* --------------------------------------------------------- 6. tweens */

static uint32_t tw_done_calls;
static void on_tween(GTMWorld* w, uint32_t h, void* ud)
{
    (void)w;
    (void)h;
    tw_done_calls += (uint32_t)(uintptr_t)ud;
}

static void test_tweens(GTTester* t)
{
    GTMWorld* w = GTM_New(NULL);

    /* endpoints exactos de todas las easings */
    for (int e = GTM_EASE_LINEAR; e <= GTM_EASE_BOUNCE_OUT; e++) {
        GT_CheckEqF64(t, GTM_Ease((GTMEase)e, 0.0), 0.0, 1e-12, "ease(0)=0");
        GT_CheckEqF64(t, GTM_Ease((GTMEase)e, 1.0), 1.0, 1e-12, "ease(1)=1");
        GT_CheckEqF64(t, GTM_Ease((GTMEase)e, -0.5), 0.0, 1e-12, "clamp inferior");
        GT_CheckEqF64(t, GTM_Ease((GTMEase)e, 1.5), 1.0, 1e-12, "clamp superior");
    }
    GT_CheckEqF64(t, GTM_Ease(GTM_EASE_QUAD_IN, 0.5), 0.25, 1e-12, "quad in");
    GT_CheckEqF64(t, GTM_Ease(GTM_EASE_QUAD_OUT, 0.5), 0.75, 1e-12, "quad out");
    GT_CheckEqF64(t, GTM_Ease(GTM_EASE_SINE_OUT, 0.5), 1.0 / sqrt(2.0), 1e-12,
                  "sine out");
    GT_Check(t, GTM_Ease(GTM_EASE_BACK_OUT, 0.5) > 1.0, "back out: overshoot");
    GT_Check(t, GTM_Ease(GTM_EASE_ELASTIC_OUT, 0.5) > 0.9, "elastic out > 0.9");

    /* tween lineal: valor exacto al final, lista de finished, callback */
    float bound = -1.0f;
    uint32_t t1 = GTM_TweenStart(w, 0, 0.0, 10.0, 1.0, GTM_EASE_LINEAR);
    GTM_TweenBind(w, t1, &bound);
    tw_done_calls = 0;
    GTM_TweenSetCallback(w, t1, on_tween, (void*)(uintptr_t)3);

    for (int f = 0; f < 59; f++) {
        GTM_Tick(w, 1.0 / 60.0);
        GT_CheckEqU64(t, GTM_TweensFinishedCount(w), 0, "sin finish antes de 1 s");
    }
    GT_Check(t, GTM_TweenActive(w, t1), "tween activo a 59/60");
    GT_CheckEqF64(t, GTM_TweenValue(w, t1), 10.0 * (59.0 / 60.0), 1e-9,
                  "valor lineal exacto");
    GT_CheckEqF64(t, bound, 10.0 * (59.0 / 60.0), 1e-6, "bind sigue al tween");

    GTM_Tick(w, 1.0 / 60.0);
    GT_Check(t, !GTM_TweenActive(w, t1), "tween terminó y se liberó");
    GT_CheckEqU64(t, GTM_TweensFinishedCount(w), 1, "1 finished");
    GT_Check(t, GTM_TweensFinishedAt(w, 0) == t1, "finished[0] es el tween");
    GT_Check(t, bound == 10.0f, "aterrizaje EXACTO en el target");
    GT_CheckEqU64(t, tw_done_calls, 3, "callback on_done x3");

    /* tween en capa slowmo (0.25x) tarda 4x */
    int slow = GTM_AddLayer(w, "slow", 0.25);
    uint32_t t2 = GTM_TweenStart(w, slow, 0.0, 4.0, 1.0, GTM_EASE_LINEAR);
    for (int f = 0; f < 60; f++)
        GTM_Tick(w, 1.0 / 60.0);
    GT_Check(t, GTM_TweenActive(w, t2), "slowmo: solo 0.25 s de tween");
    GT_CheckEqF64(t, GTM_TweenValue(w, t2), 1.0, 1e-9, "valor a 0.25 s");
    for (int f = 0; f < 200; f++)
        GTM_Tick(w, 1.0 / 60.0);
    GT_Check(t, !GTM_TweenActive(w, t2), "slowmo termina en 4x tiempo");

    /* cancel, bind, invalidos */
    uint32_t t3 = GTM_TweenStart(w, 0, 5.0, 0.0, 0.5, GTM_EASE_CUBIC_OUT);
    float b3 = 0.0f;
    GTM_TweenBind(w, t3, &b3);
    GTM_Tick(w, 0.25);
    GT_Check(t, b3 > 0.0f && b3 < 5.0f, "bind avanza entre extremos");
    GTM_TweenCancel(w, t3);
    GT_Check(t, !GTM_TweenActive(w, t3), "tween cancelado");
    GT_CheckEqU64(t, GTM_TweenStart(w, 0, 0, 1, 0.0, GTM_EASE_LINEAR), 0,
                  "duración 0: 0");
    GT_CheckEqU64(t, GTM_TweenStart(w, 77, 0, 1, 1.0, GTM_EASE_LINEAR), 0,
                  "capa inexistente: 0");
    GT_CheckEqF64(t, GTM_TweenValue(w, 0), 0.0, 1e-12, "handle 0: valor 0");

    GTM_Free(w);
}

/* ------------------------------------------------- 7. determinismo golden */

typedef struct Snapshot {
    double time, realTime, alpha, l1, l2;
    uint64_t ticks;
    uint32_t timersActive, tweensActive;
} Snapshot;

static void snap(GTMWorld* w, Snapshot* s)
{
    GTMStats st;
    GTM_GetStats(w, &st);
    s->time = st.time;
    s->realTime = st.realTime;
    s->alpha = st.alpha;
    s->l1 = GTM_LayerTime(w, 1);
    s->l2 = GTM_LayerTime(w, 2);
    s->ticks = st.ticks;
    s->timersActive = st.activeTimers;
    s->tweensActive = st.activeTweens;
}

static void run_scenario(GTMWorld* w)
{
    GTM_AddLayer(w, "a", 0.5);
    GTM_AddLayer(w, "b", 1.5);
    uint32_t t = GTM_TimerStart(w, 0, 0.4, 3);
    uint32_t tw = GTM_TweenStart(w, 1, 0.0, 8.0, 1.2, GTM_EASE_CUBIC_INOUT);
    (void)tw;
    float dummy = 0.0f;
    GTM_TweenBind(w, tw, &dummy);
    GTM_AlarmSet(w, 100, 2, 0.7);
    for (int f = 0; f < 240; f++) {
        double dt = 1.0 / 60.0;
        if (f % 17 == 0)
            dt *= 2.0; /* frames con hambre: misma secuencia, mismo estado */
        GTM_Tick(w, dt);
        if (f == 100)
            GTM_TimerCancel(w, t);
    }
}

static void test_determinismo(GTTester* t)
{
    GTMWorld* a = GTM_New(NULL);
    GTMWorld* b = GTM_New(NULL);

    run_scenario(a);
    run_scenario(b);

    Snapshot sa, sb;
    snap(a, &sa);
    snap(b, &sb);
    GT_CheckBytes(t, &sa, &sb, sizeof(Snapshot), "gemelos: foto bit a bit");

    /* el mismo mundo reproducido desde cero da la misma foto */
    GTMWorld* c = GTM_New(NULL);
    run_scenario(c);
    Snapshot sc;
    snap(c, &sc);
    GT_CheckBytes(t, &sa, &sc, sizeof(Snapshot), "re-run: foto bit a bit");

    /* golden de la run: la secuencia exacta de dt fija el estado final */
    GT_Golden(t, "../../test/gtime/golden/determinismo_v1.bin", &sa, sizeof(Snapshot));

    GTM_Free(a);
    GTM_Free(b);
    GTM_Free(c);
}

/* --------------------------------------------------------- 8. pausa + stats */

static void test_pausa_capa(GTTester* t)
{
    GTMWorld* w = GTM_New(NULL);
    int sim = GTM_AddLayer(w, "sim", 1.0);
    int anim = GTM_AddLayer(w, "anim", 2.0);
    GT_Check(t, sim == 1 && anim == 2, "capa 0 = maestra");

    /* timer en la capa pausada no avanza; en la activa sí */
    uint32_t tp = GTM_TimerStart(w, sim, 0.1, 0);
    uint32_t ta = GTM_TimerStart(w, anim, 0.1, 0);
    GT_Check(t, GTM_SetLayerPaused(w, sim, true), "pausar capa sim");
    GT_Check(t, GTM_LayerPaused(w, sim) && !GTM_LayerPaused(w, anim),
             "solo sim pausada");
    GT_CheckEqF64(t, GTM_LayerTime(w, sim), 0.0, 1e-12, "sim en 0");
    double tAnim0 = GTM_LayerTime(w, anim);
    for (int f = 0; f < 12; f++)
        GTM_Tick(w, 1.0 / 60.0);
    GT_CheckEqF64(t, GTM_LayerTime(w, sim), 0.0, 1e-12, "sim congelada");
    GT_Check(t, GTM_LayerTime(w, anim) > tAnim0, "anim sigue");
    GT_CheckEqF64(t, GTM_TimerRemaining(w, tp), 0.1, 1e-12, "timer pausado: intacto");
    GT_Check(t, GTM_TimerRemaining(w, ta) < 0.1, "timer activo descontó");
    GT_CheckEqU64(t, GTM_TickCount(w), 12, "maestro sigue contando");
    /* la capa maestra no se pausa */
    GT_Check(t, !GTM_SetLayerPaused(w, 0, true), "maestra: pausa rechazada");
    GT_Check(t, !GTM_LayerPaused(w, 0), "maestra nunca pausada");
    /* reanudar: el tiempo vuelve a correr desde donde quedó */
    GT_Check(t, GTM_SetLayerPaused(w, sim, false), "reanudar sim");
    GTM_Tick(w, 1.0 / 60.0);
    GT_CheckEqF64(t, GTM_LayerTime(w, sim), 1.0 / 60.0, 1e-9, "reanudada: avanza");
    /* defensiva */
    GT_Check(t, !GTM_SetLayerPaused(NULL, 1, true), "NULL: rechazado");
    GT_Check(t, !GTM_LayerPaused(NULL, 1), "NULL: nunca pausada");
    GT_Check(t, !GTM_LayerPaused(w, 99), "capa 99: false");
    GTM_Free(w);
}

static void test_stats(GTTester* t)
{
    GTMWorld* w = GTM_New(NULL);
    GTMStats st;
    GTM_GetStats(w, &st);
    GT_CheckEqI64(t, st.layers, 1, "solo master");
    GT_CheckEqU64(t, st.ticks, 0, "ticks 0");
    GT_CheckEqF64(t, st.time, 0.0, 1e-12, "time 0");

    GTM_AddLayer(w, "x", 1.0);
    GTM_TimerStart(w, 0, 2.0, -1);
    GTM_TweenStart(w, 0, 0, 1, 3.0, GTM_EASE_LINEAR);
    GTM_AlarmSet(w, 1, 0, 1.0);
    GTM_Tick(w, 1.0 / 60.0);
    GTM_GetStats(w, &st);
    GT_CheckEqI64(t, st.layers, 2, "2 capas");
    GT_CheckEqU64(t, st.ticks, 1, "1 tick");
    GT_CheckEqU64(t, st.activeTimers, 1, "1 timer activo");
    GT_CheckEqU64(t, st.activeTweens, 1, "1 tween activo");
    GT_CheckEqU64(t, st.alarmOwners, 1, "1 dueño de alarmas");
    GT_CheckEqI64(t, st.stepsThisFrame, 1, "1 paso");
    GT_Check(t, st.alpha < 0.001, "alpha ~0");
    GT_CheckEqU64(t, st.firedThisFrame, 0, "0 disparos");

    GTM_Free(w);

    /* mundo NULL: todo seguro */
    GT_CheckEqF64(t, GTM_Time(NULL), 0.0, 1e-12, "NULL: time 0");
    GT_CheckEqU64(t, GTM_TickCount(NULL), 0, "NULL: ticks 0");
    GTM_Tick(NULL, 0.016);
    GTM_GetStats(NULL, &st);
    GT_Check(t, true, "NULL: sin crash");
}

int main(void)
{
    GTTester* t = GT_New("gtime oraculo");

    test_acumulador(t);
    test_espiral(t);
    test_escalas(t);
    test_timers(t);
    test_alarms(t);
    test_tweens(t);
    test_determinismo(t);
    test_pausa_capa(t);
    test_stats(t);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
