/* test_gmotor_f0 — oráculo de la profundización F0 (gtest, casa).
 *
 * Servicios declarativos: orden = declaración, duplicados rechazados,
 * congelados tras el primer Tick, reciben los updates, contador.
 * Snapshot/Restore (handmade-hero H2): bit-exacto, gemelas A/B memcmp,
 * idempotente, rechazo de magic/version/cap/hash, error como valor.
 * Presupuesto duro: snapshot+restore ≤ 0.05 ms (par), 8 servicios
 * vacíos ≤ 0.01 ms por Tick.
 */
#include <string.h>
#include <stdio.h>

#include "gtest.h"
#include "gmotor.h"

static int svc_log_n;
static char svc_log[8][32];
static int svc_last_updates[8];

static void svc_a(GMotor* m, int updates, void* ud) {
    (void)m; (void)ud;
    if (svc_log_n < 8) {
        snprintf(svc_log[svc_log_n], 32, "a");
        svc_last_updates[svc_log_n] = updates;
        svc_log_n++;
    }
}
static void svc_b(GMotor* m, int updates, void* ud) {
    (void)m; (void)ud;
    if (svc_log_n < 8) {
        snprintf(svc_log[svc_log_n], 32, "b");
        svc_last_updates[svc_log_n] = updates;
        svc_log_n++;
    }
}
static void game_update(GMotor* m, double dt, void* ud) {
    (void)m; (void)dt; (void)ud;
}
static void game_render(GMotor* m, double alpha, void* ud) {
    (void)m; (void)alpha; (void)ud;
}

static GMServiceDef defs_ab[2] = { { "a", svc_a }, { "b", svc_b } };

static GMotor* fresh_motor(GTTester* t, GMotor* m) {
    GMCfg cfg = GM_DefaultCfg();
    GMCbs cbs = { .update = game_update, .render = game_render };
    GMResult r = GM_Init(m, &cfg, &cbs, NULL);
    GT_CheckEqI64(t, r, GM_OK, "Init OK");
    return (r == GM_OK) ? m : NULL;
}

static int phase_services(GTTester* t) {
    GMotor m;
    if (!fresh_motor(t, &m)) return 1;

    /* orden = declaración */
    GT_CheckEqI64(t, GM_SetServices(&m, defs_ab, 2), GM_OK, "SetServices OK");

    svc_log_n = 0;
    GM_Tick(&m, 1.0 / 60.0); /* primer dt anulado: 0 updates */
    GT_CheckEqU64(t, (uint64_t)(svc_log_n >= 2), 1,
                  "servicios corren también con 0 updates");
    GT_CheckEqI64(t, svc_last_updates[0], 0, "reciben 0 updates en el primer dt");
    GT_Check(t, strcmp(svc_log[0], "a") == 0 && strcmp(svc_log[1], "b") == 0,
             "orden de servicios = declaración (a, b)");

    svc_log_n = 0;
    GM_Tick(&m, 4.0 / 60.0); /* 4 updates */
    GT_CheckEqI64(t, svc_last_updates[0], 4, "reciben los updates del Tick");

    GT_CheckEqU64(t, m.stats.services, 4, "contador de servicios");

    /* congelados tras el primer Tick */
    GMServiceDef defs2[1] = { { "c", svc_a } };
    GT_CheckEqI64(t, GM_SetServices(&m, defs2, 1), GM_ERR_ARG,
                  "SetServices tras el primer Tick = error");

    /* validaciones de declaración */
    GMotor m2;
    if (!fresh_motor(t, &m2)) return 1;
    GMServiceDef dup[2] = { { "x", svc_a }, { "x", svc_b } };
    GT_CheckEqI64(t, GM_SetServices(&m2, dup, 2), GM_ERR_ARG, "duplicado = error");
    GMServiceDef nulo[1] = { { NULL, svc_a } };
    GT_CheckEqI64(t, GM_SetServices(&m2, nulo, 1), GM_ERR_ARG, "nombre NULL = error");
    GMServiceDef fnnulo[1] = { { "y", NULL } };
    GT_CheckEqI64(t, GM_SetServices(&m2, fnnulo, 1), GM_ERR_ARG, "fn NULL = error");
    char long_name[GM_SERVICE_NAME + 1];
    memset(long_name, 'z', sizeof long_name - 1);
    long_name[sizeof long_name - 1] = 0;
    GMServiceDef deflargo[1] = { { long_name, svc_a } };
    GT_CheckEqI64(t, GM_SetServices(&m2, deflargo, 1), GM_ERR_ARG,
                  "nombre >= 32 = error");
    GT_CheckEqI64(t, GM_SetServices(&m2, defs_ab, GM_MAX_SERVICES + 1), GM_ERR_ARG,
                  "n > 16 = error");
    return 0;
}

/* helper del oráculo: corrompe la versión (u32 en 4..7) */
static void corromper_version(unsigned char* p) {
    memset(p + 4, 0xFF, 4);
}

static int phase_snapshot(GTTester* t) {
    const size_t cap = GM_SnapshotSize();
    GT_Check(t, cap >= 104 && cap <= 128, "tamaño fijo razonable");

    /* gemelas A/B: mismos servicios declarados, mismo snapshot y misma
     * secuencia de dt variable = memcmp idéntico tras 20 Ticks */
    GMotor a, b;
    if (!fresh_motor(t, &a) || !fresh_motor(t, &b)) return 1;
    GT_CheckEqI64(t, GM_SetServices(&a, defs_ab, 2), GM_OK, "servicios en A");
    GT_CheckEqI64(t, GM_SetServices(&b, defs_ab, 2), GM_OK, "servicios en B");

    static unsigned char snap[128];
    for (int i = 0; i < 10; i++) GM_Tick(&a, 1.0 / 60.0);
    GT_CheckEqI64(t, GM_Snapshot(&a, snap, sizeof snap), GM_OK, "Snapshot OK");

    GT_CheckEqI64(t, GM_Restore(&b, snap, cap), GM_OK, "Restore OK");
    for (int i = 0; i < 20; i++) {
        double dt = (i % 3 == 0) ? 3.0 / 60.0 : 1.0 / 60.0;
        GM_Tick(&a, dt);
        GM_Tick(&b, dt);
        GM_Draw(&a);
        GM_Draw(&b);
    }
    GT_CheckBytes(t, &a, &b, sizeof(GMotor), "gemelas A/B memcmp tras 20 Ticks");

    /* la gemela continuó con la misma secuencia: sus snapshots coinciden */
    static unsigned char snap2[128], snapA2[128];
    GT_CheckEqI64(t, GM_Snapshot(&a, snapA2, sizeof snapA2), GM_OK, "Snapshot A2 OK");
    GT_CheckEqI64(t, GM_Snapshot(&b, snap2, sizeof snap2), GM_OK, "Snapshot B2 OK");
    GT_CheckBytes(t, snap2, snapA2, cap, "snapshot tras restore = gemela");

    /* rechazos con error como valor */
    GMotor c;
    if (!fresh_motor(t, &c)) return 1;
    GT_CheckEqI64(t, GM_Restore(&c, snap, cap - 1), GM_ERR_ARG, "cap chico = error");
    static unsigned char malo[128];
    memcpy(malo, snap, cap);
    malo[0] = 'X';
    GT_CheckEqI64(t, GM_Restore(&c, malo, cap), GM_ERR_ARG, "magic malo = error");
    memcpy(malo, snap, cap);
    corromper_version(malo);
    GT_CheckEqI64(t, GM_Restore(&c, malo, cap), GM_ERR_ARG, "versión mala = error");
    /* c no declaró los servicios de a/b: el hash no puede coincidir */
    memcpy(malo, snap, cap);
    GT_CheckEqI64(t, GM_Restore(&c, malo, cap), GM_ERR_ARG,
                  "hash de servicios distinto = error");

    /* mismos servicios declarados: restore acepta */
    GT_CheckEqI64(t, GM_SetServices(&c, defs_ab, 2), GM_OK, "servicios en C");
    memcpy(malo, snap, cap);
    GT_CheckEqI64(t, GM_Restore(&c, malo, cap), GM_OK,
                  "mismos servicios declarados = restore OK");

    /* idempotencia pura: restore sin Ticks intermedios = snapshot idéntico */
    static unsigned char snap3[128];
    GT_CheckEqI64(t, GM_Snapshot(&c, snap3, sizeof snap3), GM_OK, "Snapshot C OK");
    GT_CheckBytes(t, snap3, snap, cap, "snapshot(restore(snap)) = snap");

    /* presupuesto duro: par snapshot+restore ≤ 0.05 ms */
    double t0 = GT_NowMs();
    for (int i = 0; i < 1000; i++) {
        GM_Snapshot(&c, snap2, sizeof snap2);
        GM_Restore(&c, snap2, cap);
    }
    double par_ms = (GT_NowMs() - t0) / 1000.0;
    GT_Budget(t, "snapshot+restore (par)", par_ms, 0.05);
    return 0;
}

int main(void) {
    GTTester* t = GT_New("gmotor-f0");
    phase_services(t);
    phase_snapshot(t);

    /* presupuesto: 8 servicios vacíos por Tick ≤ 0.01 ms */
    {
        GMotor m;
        if (fresh_motor(t, &m)) {
            GMServiceDef defs[8];
            char names[8][8];
            for (int i = 0; i < 8; i++) {
                snprintf(names[i], 8, "s%d", i);
                defs[i].name = names[i];
                defs[i].fn = svc_a;
            }
            GT_CheckEqI64(t, GM_SetServices(&m, defs, 8), GM_OK, "8 servicios OK");
            double t0 = GT_NowMs();
            for (int i = 0; i < 1000; i++) GM_Tick(&m, 1.0 / 60.0);
            double per_tick = (GT_NowMs() - t0) / 1000.0;
            GT_Budget(t, "8 servicios por Tick", per_tick, 0.01);
        }
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
