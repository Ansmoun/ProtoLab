/* test_gtime.c — ORÁCULO del módulo gtime.
 * Golden: misma secuencia de dt => mismo estado (determinismo bit a bit). */
#include "gtime.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int checks = 0, fails = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        checks++;                                                         \
        if (!(cond)) {                                                    \
            fails++;                                                      \
            printf("FAIL ln %d: %s\n", __LINE__, #cond);                  \
        }                                                                 \
    } while (0)

static bool near(double a, double b, double eps)
{
    return fabs(a - b) <= eps;
}

/* ------------------------------------------------- 1. acumulador fijo */

static void test_acumulador(void)
{
    GTMWorld* w = GTM_New(NULL); /* 1/60, 5 pasos, escala 1 */
    CHECK(w != NULL);
    CHECK(near(GTM_FixedDt(w), 1.0 / 60.0, 1e-12));

    const double dt = 1.0 / 60.0;
    for (int f = 0; f < 1000; f++)
        GTM_Tick(w, dt);

    CHECK(GTM_TickCount(w) == 1000);
    CHECK(near(GTM_Time(w), 1000.0 / 60.0, 1e-9));
    CHECK(near(GTM_RealTime(w), 1000.0 / 60.0, 1e-9));
    CHECK(GTM_StepsThisFrame(w) == 1);

    /* dt incompleto: sin pasos, alpha acumulando */
    GTM_Tick(w, dt / 3.0);
    CHECK(GTM_TickCount(w) == 1000);
    CHECK(GTM_StepsThisFrame(w) == 0);
    CHECK(near(GTM_Alpha(w), 1.0 / 3.0, 1e-9));

    /* completar el paso con dt fraccionado */
    GTM_Tick(w, dt / 3.0);
    GTM_Tick(w, dt / 3.0);
    CHECK(GTM_TickCount(w) == 1001);
    CHECK(GTM_StepsThisFrame(w) == 1);
    CHECK(GTM_Alpha(w) == 0.0);

    /* varias llamadas con dt 0: nada cambia */
    for (int i = 0; i < 10; i++)
        GTM_Tick(w, 0.0);
    CHECK(GTM_TickCount(w) == 1001);

    GTM_Free(w);
}

/* -------------------------------------------- 2. guardia anti-espiral */

static void test_espiral(void)
{
    GTMConfig cfg = {0};
    cfg.maxStepsPerFrame = 5;
    GTMWorld* w = GTM_New(&cfg);

    GTM_Tick(w, 1.0); /* 1 s = 60 pasos, cap 5 */
    CHECK(GTM_StepsThisFrame(w) == 5);
    CHECK(GTM_TickCount(w) == 5);
    /* el excedente se descarta: el próximo frame arranca limpio */
    CHECK(GTM_Alpha(w) < 1.0);
    GTM_Tick(w, 1.0 / 1000.0);
    CHECK(GTM_TickCount(w) == 5); /* 0.001 s < 1/60: nada                   */

    /* dt negativo y NaN se tragan (defensivo) */
    GTM_Tick(w, -1.0);
    GTM_Tick(w, NAN);
    CHECK(GTM_TickCount(w) == 5);

    GTM_Free(w);
}

/* -------------------------------------------------------- 3. escalas */

static void test_escalas(void)
{
    GTMWorld* w = GTM_New(NULL);

    /* escala global (capa master) al 50%: la mitad de pasos */
    GTM_SetTimeScale(w, 0.5);
    for (int f = 0; f < 60; f++)
        GTM_Tick(w, 1.0 / 60.0);
    CHECK(GTM_TickCount(w) == 30);
    CHECK(near(GTM_Time(w), 0.5, 1e-9));
    CHECK(near(GTM_RealTime(w), 1.0, 1e-9));

    /* escala 0 = congelado */
    GTM_SetTimeScale(w, 0.0);
    for (int f = 0; f < 60; f++)
        GTM_Tick(w, 1.0 / 60.0);
    CHECK(GTM_TickCount(w) == 30);
    CHECK(GTM_TimeScale(w) == 0.0);

    /* capas: ui a 1.0 sigue, world congelada, slowmo a 0.25 */
    int ui = GTM_AddLayer(w, "ui", 1.0);
    int world = GTM_AddLayer(w, "world", 0.0);
    int slow = GTM_AddLayer(w, "slowmo", 0.25);
    CHECK(ui == 1 && world == 2 && slow == 3);
    CHECK(GTM_AddLayer(w, "ui", 2.0) == 1); /* duplicado: devuelve existente */
    CHECK(strcmp(GTM_LayerName(w, 2), "world") == 0);
    CHECK(GTM_AddLayer(w, NULL, 1.0) == -1);
    CHECK(GTM_LayerByName(w, "noexiste") == -1);

    double ui0 = GTM_LayerTime(w, ui);
    for (int f = 0; f < 60; f++)
        GTM_Tick(w, 1.0 / 60.0);
    CHECK(near(GTM_LayerTime(w, ui) - ui0, 1.0, 1e-9));
    CHECK(GTM_LayerTime(w, world) == 0.0);
    CHECK(near(GTM_LayerTime(w, slow), 0.25, 1e-9));

    /* cambiar escala de capa en caliente */
    GTM_SetLayerScale(w, slow, 2.0);
    GTM_Tick(w, 0.5);
    CHECK(near(GTM_LayerTime(w, slow), 1.25, 1e-9));

    /* capa fuera de rango: segura */
    CHECK(GTM_LayerTime(w, 99) == 0.0);
    CHECK(GTM_LayerScale(w, -1) == 0.0);
    CHECK(GTM_LayerName(w, 99) == NULL);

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

static void test_timers(void)
{
    GTMWorld* w = GTM_New(NULL);

    /* one-shot: dispara exactamente una vez */
    uint32_t t1 = GTM_TimerStart(w, 0, 1.0, 0);
    CHECK(t1 != 0);
    CHECK(GTM_TimerActive(w, t1));
    CHECK(near(GTM_TimerDuration(w, t1), 1.0, 1e-12));
    CHECK(near(GTM_TimerRemaining(w, t1), 1.0, 1e-12));

    for (int f = 0; f < 59; f++) {
        GTM_Tick(w, 1.0 / 60.0);
        CHECK(GTM_TimersFiredCount(w) == 0);
    }
    GTM_Tick(w, 1.0 / 60.0);
    CHECK(GTM_TimersFiredCount(w) == 1);
    CHECK(GTM_TimersFiredAt(w, 0) == t1);
    CHECK(!GTM_TimerActive(w, t1)); /* one-shot se libera                    */
    CHECK(near(GTM_TimerRemaining(w, t1), -1.0, 1e-12));

    /* repetitivo finito: 1 s x (2 extra + 1) */
    uint32_t t2 = GTM_TimerStart(w, 0, 0.5, 2);
    int fires2 = 0;
    for (int f = 0; f < 200; f++) {
        GTM_Tick(w, 1.0 / 60.0);
        fires2 += (int)GTM_TimersFiredCount(w);
    }
    CHECK(fires2 == 3);
    CHECK(!GTM_TimerActive(w, t2));

    /* infinito: -1, sigue disparando y nunca muere */
    uint32_t t3 = GTM_TimerStart(w, 0, 0.25, -1);
    CHECK(GTM_TimerRepeats(w, t3) == -1);
    int fires3 = 0;
    for (int f = 0; f < 64; f++) {
        GTM_Tick(w, 1.0 / 64.0); /* 1/64 es binario exacto: cero deriva     */
        fires3 += (int)GTM_TimersFiredCount(w);
    }
    CHECK(fires3 == 4);
    CHECK(GTM_TimerActive(w, t3));
    GTM_TimerCancel(w, t3);
    CHECK(!GTM_TimerActive(w, t3));

    /* callback con contador y userdata */
    cb_calls = 0;
    uint32_t t4 = GTM_TimerStart(w, 0, 0.1, 0);
    GTM_TimerSetCallback(w, t4, on_timer, (void*)(uintptr_t)7);
    for (int f = 0; f < 20; f++)
        GTM_Tick(w, 1.0 / 60.0);
    CHECK(cb_calls == 7);

    /* timer en capa congelada no avanza; en capa 2x avanza doble */
    int frozen = GTM_AddLayer(w, "frozen", 0.0);
    int fast = GTM_AddLayer(w, "fast", 2.0);
    uint32_t tf = GTM_TimerStart(w, frozen, 0.5, 0);
    uint32_t tt = GTM_TimerStart(w, fast, 0.5, 0);
    for (int f = 0; f < 45; f++)
        GTM_Tick(w, 1.0 / 60.0);
    CHECK(GTM_TimerActive(w, tf));   /* congelado: intacto                    */
    CHECK(!GTM_TimerActive(w, tt));  /* 45 frames * 2x * (1/60) = 1.5 s       */

    /* handles inválidos y cancelaciones dobles: seguras */
    GTM_TimerCancel(w, 0);
    GTM_TimerCancel(w, 999999);
    CHECK(!GTM_TimerActive(w, 0));
    CHECK(GTM_TimerStart(w, -5, 1.0, 0) == 0);
    CHECK(GTM_TimerStart(w, 0, 0.0, 0) == 0);
    CHECK(GTM_TimerStart(w, 0, -1.0, 0) == 0);

    /* generación: cancelar y recrear en el mismo slot mata el handle viejo */
    uint32_t t5 = GTM_TimerStart(w, 0, 2.0, 0);
    GTM_TimerCancel(w, t5);
    uint32_t t6 = GTM_TimerStart(w, 0, 2.0, 0);
    CHECK(!GTM_TimerActive(w, t5));
    CHECK(GTM_TimerActive(w, t6));

    GTM_Free(w);
}

/* --------------------------------------------------------- 5. alarms */

static void test_alarms(void)
{
    GTMWorld* w = GTM_New(NULL);

    CHECK(GTM_AlarmSet(w, 42, 0, 0.5));
    CHECK(GTM_AlarmSet(w, 42, 3, 1.0));
    CHECK(near(GTM_AlarmRemaining(w, 42, 0), 0.5, 1e-12));
    CHECK(GTM_AlarmRemaining(w, 42, 1) == -1.0); /* sin set: apagada          */
    CHECK(GTM_AlarmRemaining(w, 7, 0) == -1.0);  /* dueño sin banco           */

    CHECK(GTM_AlarmFiredMask(w, 42) == 0);
    for (int f = 0; f < 30; f++) {
        GTM_Tick(w, 1.0 / 60.0);
        CHECK(GTM_AlarmFired(w, 42, 0) == false);
    }
    GTM_Tick(w, 1.0 / 60.0);
    CHECK(GTM_AlarmFired(w, 42, 0)); /* slot 0 disparó este frame             */
    CHECK(!GTM_AlarmFired(w, 42, 3));
    CHECK(GTM_AlarmRemaining(w, 42, 0) == -1.0); /* convención: -1 apagada    */
    CHECK(GTM_AlarmFiredMask(w, 42) == 0x01);

    GTM_Tick(w, 0.5);
    CHECK(GTM_AlarmFired(w, 42, 3)); /* 1 s consumido                          */

    /* rearmar y apagar con segundos <= 0 */
    CHECK(GTM_AlarmSet(w, 42, 1, 0.25));
    GTM_Tick(w, 0.25);
    CHECK(GTM_AlarmFired(w, 42, 1));
    CHECK(GTM_AlarmSet(w, 42, 2, 5.0));
    CHECK(GTM_AlarmSet(w, 42, 2, 0.0)); /* set <= 0 apaga                      */
    CHECK(GTM_AlarmRemaining(w, 42, 2) == -1.0);

    /* slots y dueños inválidos: falsos, no crash */
    CHECK(!GTM_AlarmSet(w, 42, -1, 1.0));
    CHECK(!GTM_AlarmSet(w, 42, GTM_ALARM_SLOTS, 1.0));
    CHECK(!GTM_AlarmFired(w, 42, 99));
    CHECK(GTM_AlarmRemaining(w, 42, -3) == -1.0);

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

static void test_tweens(void)
{
    GTMWorld* w = GTM_New(NULL);

    /* endpoints exactos de todas las easings */
    for (int e = GTM_EASE_LINEAR; e <= GTM_EASE_BOUNCE_OUT; e++) {
        CHECK(near(GTM_Ease((GTMEase)e, 0.0), 0.0, 1e-12));
        CHECK(near(GTM_Ease((GTMEase)e, 1.0), 1.0, 1e-12));
        CHECK(near(GTM_Ease((GTMEase)e, -0.5), 0.0, 1e-12));
        CHECK(near(GTM_Ease((GTMEase)e, 1.5), 1.0, 1e-12));
    }
    CHECK(GTM_Ease(GTM_EASE_QUAD_IN, 0.5) == 0.25);
    CHECK(GTM_Ease(GTM_EASE_QUAD_OUT, 0.5) == 0.75);
    CHECK(near(GTM_Ease(GTM_EASE_SINE_OUT, 0.5), 1.0 / sqrt(2.0), 1e-12));
    CHECK(GTM_Ease(GTM_EASE_BACK_OUT, 0.5) > 1.0); /* overshoot               */
    CHECK(GTM_Ease(GTM_EASE_ELASTIC_OUT, 0.5) > 0.9);

    /* tween lineal: valor exacto al final, lista de finished, callback */
    float bound = -1.0f;
    uint32_t t1 = GTM_TweenStart(w, 0, 0.0, 10.0, 1.0, GTM_EASE_LINEAR);
    GTM_TweenBind(w, t1, &bound);
    tw_done_calls = 0;
    GTM_TweenSetCallback(w, t1, on_tween, (void*)(uintptr_t)3);

    for (int f = 0; f < 59; f++) {
        GTM_Tick(w, 1.0 / 60.0);
        CHECK(GTM_TweensFinishedCount(w) == 0);
    }
    CHECK(GTM_TweenActive(w, t1));
    CHECK(near(GTM_TweenValue(w, t1), 10.0 * (59.0 / 60.0), 1e-9));
    CHECK(near(bound, 10.0 * (59.0 / 60.0), 1e-6));

    GTM_Tick(w, 1.0 / 60.0);
    CHECK(!GTM_TweenActive(w, t1)); /* terminó y se liberó                    */
    CHECK(GTM_TweensFinishedCount(w) == 1);
    CHECK(GTM_TweensFinishedAt(w, 0) == t1);
    CHECK(bound == 10.0f); /* aterrizaje EXACTO en el target                  */
    CHECK(tw_done_calls == 3);

    /* tween en capa slowmo (0.25x) tarda 4x */
    int slow = GTM_AddLayer(w, "slow", 0.25);
    uint32_t t2 = GTM_TweenStart(w, slow, 0.0, 4.0, 1.0, GTM_EASE_LINEAR);
    for (int f = 0; f < 60; f++)
        GTM_Tick(w, 1.0 / 60.0);
    CHECK(GTM_TweenActive(w, t2)); /* solo 0.25 s de tween                    */
    CHECK(near(GTM_TweenValue(w, t2), 1.0, 1e-9));
    for (int f = 0; f < 200; f++)
        GTM_Tick(w, 1.0 / 60.0);
    CHECK(!GTM_TweenActive(w, t2));

    /* cancel, bind, invalidos */
    uint32_t t3 = GTM_TweenStart(w, 0, 5.0, 0.0, 0.5, GTM_EASE_CUBIC_OUT);
    float b3 = 0.0f;
    GTM_TweenBind(w, t3, &b3);
    GTM_Tick(w, 0.25);
    CHECK(b3 > 0.0f && b3 < 5.0f);
    GTM_TweenCancel(w, t3);
    CHECK(!GTM_TweenActive(w, t3));
    CHECK(GTM_TweenStart(w, 0, 0, 1, 0.0, GTM_EASE_LINEAR) == 0);
    CHECK(GTM_TweenStart(w, 77, 0, 1, 1.0, GTM_EASE_LINEAR) == 0);
    CHECK(GTM_TweenValue(w, 0) == 0.0);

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

static void test_determinismo(void)
{
    GTMWorld* a = GTM_New(NULL);
    GTMWorld* b = GTM_New(NULL);

    run_scenario(a);
    run_scenario(b);

    Snapshot sa, sb;
    snap(a, &sa);
    snap(b, &sb);
    CHECK(memcmp(&sa, &sb, sizeof(Snapshot)) == 0);

    /* el mismo mundo reproducido desde cero da la misma foto */
    GTMWorld* c = GTM_New(NULL);
    run_scenario(c);
    Snapshot sc;
    snap(c, &sc);
    CHECK(memcmp(&sa, &sc, sizeof(Snapshot)) == 0);

    GTM_Free(a);
    GTM_Free(b);
    GTM_Free(c);
}

/* ----------------------------------------------------------- 8. stats */

static void test_pausa_capa(void)
{
    GTMWorld* w = GTM_New(NULL);
    int sim = GTM_AddLayer(w, "sim", 1.0);
    int anim = GTM_AddLayer(w, "anim", 2.0);
    CHECK(sim == 1 && anim == 2);        /* capa 0 = maestra */

    /* timer en la capa pausada no avanza; en la activa sí */
    uint32_t tp = GTM_TimerStart(w, sim, 0.1, 0);
    uint32_t ta = GTM_TimerStart(w, anim, 0.1, 0);
    CHECK(GTM_SetLayerPaused(w, sim, true));
    CHECK(GTM_LayerPaused(w, sim) && !GTM_LayerPaused(w, anim));
    CHECK(near(GTM_LayerTime(w, sim), 0.0, 1e-12));
    double tAnim0 = GTM_LayerTime(w, anim);
    for (int f = 0; f < 12; f++)
        GTM_Tick(w, 1.0 / 60.0);
    CHECK(GTM_LayerTime(w, sim) == 0.0);              /* congelada        */
    CHECK(GTM_LayerTime(w, anim) > tAnim0);           /* sigue            */
    CHECK(GTM_TimerRemaining(w, tp) == 0.1);          /* sin descontar    */
    CHECK(GTM_TimerRemaining(w, ta) < 0.1);           /* descontó         */
    CHECK(GTM_TickCount(w) == 12);                    /* maestro sigue    */
    /* la capa maestra no se pausa */
    CHECK(!GTM_SetLayerPaused(w, 0, true));
    CHECK(!GTM_LayerPaused(w, 0));
    /* reanudar: el tiempo vuelve a correr desde donde quedó */
    CHECK(GTM_SetLayerPaused(w, sim, false));
    GTM_Tick(w, 1.0 / 60.0);
    CHECK(near(GTM_LayerTime(w, sim), 1.0 / 60.0, 1e-9));
    /* defensiva */
    CHECK(!GTM_SetLayerPaused(NULL, 1, true));
    CHECK(!GTM_LayerPaused(NULL, 1));
    CHECK(!GTM_LayerPaused(w, 99));
    GTM_Free(w);
}

static void test_stats(void)
{
    GTMWorld* w = GTM_New(NULL);
    GTMStats st;
    GTM_GetStats(w, &st);
    CHECK(st.layers == 1); /* master                                          */
    CHECK(st.ticks == 0 && st.time == 0.0);

    GTM_AddLayer(w, "x", 1.0);
    GTM_TimerStart(w, 0, 2.0, -1);
    GTM_TweenStart(w, 0, 0, 1, 3.0, GTM_EASE_LINEAR);
    GTM_AlarmSet(w, 1, 0, 1.0);
    GTM_Tick(w, 1.0 / 60.0);
    GTM_GetStats(w, &st);
    CHECK(st.layers == 2);
    CHECK(st.ticks == 1);
    CHECK(st.activeTimers == 1);
    CHECK(st.activeTweens == 1);
    CHECK(st.alarmOwners == 1);
    CHECK(st.stepsThisFrame == 1);
    CHECK(st.alpha < 0.001);
    CHECK(st.firedThisFrame == 0);

    GTM_Free(w);

    /* mundo NULL: todo seguro */
    CHECK(GTM_Time(NULL) == 0.0);
    CHECK(GTM_TickCount(NULL) == 0);
    GTM_Tick(NULL, 0.016);
    GTM_GetStats(NULL, &st);
}

int main(void)
{
    test_acumulador();
    test_espiral();
    test_escalas();
    test_timers();
    test_alarms();
    test_tweens();
    test_determinismo();
    test_pausa_capa();
    test_stats();

    printf("gtime oráculo: %d checks, %d fallos\n", checks, fails);
    return (fails == 0) ? 0 : 1;
}
