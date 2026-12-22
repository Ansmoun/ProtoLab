/* test_gnav.c — ORÁCULO del módulo gnav (F0: bajo gtest).
 *
 * Migración 1:1 del oráculo clásico (27 checks) + presupuesto duro.
 * Cubre: args inválidos, origen/destino en sólido, camino recto y en L,
 * desvío por muro (el camino EVITA, con coste conocido), sin cortar
 * esquinas, 4-dir forzada, desempate determinista (×2 idéntico),
 * inalcanzable con presupuesto agotado (fail visible), buffer corto
 * (ERR_CAP), stats contables.
 */
#include "gnav.h"
#include "../../modulos/gtest/src/gtest.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GTTester* g_t;
#define CHECK(cond) GT_Check(g_t, !!(cond), #cond)

/* mapa 16x12: marco de muros + muro interior */
static unsigned char mapa[16 * 12];

static void pon_solid(int x, int y) { mapa[y * 16 + x] = 1; }

static void mapa_base(void) {
    memset(mapa, 0, sizeof mapa);
    for (int x = 0; x < 16; x++) { pon_solid(x, 0); pon_solid(x, 11); }
    for (int y = 0; y < 12; y++) { pon_solid(0, y); pon_solid(15, y); }
}

int main(void) {
    g_t = GT_New("gnav oráculo");
    static unsigned char ws[GNAV_WORK_BYTES(16, 12)];
    int16_t path[512];
    int n = 0;

    /* args inválidos */
    GNavGrid g;
    mapa_base();
    GNAV_Init(&g, 16, 12, mapa, ws);
    CHECK(GNAV_Path(&g, -1, 1, 3, 1, 1, path, 512, &n) == GNAV_ERR_ARG);
    CHECK(GNAV_Path(&g, 1, 1, 16, 1, 1, path, 512, &n) == GNAV_ERR_ARG);
    CHECK(GNAV_Path(&g, 1, 1, 3, 1, 1, NULL, 512, &n) == GNAV_ERR_ARG);

    /* origen/destino sólidos */
    mapa_base();
    pon_solid(3, 1);
    GNAV_Init(&g, 16, 12, mapa, ws);
    CHECK(GNAV_Path(&g, 3, 1, 5, 1, 1, path, 512, &n) == GNAV_ERR_ARG);
    CHECK(GNAV_Path(&g, 1, 1, 3, 1, 1, path, 512, &n) == GNAV_ERR_ARG);

    /* camino recto: (1,1) → (10,1), coste 9 pasos */
    mapa_base();
    GNAV_Init(&g, 16, 12, mapa, ws);
    CHECK(GNAV_Path(&g, 1, 1, 10, 1, 1, path, 512, &n) == GNAV_OK);
    CHECK(n == 9);
    CHECK(path[2 * (n - 1)] == 10 && path[2 * (n - 1) + 1] == 1);

    /* desvío por muro: muro vertical en x=5 de y=1..5; (1,3)→(9,3) debe
     * rodear por ARRIBA o ABAJO — el desempate fijo elige SIEMPRE la misma */
    mapa_base();
    for (int y = 1; y <= 5; y++) pon_solid(5, y);
    GNAV_Init(&g, 16, 12, mapa, ws);
    CHECK(GNAV_Path(&g, 1, 3, 9, 3, 1, path, 512, &n) == GNAV_OK);
    CHECK(n >= 8);   /* rodea: más largo que la recta */
    bool atraviesa = false;
    for (int i = 0; i < n; i++)
        if (path[2 * i] == 5 && path[2 * i + 1] <= 5) atraviesa = true;
    CHECK(!atraviesa);   /* NINGÚN waypoint atraviesa el muro */

    /* sin cortar esquinas: (2,1) sólido bloquea la diagonal (1,1)->(2,2);
     * el camino debe rodear por (1,2), dos pasos rectos, nunca diagonal */
    mapa_base();
    pon_solid(2, 1);
    GNAV_Init(&g, 16, 12, mapa, ws);
    CHECK(GNAV_Path(&g, 1, 1, 2, 2, 1, path, 512, &n) == GNAV_OK);
    CHECK(n == 2);
    CHECK(path[0] == 1 && path[1] == 2);
    CHECK(path[2] == 2 && path[3] == 2);

    /* 4-dir: coste manhattan, sin diagonales en la traza */
    mapa_base();
    GNAV_Init(&g, 16, 12, mapa, ws);
    CHECK(GNAV_Path(&g, 1, 1, 5, 4, 0, path, 512, &n) == GNAV_OK);
    CHECK(n == 7);                       /* 4+3 pasos rectos */
    bool diag = false;
    for (int i = 1; i < n; i++) {
        int dx = path[2 * i] - path[2 * (i - 1)];
        int dy = path[2 * i + 1] - path[2 * (i - 1) + 1];
        if (dx != 0 && dy != 0) diag = true;
    }
    CHECK(!diag);

    /* desempate determinista: dos búsquedas idénticas → mismo camino */
    int16_t path2[512];
    int n2 = 0;
    CHECK(GNAV_Path(&g, 1, 1, 5, 4, 0, path2, 512, &n2) == GNAV_OK);
    CHECK(n == n2 && memcmp(path, path2, sizeof(int16_t) * 2 * n) == 0);

    /* inalcanzable con presupuesto: pared completa en x=7 y presupuesto
     * de 8 nodos → NOROUTE con fail visible (época: coste acotado) */
    mapa_base();
    for (int y = 1; y <= 10; y++) pon_solid(7, y);
    GNAV_Init(&g, 16, 12, mapa, ws);
    GNAV_SetBudget(&g, 8);
    GNavResult r = GNAV_Path(&g, 1, 5, 13, 5, 1, path, 512, &n);
    CHECK(r == GNAV_ERR_NOROUTE);
    CHECK(g.stats.hit_budget == true);
    CHECK(g.stats.expanded == 8);
    CHECK(g.stats.budget == 8);

    /* buffer corto: max_out insuficiente → ERR_CAP (sin corromper) */
    mapa_base();
    GNAV_Init(&g, 16, 12, mapa, ws);
    CHECK(GNAV_Path(&g, 1, 1, 10, 1, 1, path, 4, &n) == GNAV_ERR_CAP);

    /* stats contables del último éxito */
    CHECK(GNAV_Path(&g, 1, 1, 10, 1, 1, path, 512, &n) == GNAV_OK);
    CHECK(g.stats.waypoints == (uint32_t)n);
    CHECK(g.stats.expanded >= (uint32_t)n);

    /* presupuesto: replan del cazador sobre el grid del demo (24×13),
     * puro cómputo entero — techo 0.05 ms por búsqueda (a -O2; bajo
     * ASan solo se reporta, método casa cf. gsprite/telemetry) */
    {
        enum { DW = 24, DH = 13 };
        static unsigned char dm[DW * DH];
        static unsigned char dws[GNAV_WORK_BYTES(DW, DH)];
        memset(dm, 0, sizeof dm);
        for (int x = 0; x < DW; x++) { dm[x] = 1; dm[(DH - 1) * DW + x] = 1; }
        for (int y = 0; y < DH; y++) { dm[y * DW] = 1; dm[y * DW + DW - 1] = 1; }
        dm[6 * DW + 8] = 1; dm[7 * DW + 8] = 1; dm[8 * DW + 8] = 1;
        dm[3 * DW + 15] = 1; dm[4 * DW + 15] = 1; dm[5 * DW + 15] = 1;
        dm[9 * DW + 18] = 1; dm[10 * DW + 18] = 1;
        GNavGrid dg;
        GNAV_Init(&dg, DW, DH, dm, dws);
        enum { NREP = 20000 };
        volatile int hundir = 0;
        double t0 = GT_NowMs();
        for (int i = 0; i < NREP; i++) {
            int tx = 1 + (i % (DW - 2)), ty = 1 + (i % (DH - 2));
            if (dm[ty * DW + tx]) { tx = 1; ty = 1; }
            hundir += GNAV_Path(&dg, 2, 2, tx, ty, 1, path, 512, &n) == GNAV_OK;
        }
        double msPorBusqueda = (GT_NowMs() - t0) / (double)NREP;
        (void)hundir;
        if (getenv("GT_ASAN")) {
            printf("coste (ASan, SOLO reporte): GNAV_Path 24x13 = %.4f ms "
                   "(certificado a -O2 <= 0.05)\n", msPorBusqueda);
        } else {
            printf("coste: GNAV_Path 24x13 replan = %.4f ms (<= 0.05)\n",
                   msPorBusqueda);
            GT_Budget(g_t, "GNAV_Path 24x13", msPorBusqueda, 0.05);
        }
    }

    GT_Summary(g_t);
    return GT_ExitCode(g_t);
}
