/* fuzz_gtime.c — fuzz determinista (gtest) de gtime: 50k operaciones LCG
 * sobre un mundo real (capas, pausas, escalas, timers, tweens, alarms)
 * con las invariantes del diseño (docs/DESIGN.md) verificadas en cada
 * iteración + golden byte a byte del estado final + presupuesto de tick
 * con límite duro. Sale 0 solo si TODO pasó. */
#include "../../modules/gtime/src/gtime.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

#define N_LAYERS 4

typedef struct {
    GTMWorld* w;
    int layer[N_LAYERS];
    bool pausada[N_LAYERS];
    double escala[N_LAYERS];
    double t_prev[N_LAYERS];      /* LayerTime tras la iteración anterior */
    uint32_t timers[32];
    int n_timers;
    uint32_t tweens[16];
    int n_tweens;
    uint64_t shots, vueltas;
} Ctx;

/* dt BINARIOS (regla de la casa: sin deriva FP en goldens) */
static const double DTS[2] = { 1.0 / 64.0, 1.0 / 128.0 };

static const double ESCALAS[4] = { 0.25, 0.5, 1.0, 2.0 };

static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    Ctx* c = (Ctx*)ud;
    uint32_t op = a % 8;
    int li = (b >> 3) % N_LAYERS;

    switch (op) {
    case 0:
    case 1: {
        double dt = DTS[op];
        for (int i = 0; i < N_LAYERS; i++) c->t_prev[i] = GTM_LayerTime(c->w, c->layer[i]);
        GTM_Tick(c->w, dt);
        for (int i = 0; i < N_LAYERS; i++) {
            double t = GTM_LayerTime(c->w, c->layer[i]);
            /* TODAS las capas (master incluida) avanzan continuo con su
             * escala; el reloj de PASO FIJO es GTM_Time, no LayerTime */
            if (c->pausada[i]) {
                if (t != c->t_prev[i]) return 20;      /* capa pausada avanzó */
            } else {
                double want = c->t_prev[i] + dt * c->escala[i];
                if (t < want - 1e-9 || t > want + 1e-9) return 21; /* delta mal */
            }
        }
        c->shots += GTM_TimersFiredCount(c->w);
        c->vueltas += GTM_TweensFinishedCount(c->w);
        break;
    }
    case 2: { /* pausa/unpause */
        bool p = (b & 1u) != 0;
        if (li == 0) p = false;                        /* master no se pausa */
        GTM_SetLayerPaused(c->w, c->layer[li], p);
        c->pausada[li] = GTM_LayerPaused(c->w, c->layer[li]);
        if (c->pausada[li] != p && li != 0) return 22;
        break;
    }
    case 3: { /* escala */
        double s = ESCALAS[(b >> 8) % 4];
        GTM_SetLayerScale(c->w, c->layer[li], s);
        if (GTM_LayerScale(c->w, c->layer[li]) != s) return 23;
        c->escala[li] = s;
        break;
    }
    case 4: { /* timer nuevo (duración binaria) */
        if (c->n_timers < 32) {
            double dur = DTS[b % 2] * (double)((b >> 8) % 8 + 1);
            uint32_t h = GTM_TimerStart(c->w, c->layer[li], dur, (int32_t)(b % 3) - 1);
            if (!GTM_TimerActive(c->w, h)) return 24;  /* activo inmediato */
            c->timers[c->n_timers++] = h;
        }
        break;
    }
    case 5: { /* cancelar un timer vivo */
        if (c->n_timers > 0) {
            uint32_t k = (b >> 5) % (uint32_t)c->n_timers;
            GTM_TimerCancel(c->w, c->timers[k]);
            if (GTM_TimerActive(c->w, c->timers[k])) return 25;
            c->timers[k] = c->timers[--c->n_timers];
        }
        break;
    }
    case 6: { /* tween nuevo */
        if (c->n_tweens < 16) {
            double dur = DTS[b % 2] * (double)((b >> 8) % 4 + 1);
            uint32_t h = GTM_TweenStart(c->w, c->layer[li], 0.0, 8.0, dur,
                                        (GTMEase)(b % 13));
            if (!GTM_TweenActive(c->w, h)) return 26;
            c->tweens[c->n_tweens++] = h;
        }
        break;
    }
    default: { /* alarma: set + convención -1 */
        uint32_t owner = b % 7;
        if (b & 4u) GTM_AlarmSet(c->w, owner, (int)(a % 8), DTS[b % 2] * 4.0);
        double rem = GTM_AlarmRemaining(c->w, owner, (int)(a % 8));
        if (!(rem == -1.0 || rem >= 0.0)) return 27;   /* nunca NaN ni < -1 */
        break;
    }
    }

    /* invariante global: tick count monótono y Time == TickCount*FixedDt */
    static uint64_t prev_ticks;
    if (caso == 0) prev_ticks = 0;
    uint64_t ticks = GTM_TickCount(c->w);
    if (ticks < prev_ticks) return 28;
    prev_ticks = ticks;
    double t = GTM_Time(c->w);
    double want = (double)ticks * GTM_FixedDt(c->w);
    if (t < want - 1e-9 || t > want + 1e-9) return 29;
    return 0;
}

int main(void)
{
    int rc = 0;
    GTTester* t = GT_New("gtime fuzz");

    /* F1: fuzz 50k con invariantes exactas */
    Ctx c;
    memset(&c, 0, sizeof(c));
    c.w = GTM_New(NULL);
    char name[16];
    for (int i = 0; i < N_LAYERS; i++) {
        snprintf(name, sizeof(name), i == 0 ? "master" : "capa%d", i);
        c.layer[i] = GTM_AddLayer(c.w, name, ESCALAS[i]);
        /* la escala REAL es la del mundo (master ya existía con 1.0) */
        c.escala[i] = GTM_LayerScale(c.w, c.layer[i]);
    }
    GT_Fuzz(t, "gtime", 0x51E15u, 50000u, fuzz_op, &c);

    /* F2: golden byte a byte del estado final de contadores */
    {
        struct {
            uint64_t ticks;
            double time;
            double layer[N_LAYERS];
            uint64_t shots, vueltas;
        } est;
        memset(&est, 0, sizeof(est));
        est.ticks = GTM_TickCount(c.w);
        est.time = GTM_Time(c.w);
        for (int i = 0; i < N_LAYERS; i++)
            est.layer[i] = GTM_LayerTime(c.w, c.layer[i]);
        est.shots = c.shots;
        est.vueltas = c.vueltas;
        GT_Golden(t, "../../test/gtime/golden/fuzz_state_v1.bin", &est, sizeof(est));
    }

    /* F3: presupuesto de tick medido con límite duro (contrato 0.05 ms) */
    {
        GTMWorld* w = GTM_New(NULL);
        int l = GTM_AddLayer(w, "juego", 1.0);
        for (int i = 0; i < 8; i++)
            GTM_TimerStart(w, l, 0.25 * (i + 1), -1);
        GTM_TweenStart(w, l, 0.0, 100.0, 2.0, GTM_EASE_SINE_INOUT);
        float bind = 0.0f;
        GTM_TweenBind(w, GTM_TweenStart(w, l, 0.0, 1.0, 1.0, GTM_EASE_BACK_OUT),
                      &bind);
        double t0 = GT_NowMs();
        for (int i = 0; i < 10000; i++) GTM_Tick(w, 1.0 / 64.0);
        double per_tick = (GT_NowMs() - t0) / 10000.0;
        GT_Budget(t, "tick con 8 timers + 2 tweens", per_tick, 0.05);
        printf("presupuesto: %.4f ms por tick (contrato <= 0.05)\n", per_tick);
        GTM_Free(w);
    }

    GTM_Free(c.w);
    GT_Summary(t);
    rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
