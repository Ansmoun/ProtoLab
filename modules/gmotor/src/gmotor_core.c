/* gmotor — núcleo C99. Ver gmotor.h, docs/MOTOR.md y docs/DISENO.md. */
#include "gmotor.h"

#include <string.h>

GMCfg GM_DefaultCfg(void) {
    GMCfg c;
    c.hz = 60.0;
    c.max_updates_per_frame = 5;
    c.first_dt_zero = true;
    return c;
}

/* FNV-1a 64 (hash de integridad del snapshot; jamás en la lógica). */
static uint64_t fnv1a(const void* datos, size_t n, uint64_t h) {
    const unsigned char* p = (const unsigned char*)datos;
    for (size_t i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ULL; }
    return h;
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

GMResult GM_SetServices(GMotor* m, const GMServiceDef* svcs, int n) {
    if (!m || n < 0 || n > GM_MAX_SERVICIOS) return GM_ERR_ARG;
    if (m->svcs_frozen) return GM_ERR_ARG;     /* solo antes del primer Tick */
    if (n > 0 && !svcs) return GM_ERR_ARG;
    for (int i = 0; i < n; i++) {
        if (!svcs[i].nombre || !svcs[i].fn) return GM_ERR_ARG;
        if (strlen(svcs[i].nombre) >= GM_SERVICIO_NOMBRE) return GM_ERR_ARG;
        for (int j = 0; j < i; j++) {          /* duplicado = plan inválido */
            if (strcmp(svcs[i].nombre, svcs[j].nombre) == 0) return GM_ERR_ARG;
        }
    }
    for (int i = 0; i < n; i++) {              /* congela la copia */
        memset(m->svcs[i].nombre, 0, GM_SERVICIO_NOMBRE);
        strcpy(m->svcs[i].nombre, svcs[i].nombre);
        m->svcs[i].fn = svcs[i].fn;
    }
    m->n_svcs = n;
    return GM_OK;
}

/* hash FNV de la lista declarada (integridad del snapshot) */
static uint64_t services_hash(const GMotor* m) {
    uint64_t h = 1469598103934665603ULL;
    for (int i = 0; i < m->n_svcs; i++)
        h = fnv1a(m->svcs[i].nombre, strlen(m->svcs[i].nombre) + 1, h);
    return h;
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

/* servicios: UNA llamada por Tick, en orden de declaración */
static void run_services(GMotor* m, int updates) {
    for (int i = 0; i < m->n_svcs; i++)
        m->svcs[i].fn(m, updates, m->ud);
    m->stats.services += (uint64_t)m->n_svcs;
}

int GM_Tick(GMotor* m, double dt) {
    if (!m || dt <= 0.0) return 0;
    m->stats.ticks++;
    if (dt > m->stats.dt_max) m->stats.dt_max = dt;
    m->svcs_frozen = true;

    if (m->first_dt_zero && !m->first_tick_done) {
        m->first_tick_done = true; /* el arranque no hereda salto */
        m->acc = 0.0;
        m->alpha = 0.0;
        run_services(m, 0);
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
    run_services(m, n);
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

/* ---------------- F0: snapshot/restore (handmade-hero H2) --------------- */

/* Layout fijo little-endian; doubles como sus bits exactos.
   16 B de header + 11 slots de u64 = 104 bytes. */
size_t GM_SnapshotSize(void) { return 16 + 11 * 8; }

static void put_u64(unsigned char* p, uint64_t v) {
    for (int i = 0; i < 8; i++) p[i] = (unsigned char)((v >> (8 * i)) & 0xFF);
}
static uint64_t get_u64(const unsigned char* p) {
    uint64_t v = 0;
    for (int i = 0; i < 8; i++) v |= (uint64_t)p[i] << (8 * i);
    return v;
}

GMResult GM_Snapshot(const GMotor* m, void* buf, size_t cap) {
    if (!m || !buf) return GM_ERR_ARG;
    if (cap < GM_SnapshotSize()) return GM_ERR_ARG;

    unsigned char* p = (unsigned char*)buf;
    memset(p, 0, GM_SnapshotSize());
    p[0] = 'G'; p[1] = 'M'; p[2] = 'S'; p[3] = 'N';          /* magic */
    /* version u32 (4..7): el slot de 8 B pisaria el campo bytes (8..15) */
    for (int i = 0; i < 4; i++)
        p[4 + i] = (unsigned char)((GM_SNAPSHOT_VERSION >> (8 * i)) & 0xFF);
    put_u64(p + 8, GM_SnapshotSize());                        /* bytes */
    uint64_t bits;
    memcpy(&bits, &m->hz_step, 8);  put_u64(p + 16, bits); /* bits f64 */
    memcpy(&bits, &m->acc, 8);      put_u64(p + 24, bits);
    memcpy(&bits, &m->alpha, 8);    put_u64(p + 32, bits);
    memcpy(&bits, &m->stats.dt_max, 8); put_u64(p + 40, bits);
    put_u64(p + 48, ((uint64_t)(uint32_t)m->exit_code << 32) |
                    (uint64_t)(uint32_t)m->max_updates);
    put_u64(p + 56, ((uint64_t)m->quit_requested << 2) |
                    ((uint64_t)m->first_tick_done << 1) |
                    (uint64_t)m->first_dt_zero);
    put_u64(p + 64, m->stats.ticks);
    put_u64(p + 72, m->stats.updates);
    put_u64(p + 80, m->stats.draws);
    put_u64(p + 88, m->stats.services);
    put_u64(p + 96, services_hash(m));
    return GM_OK;
}

GMResult GM_Restore(GMotor* m, const void* buf, size_t cap) {
    if (!m || !buf) return GM_ERR_ARG;
    if (cap != GM_SnapshotSize()) return GM_ERR_ARG;
    if (!m->cbs.update || !m->cbs.render || !m->loaded) return GM_ERR_ARG;

    const unsigned char* p = (const unsigned char*)buf;
    if (!(p[0] == 'G' && p[1] == 'M' && p[2] == 'S' && p[3] == 'N'))
        return GM_ERR_ARG;
    uint64_t ver = 0;                      /* version u32 (4..7), sin pisar bytes */
    for (int i = 0; i < 4; i++) ver |= (uint64_t)p[4 + i] << (8 * i);
    if (ver != GM_SNAPSHOT_VERSION) return GM_ERR_ARG;
    if (get_u64(p + 8) != GM_SnapshotSize()) return GM_ERR_ARG;
    if (get_u64(p + 96) != services_hash(m)) return GM_ERR_ARG;

    uint64_t bits = get_u64(p + 16);
    double hz;
    memcpy(&hz, &bits, 8);
    if (!(hz > 0.0)) return GM_ERR_ARG;
    m->hz_step = hz;

    bits = get_u64(p + 24); memcpy(&m->acc, &bits, 8);
    bits = get_u64(p + 32); memcpy(&m->alpha, &bits, 8);
    bits = get_u64(p + 40); memcpy(&m->stats.dt_max, &bits, 8);

    uint64_t cfgslot = get_u64(p + 48);
    m->max_updates = (int)(uint32_t)(cfgslot & 0xFFFFFFFFULL);
    m->exit_code = (int)(uint32_t)(cfgslot >> 32);
    if (m->max_updates < 1) return GM_ERR_ARG;

    uint64_t flags = get_u64(p + 56);
    m->first_dt_zero = (flags & 1) != 0;
    m->first_tick_done = ((flags >> 1) & 1) != 0;
    m->quit_requested = ((flags >> 2) & 1) != 0;

    m->stats.ticks = get_u64(p + 64);
    m->stats.updates = get_u64(p + 72);
    m->stats.draws = get_u64(p + 80);
    m->stats.services = get_u64(p + 88);
    return GM_OK;
}
