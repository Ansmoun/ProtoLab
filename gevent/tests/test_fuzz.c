/* gevent — fuzz DETERMINISTA de la cola: LCG con semilla fija, 20 000 ops
 * (emit / emitNow / tick drenante / consultas) sobre 8 eventos con un
 * suscriptor fijo cada uno. La sombra simula la entrega (FIFO por evento,
 * EmitNow inmediato, maxPerTick, drops con cola llena) y se compara con lo
 * recibido tras CADA op. Sin rand(). */
#include "gevent.h"

#include <stdio.h>
#include <string.h>

#define NEV 8
#define NOPS 20000
#define QCAP 128      /* maxQueue del config */
#define PERTICK 10    /* maxPerTick del config */

static int g_total, g_fallan;

#define CHECK(cond)                                                       \
    do {                                                                  \
        g_total++;                                                        \
        if (!(cond)) {                                                    \
            g_fallan++;                                                   \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                 \
    } while (0)

static char g_nombres[NEV][8];
static int g_subs[NEV];

/* sombra: UNA cola global FIFO (la de gevent), maxPerTick GLOBAL */
static int g_pendEv[QCAP];
static uint32_t g_pendTag[QCAP];
static int g_head, g_tail, g_pendN;
static uint32_t g_esperado[NEV][NOPS + QCAP];
static uint32_t g_recibido[NEV][NOPS + QCAP];
static int g_nEsperado[NEV], g_nRecibido[NEV], g_verificado[NEV];
static uint32_t g_lcg;

static uint32_t rnd(uint32_t n) {
    g_lcg = g_lcg * 1103515245u + 12345u;
    return (g_lcg >> 8) % n;
}

static void on_ev(const GEVEvent* ev, void* userData) {
    int idx = *(int*)userData;
    g_recibido[idx][g_nRecibido[idx]++] = ev->tag;
    CHECK(ev->nombre != NULL && strcmp(ev->nombre, g_nombres[idx]) == 0);
}

/* compara recibido contra esperado, solo el tramo nuevo (incremental) */
static void compara(void) {
    for (int e = 0; e < NEV; e++) {
        int n = g_nRecibido[e] < g_nEsperado[e] ? g_nRecibido[e]
                                                : g_nEsperado[e];
        for (int i = g_verificado[e]; i < n; i++)
            CHECK(g_recibido[e][i] == g_esperado[e][i]);
        if (g_nRecibido[e] == g_nEsperado[e] && n > g_verificado[e])
            g_verificado[e] = n;
    }
}

static void drena(float dt) {
    GEV_Tick(dt);
    int movidos = 0;
    while (g_pendN > 0 && movidos < PERTICK) { /* presupuesto GLOBAL */
        int e = g_pendEv[g_head];
        g_esperado[e][g_nEsperado[e]++] = g_pendTag[g_head];
        g_head = (g_head + 1) % QCAP;
        g_pendN--;
        movidos++;
    }
    compara();
}

static void drena_todo(void) {
    uint32_t guarda = 0;
    while (GEV_Pending() > 0 && guarda++ < 100000) drena(1.0f);
    CHECK(GEV_Pending() == 0);
    compara();
}

int main(void) {
    printf("== gevent — fuzz determinista de la cola (20k ops) ==\n\n");

    GEVConfig cfg = {0};
    cfg.maxQueue = QCAP;
    cfg.maxPerTick = PERTICK;
    CHECK(GEV_Init(&cfg) == GEV_OK);
    for (int e = 0; e < NEV; e++) {
        snprintf(g_nombres[e], 8, "ev%d", e);
        g_subs[e] = GEV_On(g_nombres[e], on_ev, &g_subs[e], 0);
        CHECK(g_subs[e] >= 0);
    }

    g_lcg = 20261216u;
    uint32_t seq = 1;
    for (int op = 0; op < NOPS; op++) {
        uint32_t r = rnd(100);
        int e = (int)rnd(NEV);
        if (r < 55) {
            GEVResult res = GEV_Emit(g_nombres[e], NULL, seq);
            if (g_pendN < QCAP) {
                CHECK(res == GEV_OK);
                g_pendEv[g_tail] = e;
                g_pendTag[g_tail] = seq;
                g_tail = (g_tail + 1) % QCAP;
                g_pendN++;
            } else {
                CHECK(res == GEV_ERR_FULL); /* drop honesto */
            }
            seq++;
        } else if (r < 65) {
            CHECK(GEV_EmitNow(g_nombres[e], NULL, seq) == GEV_OK);
            g_esperado[e][g_nEsperado[e]++] = seq; /* inmediato */
            seq++;
            compara();
        } else if (r < 90) {
            drena(1.0f);
        } else {
            CHECK(GEV_Pending() == (uint32_t)g_pendN);
        }
        if (op % 5000 == 4999) drena_todo();
    }
    drena_todo();

    uint32_t emitidos = 0, entregados = 0;
    for (int e = 0; e < NEV; e++) entregados += (uint32_t)g_nEsperado[e];
    const GEVStats* st = GEV_GetStats();
    emitidos = st->emitted;
    CHECK(entregados > 10000);          /* el bombardeo entregó de verdad */
    CHECK(emitidos >= entregados);      /* coherencia de stats */

    GEV_Shutdown();
    printf("\nfuzz (gevent): %d pasan, %d fallan\n", g_total - g_fallan,
           g_fallan);
    return g_fallan ? 1 : 0;
}
