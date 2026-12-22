/* gmotor — oráculo del módulo. Sin ventana, sin dependencias.
 *
 * Cubre: argumentos y callbacks imprescindibles, primer dt anulado
 * (semántica LÖVE), acumulador y alpha, techo anti-espiral con descarte
 * de deuda, quit con veto, doble ejecución de load imposible, y el
 * GOLDEN ESPEJO: traza byte a byte de un script determinista contra
 * ../../test/gmotor/golden/gmotor_trace.golden (mismo orden observable que
 * callbacks.lua: load → update* → render → quit/veto).
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "gmotor.h"

static int g_pass;
static int g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) {                                                        \
            g_pass++;                                                      \
        } else {                                                           \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

/* ---------------- traza para el golden --------------------------------- */

#define TRACE_MAX 8192
static char g_trace[TRACE_MAX];

static void trace_add(const char* fmt, ...) {
    char line[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    size_t n = strlen(g_trace);
    if (n + strlen(line) + 2 < TRACE_MAX) {
        if (n > 0) g_trace[n++] = '\n';
        strcpy(g_trace + n, line);
    }
}

static void tr_load(GMotor* m, void* ud) { (void)m; (void)ud; trace_add("load"); }
static void tr_update(GMotor* m, double dt, void* ud) {
    (void)m; (void)ud; trace_add("update %.6f", dt);
}
static void tr_render(GMotor* m, double alpha, void* ud) {
    (void)m; (void)ud; trace_add("render %.6f", alpha);
}
static void tr_error(GMotor* m, GMError err, void* ud) {
    (void)m; (void)ud;
    trace_add("error %s", err == GM_ERR_SPIRAL ? "SPIRAL" : "?");
}
static bool tr_quit(GMotor* m, int code, void* ud) {
    (void)m; (void)ud;
    trace_add("quit %d", code);
    return code == 1; /* veto solo si el código es 1 */
}

static void reset_trace(void) { g_trace[0] = '\0'; }

/* Escenario A: ticks manuales — orden, alpha y espiral. */
static void escenario_a(void) {
    GMCfg cfg = GM_DefaultCfg();
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);
    cbs.load = tr_load;
    cbs.update = tr_update;
    cbs.render = tr_render;
    cbs.error = tr_error;
    cbs.quit = tr_quit;

    GMotor m;
    GMResult r = GM_Init(&m, &cfg, &cbs, NULL);
    trace_add("init %d", (int)r);

    GM_Tick(&m, 0.0);              /* dt no positivo: ignorado */
    trace_add("tick0 u=%llu", (unsigned long long)m.stats.updates);
    GM_Tick(&m, 0.5);              /* primer dt real: anulado por cfg */
    trace_add("first u=%llu", (unsigned long long)m.stats.updates);

    double step = 1.0 / 60.0;
    int n = GM_Tick(&m, step * 2.5); /* 2 updates y alpha 0.5 */
    trace_add("mid n=%d alpha=%.6f", n, m.alpha);
    GM_Draw(&m);

    n = GM_Tick(&m, step * 12.0);  /* 12 steps > techo 5: espiral */
    trace_add("spiral n=%d alpha=%.6f", n, m.alpha);

    GM_Quit(&m, 1);                /* veto: no sale */
    trace_add("exit_req %d", m.quit_requested ? 1 : 0);
    GM_Quit(&m, 0);                /* aceptado */
    trace_add("exit_req %d", m.quit_requested ? 1 : 0);
    trace_add("stats u=%llu d=%llu t=%llu",
              (unsigned long long)m.stats.updates,
              (unsigned long long)m.stats.draws,
              (unsigned long long)m.stats.ticks);
}

/* Escenario B: GM_Run con reloj falsificado — el loop por defecto. */
static double g_fake_clock;
static double fake_clock(void* ud) {
    (void)ud;
    g_fake_clock += 0.010; /* 10 ms por lectura → 20 ms por frame */
    return g_fake_clock;
}

static int g_updates_b;
static void run_update(GMotor* m, double dt, void* ud) {
    (void)ud;
    trace_add("update %.6f", dt);
    g_updates_b++;
    if (g_updates_b == 3) GM_Quit(m, 1); /* vetado */
    if (g_updates_b == 5) GM_Quit(m, 0); /* aceptado */
}

static void escenario_b(void) {
    GMCfg cfg = GM_DefaultCfg();
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);
    cbs.update = run_update;
    cbs.render = tr_render;
    cbs.quit = tr_quit;

    GMotor m;
    GM_Init(&m, &cfg, &cbs, NULL);

    /* El closure por defecto: mismo contrato que love.run. */
    int code = GM_Run(&m, fake_clock, NULL, NULL, NULL, 0.0);
    trace_add("run exit=%d", code);
}

/* ---------------- oráculo ------------------------------------------------ */

static void test_argumentos(void) {
    GMCfg cfg = GM_DefaultCfg();
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);
    cbs.update = tr_update;
    cbs.render = tr_render;

    GMotor m;
    CHECK(GM_Init(NULL, &cfg, &cbs, NULL) == GM_ERR_ARG);
    CHECK(GM_Init(&m, NULL, &cbs, NULL) == GM_ERR_ARG);
    CHECK(GM_Init(&m, &cfg, NULL, NULL) == GM_ERR_ARG);

    GMCbs incompletos = cbs;
    incompletos.render = NULL;
    CHECK(GM_Init(&m, &cfg, &incompletos, NULL) == GM_ERR_NO_CALLBACKS);

    GMCfg hz_mala = cfg;
    hz_mala.hz = 0.0;
    CHECK(GM_Init(&m, &hz_mala, &cbs, NULL) == GM_ERR_ARG);
    GMCfg techo_malo = cfg;
    techo_malo.max_updates_per_frame = 0;
    CHECK(GM_Init(&m, &techo_malo, &cbs, NULL) == GM_ERR_ARG);
}

static void test_orden_y_alpha(void) {
    GMCfg cfg = GM_DefaultCfg();
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);
    cbs.update = tr_update;
    cbs.render = tr_render;

    GMotor m;
    CHECK(GM_Init(&m, &cfg, &cbs, NULL) == GM_OK);
    CHECK(m.stats.updates == 0);

    double step = 1.0 / 60.0;
    CHECK(GM_Tick(&m, 0.7) == 0);        /* primer dt: anulado */
    CHECK(GM_Tick(&m, step * 1.5) == 1); /* 1 update, alpha 0.5 */
    CHECK(m.alpha > 0.499 && m.alpha < 0.501);
    GM_Draw(&m);
    CHECK(m.stats.draws == 1);
}

int main(void) {
    test_argumentos();
    test_orden_y_alpha();

    /* GOLDEN ESPEJO: regenerar con `make golden` si el contrato cambia
     * de forma deliberada; el diff manual ES la revisión. */
    reset_trace();
    escenario_a();
    escenario_b();

#ifdef GMOTOR_GEN_GOLDEN
    FILE* out = fopen("../../test/gmotor/golden/gmotor_trace.golden", "w");
    if (!out) {
        printf("FAIL golden: no se puede escribir el golden\n");
        return 1;
    }
    fputs(g_trace, out);
    fclose(out);
    printf("golden regenerado\n");
    return 0;
#else

    FILE* f = fopen("../../test/gmotor/golden/gmotor_trace.golden", "r");
    if (!f) {
        printf("FAIL golden: no existe ../../test/gmotor/golden/gmotor_trace.golden\n");
        g_fail++;
    } else {
        char golden[TRACE_MAX];
        size_t n = fread(golden, 1, sizeof golden - 1, f);
        golden[n] = '\0';
        fclose(f);
        if (strcmp(golden, g_trace) != 0) {
            printf("FAIL golden espejo: la traza difiere\n");
            printf("--- esperado ---\n%s\n--- obtenido ---\n%s\n",
                   golden, g_trace);
            g_fail++;
        } else {
            g_pass++;
        }
    }

    printf("gmotor oracle: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
#endif /* GMOTOR_GEN_GOLDEN */
}
