/* gmotor — núcleo C99. Ver gmotor.h y docs/MOTOR.md. */
#include "gmotor.h"

#include <string.h>

GMCfg GM_DefaultCfg(void) {
    GMCfg c;
    c.hz = 60.0;
    c.max_updates_per_frame = 5;
    c.first_dt_zero = true;
    return c;
}

GMResult GM_Init(GMotor* m, const GMCfg* cfg, const GMCbs* cbs, void* ud) {
    if (!m || !cfg || !cbs) return GM_ERR_ARG;
    if (!cbs->update || !cbs->render) return GM_ERR_NO_CALLBACKS;
    if (!(cfg->hz > 0.0) || cfg->max_updates_per_frame < 1) return GM_ERR_ARG;

    memset(m, 0, sizeof *m);
    m->hz_step = cfg->hz;
    m->max_updates = cfg->max_updates_per_frame;
    m->first_dt_zero = cfg->first_dt_zero;
    m->cbs = *cbs;
    m->ud = ud;
    m->alpha = 0.0;

    if (m->cbs.load) m->cbs.load(m, m->ud);
    m->loaded = true;
    return GM_OK;
}

void GM_Quit(GMotor* m, int exit_code) {
    if (!m) return;
    m->quit_requested = true;
    m->exit_code = exit_code;
    if (m->cbs.quit && m->cbs.quit(m, exit_code, m->ud)) {
        m->quit_requested = false; /* veto */
    }
}

bool GM_ShouldExit(const GMotor* m) {
    return m ? m->quit_requested : true;
}

int GM_Tick(GMotor* m, double dt) {
    if (!m || dt <= 0.0) return 0;
    m->stats.ticks++;
    if (dt > m->stats.dt_max) m->stats.dt_max = dt;

    if (m->first_dt_zero && !m->first_tick_done) {
        m->first_tick_done = true; /* el arranque no hereda salto */
        m->acc = 0.0;
        m->alpha = 0.0;
        return 0;
    }

    double step = 1.0 / m->hz_step;
    m->acc += dt;

    int n = 0;
    while (m->acc >= step) {
        if (n >= m->max_updates) {
            /* espiral de la muerte: se descarta el resto, no se
               encadena deuda de tiempo */
            m->acc = 0.0;
            if (m->cbs.error) m->cbs.error(m, GM_ERR_SPIRAL, m->ud);
            break;
        }
        m->acc -= step;
        m->cbs.update(m, step, m->ud);
        m->stats.updates++;
        n++;
    }

    m->alpha = m->acc / step;
    return n;
}

void GM_Draw(GMotor* m) {
    if (!m) return;
    m->cbs.render(m, m->alpha, m->ud);
    m->stats.draws++;
}

int GM_Run(GMotor* m, GM_ClockFn clock_fn, void* clock_ud,
           GM_SleepFn sleep_fn, void* sleep_ud, double min_frame_ms) {
    if (!m || !clock_fn) return -1;

    double last = clock_fn(clock_ud);
    while (!GM_ShouldExit(m)) {
        double now = clock_fn(clock_ud);
        double dt = now - last;
        last = now;

        GM_Tick(m, dt);
        GM_Draw(m);

        if (sleep_fn && min_frame_ms > 0.0) {
            double used_ms = (clock_fn(clock_ud) - last) * 1000.0;
            double rest = min_frame_ms - used_ms;
            if (rest > 1.0) sleep_fn(sleep_ud, rest); /* ceder CPU, no vsync */
        }
    }
    return m->exit_code;
}
