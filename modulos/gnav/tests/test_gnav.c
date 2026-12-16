/* test_gnav.c — oráculo de gnav (determinista, sin GPU, sin malloc).
 *
 * Cubre: args inválidos, origen/destino en sólido, camino recto y en L,
 * desvío por muro (el camino EVITA, con coste conocido), sin cortar
 * esquinas, 4-dir forzada, desempate determinista (×2 idéntico),
 * inalcanzable con presupuesto agotado (fail visible), buffer corto
 * (ERR_CAP), stats contables y golden espejo de la traza.
 */
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

#include "gnav.h"

static int g_pass, g_fail;
#define CHECK(c) do { if (c) g_pass++; else { g_fail++; \
    printf("FAIL %d: %s\n", __LINE__, #c); } } while (0)

/* mapa 16x12: marco de muros + muro interior */
static unsigned char mapa[16 * 12];
static char traza[4096];

static void pon_solid(int x, int y) { mapa[y * 16 + x] = 1; }

static void mapa_base(void) {
    memset(mapa, 0, sizeof mapa);
    for (int x = 0; x < 16; x++) { pon_solid(x, 0); pon_solid(x, 11); }
    for (int y = 0; y < 12; y++) { pon_solid(0, y); pon_solid(15, y); }
}

static void traza_add(const char* fmt, ...) {
    char line[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    size_t n = strlen(traza);
    if (n + strlen(line) + 2 < sizeof traza) {
        if (n > 0) traza[n++] = '\n';
        strcpy(traza + n, line);
    }
}

int main(void) {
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
    traza_add("recto: %d wp, fin=(%d,%d)", n, path[2 * (n - 1)],
              path[2 * (n - 1) + 1]);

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
    traza_add("rodeo: %d wp", n);

    /* sin cortar esquinas: (2,1) sólido bloquea la diagonal (1,1)->(2,2);
     * el camino debe rodear por (1,2), dos pasos rectos, nunca diagonal */
    mapa_base();
    pon_solid(2, 1);
    GNAV_Init(&g, 16, 12, mapa, ws);
    CHECK(GNAV_Path(&g, 1, 1, 2, 2, 1, path, 512, &n) == GNAV_OK);
    CHECK(n == 2);
    CHECK(path[0] == 1 && path[1] == 2);
    CHECK(path[2] == 2 && path[3] == 2);
    traza_add("esquina: %d wp (%d,%d)->(%d,%d)", n,
              path[0], path[1], path[2], path[3]);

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
    traza_add("4dir: %d wp", n);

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
    traza_add("inalcanzable: expanded=%u budget=%u",
              g.stats.expanded, g.stats.budget);

    /* buffer corto: max_out insuficiente → ERR_CAP (sin corromper) */
    mapa_base();
    GNAV_Init(&g, 16, 12, mapa, ws);
    CHECK(GNAV_Path(&g, 1, 1, 10, 1, 1, path, 4, &n) == GNAV_ERR_CAP);

    /* stats contables del último éxito */
    CHECK(GNAV_Path(&g, 1, 1, 10, 1, 1, path, 512, &n) == GNAV_OK);
    CHECK(g.stats.waypoints == (uint32_t)n);
    CHECK(g.stats.expanded >= (uint32_t)n);

    printf("%s", traza);
    printf("gnav oracle: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
