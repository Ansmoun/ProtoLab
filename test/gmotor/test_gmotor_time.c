/* test_gmotor_time.c — oráculo de la capa fina gmotor × gtime.
 * Determinista: dts conocidos, cero relojes del sistema, números exactos. */
#include <stdio.h>
#include <math.h>
#include "gmotor_time.h"

static int failures = 0;
#define CHK(cond) do { if (!(cond)) { printf("FALLO %d: %s\n", __LINE__, #cond); failures++; } } while (0)

static int updates;
static void upd(GMotor* m, double dt, void* ud) { (void)m; (void)ud; updates++; CHK(dt > 1.0/121.0 && dt < 1.0/59.0); }
static void drw(GMotor* m, double a, void* ud)  { (void)m; (void)ud; (void)a; }
static int g_shots;
static void alarma(GTMWorld* w, uint32_t h, void* ud) { (void)w; (void)h; (void)ud; g_shots++; }

int main(void)
{
    printf("== %s / %s ==\n", GMOTOR_VERSION, GM_TIME_VERSION);

    /* -- args malos: 0 updates, 0 ticks de gtime ---------------------- */
    {
        updates = 0;
        GMotor m; GMCfg mc = GM_DefaultCfg();
        GMCbs cbs = {0,0,upd,drw,0};
        CHK(GM_Init(&m, &mc, &cbs, 0) == GM_OK);
        GTMConfig tc = {0};
        GTMWorld* w = GTM_New(&tc);
        CHK(w != 0);
        CHK(GM_TickTime(0, w, 1.0/60.0) == 0);
        CHK(GM_TickTime(&m, 0, 1.0/60.0) == 0);
        CHK(GM_TickTime(&m, w, 0.0) == 0);
        CHK(GM_TickTime(&m, w, -0.016) == 0);
        CHK(m.stats.ticks == 0 && GTM_TickCount(w) == 0 && updates == 0);
        GTM_Free(w);
    }

    /* -- composición: primer dt anulado en AMBAS; techo de ambos lados -- */
    {
        updates = 0;
        GMotor m; GMCfg mc = GM_DefaultCfg();      /* 60 Hz, first_dt_zero */
        GMCbs cbs = {0,0,upd,drw,0};
        CHK(GM_Init(&m, &mc, &cbs, 0) == GM_OK);
        GTMConfig tc = {0}; tc.fixedDt = 1.0/60.0;
        GTMWorld* w = GTM_New(&tc);
        uint32_t tmr = GTM_TimerStart(w, 0, 1.0, 0);   /* dispara a 1 s */
        CHK(tmr != 0);

        /* frame 1: descarte LÖVE — gtime NO lo consume, motor no updatea. */
        CHK(GM_TickTime(&m, w, 1.0/60.0) == 0);
        CHK(updates == 0);
        CHK(GTM_TickCount(w) == 0 && GTM_Time(w) == 0.0);

        /* frames 2-61: 60 updates de motor, 60 pasos de gtime. El timer
           de 1 s dispara EXACTAMENTE en el frame en que el paso 60 cae. */
        for (int i = 0; i < 60; i++) CHK(GM_TickTime(&m, w, 1.0/60.0) == 1);
        CHK(updates == 60);
        CHK(GTM_TickCount(w) == 60);
        CHK(GTM_TimersFiredCount(w) == 1 && GTM_TimersFiredAt(w, 0) == tmr);

        /* frame 62: dt 0.5 s → 5 updates de motor Y 5 pasos de gtime
           (techo anti-espiral de 5 en ambos, en el MISMO frame compuesto). */
        CHK(GM_TickTime(&m, w, 0.5) == 5);
        CHK(GTM_StepsThisFrame(w) == 5);
        CHK(GTM_TickCount(w) == 65);

        /* dt despreciable: 0 updates; el tick de gtime es inofensivo. */
        CHK(GM_TickTime(&m, w, 1e-9) == 0);
        CHK(GTM_TickCount(w) == 65 && m.stats.ticks == 63);

        /* alpha en rango y render compuesto no rompe nada. */
        CHK(m.alpha >= 0.0 && m.alpha < 1.0);
        GM_Draw(&m);
        CHK(m.stats.draws == 1);

        /* invariante clave: SIN doble contabilidad. gtime avanzó solo los
           pasos fijos consumidos; el tiempo real es el alimentado menos el
           frame descartado. */
        CHK(fabs(GTM_Time(w) - 65.0/60.0) < 1e-12);
        CHK(fabs(GTM_RealTime(w) - (1.0 + 0.5 + 1e-9)) < 1e-6);
        GTM_Free(w);
    }

    /* -- timers/tweens avanzan durante los updates compuestos; pausa por
       capa congela SOLO su capa --------------------------------------- */
    {
        g_shots = 0; updates = 0;
        GMotor m; GMCfg mc = GM_DefaultCfg(); mc.first_dt_zero = false;
        GMCbs cbs = {0,0,upd,drw,0};
        CHK(GM_Init(&m, &mc, &cbs, 0) == GM_OK);
        GTMConfig tc = {0};
        GTMWorld* w = GTM_New(&tc);
        uint32_t tmr = GTM_TimerStart(w, 0, 2.0, -1);  /* cada 2 s, infinito */
        GTM_TimerSetCallback(w, tmr, alarma, 0);
        float destination = 0.0f;
        uint32_t tw = GTM_TweenStart(w, 0, 0.0, 10.0, 1.0, GTM_EASE_LINEAR);
        GTM_TweenBind(w, tw, &destination);
        CHK(GTM_AddLayer(w, "fx", 1.0) == 1);
        uint32_t tmr_fx = GTM_TimerStart(w, 1, 0.5, -1);
        CHK(tmr_fx != 0);

        /* 121 frames de 1/60 → 121 pasos: el timer de 2 s dispara una vez
           (paso 120); el tween de 1 s aterrizó EXACTO en 10.0. */
        for (int i = 0; i < 121; i++) GM_TickTime(&m, w, 1.0/60.0);
        CHK(g_shots == 1);
        CHK(GTM_TweenActive(w, tw) == false);
        CHK(destination == 10.0f);
        CHK(updates == 121);

        /* pausa de la capa fx: su tiempo y su timer se congelan; el
           reloj maestro y el motor siguen. */
        CHK(GTM_SetLayerPaused(w, 0, true) == false);  /* maestra intocable */
        CHK(GTM_SetLayerPaused(w, 1, true) == true);
        double t_fx = GTM_LayerTime(w, 1);
        for (int i = 0; i < 60; i++) GM_TickTime(&m, w, 1.0/60.0);
        CHK(GTM_TickCount(w) == 181);            /* el paso fijo siguió */
        CHK(updates == 181);
        CHK(GTM_LayerTime(w, 1) == t_fx);        /* fx congelada */
        CHK(fabs(GTM_TimerRemaining(w, tmr_fx) -
                 (GTM_TimerDuration(w, tmr_fx) - 1.0/60.0)) < 1e-12);
        CHK(g_shots == 1);                    /* master disparará en 240 */
        GTM_Free(w);
    }

    /* -- determinismo byte a bit: la misma secuencia, el mismo estado -- */
    {
        GMotor a, b;
        GMCfg mc = GM_DefaultCfg();
        GMCbs ca = {0,0,upd,drw,0}, cb = {0,0,upd,drw,0};
        CHK(GM_Init(&a, &mc, &ca, 0) == GM_OK && GM_Init(&b, &mc, &cb, 0) == GM_OK);
        GTMConfig tc = {0};
        GTMWorld* wa = GTM_New(&tc); GTMWorld* wb = GTM_New(&tc);
        const double dts[] = { 1.0/60.0, 0.033, 0.5, 1.0/60.0, 0.0, 1.0/60.0 };
        for (int i = 0; i < 6; i++) {
            GM_TickTime(&a, wa, dts[i]);
            GM_TickTime(&b, wb, dts[i]);
        }
        CHK(GTM_TickCount(wa) == GTM_TickCount(wb));
        CHK(a.stats.updates == b.stats.updates);
        CHK(fabs(GTM_Time(wa) - GTM_Time(wb)) < 1e-15);
        CHK(fabs(a.alpha - b.alpha) < 1e-15);
        GTM_Free(wa); GTM_Free(wb);
    }

    if (failures == 0) printf("OK: test_gmotor_time 100%%\n");
    else printf("FALLOS: %d\n", failures);
    return failures != 0;
}
