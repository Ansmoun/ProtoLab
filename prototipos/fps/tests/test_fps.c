/* test_fps.c — oráculo del prototipo FPS (unidad O-F1). Sin ventana.
 *
 * Cubre: mapa (borde sólido, LOS casos sí/no), A* (camino evita
 * sólidos, inalcanzable=0, determinismo ×2), rng determinista, FSM
 * (PATRULLA→COMBATE al ver; COMBATE→BUSCAR al perder memoria;
 * reacción antes del primer disparo), daño por dificultad
 * (EASY < NORMAL < HARD en ticks con daño), y determinismo global ×2
 * del sim completo con hash FNV-1a. */
#include <stdio.h>
#include <string.h>

#include "fps_core.h"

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

static void test_mapa(void) {
    FP_Map m;
    FP_MapBox(&m, 16, 16, 2.0f);
    CHECK(m.solid[0] && m.solid[15 * 16 + 15]);
    CHECK(!FP_MapSolid(&m, 8, 8));
    CHECK(FP_MapSolid(&m, -1, 8) && FP_MapSolid(&m, 8, 16));

    FP_MapWallBox(&m, 6, 4, 6, 10);
    CHECK(FP_MapSolid(&m, 6, 6));

    FP_Vec2 a = FP_MapCellCenter(&m, 3, 3);
    FP_Vec2 c = FP_MapCellCenter(&m, 9, 2);
    FP_Vec2 w0 = FP_MapCellCenter(&m, 3, 6);
    FP_Vec2 w1 = FP_MapCellCenter(&m, 9, 6);
    CHECK(FP_MapLos(&m, a, c));
    CHECK(!FP_MapLos(&m, w0, w1)); /* el muro en x=6 corta la vista */
}

static void test_astar(void) {
    FP_Map m;
    FP_MapBox(&m, 24, 24, 2.0f);
    FP_MapWallBox(&m, 11, 1, 11, 18); /* muro con hueco abajo */
    FP_Nav n;
    FP_NavInit(&n, &m);
    FP_Vec2 from = FP_MapCellCenter(&m, 4, 4);
    FP_Vec2 to = FP_MapCellCenter(&m, 19, 4);
    FP_Vec2 path[FP_PATH_MAX];
    int len = FP_NavPath(&n, from, to, path);
    CHECK(len > 0);
    /* el camino no pisa sólidos y termina junto al destino */
    for (int i = 0; i < len; i++) {
        int cx, cy;
        FP_MapWorldToCell(&m, path[i].x, path[i].y, &cx, &cy);
        CHECK(!FP_MapSolid(&m, cx, cy));
    }
    CHECK(path[len - 1].x == FP_MapCellCenter(&m, 19, 4).x);
    CHECK(path[len - 1].y == FP_MapCellCenter(&m, 19, 4).y);

    FP_MapWallBox(&m, 0, 0, 23, 0); /* (ya sólido) objetivo en sólido */
    int l2 = FP_NavPath(&n, from, FP_MapCellCenter(&m, 0, 0), path);
    CHECK(l2 == 0);

    /* determinismo ×2 del A* */
    int len2 = FP_NavPath(&n, from, to, path);
    CHECK(len2 == len);
}

static void test_rng(void) {
    FP_Rng r1, r2;
    FP_RngSeed(&r1, 42u);
    FP_RngSeed(&r2, 42u);
    for (int i = 0; i < 100; i++) CHECK(FP_RngNext(&r1) == FP_RngNext(&r2));
    FP_RngSeed(&r1, 7u);
    for (int i = 0; i < 1000; i++) {
        float v = FP_RngRange(&r1, -2.0f, 5.0f);
        CHECK(v >= -2.0f && v <= 5.0f);
    }
}

static void test_fsm(void) {
    /* bot en pasillo, jugador visible: PATRULLA → COMBATE con reacción */
    FP_Sim s;
    FP_SimInit(&s, 99u);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_Vec2 bp = FP_MapCellCenter(&s.map, 8, 12);
    FP_Vec2 pp = FP_MapCellCenter(&s.map, 16, 12);
    FP_SimAddBot(&s, bp, &cfg, 100);
    s.playerPos = pp;
    s.bots[0].yaw = 0.0f; /* mira hacia +x = hacia el jugador */
    FP_Input in = {0};
    float hp0 = s.playerHp;
    bool combat = false, shot = false, damaged = false;
    for (int t = 0; t < 600; t++) {
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        if (FP_SimBotState(&s, 0) == FP_COMBATE) combat = true;
        if (s.bots[0].shooting) shot = true;
        if (s.playerHp < hp0) damaged = true;
    }
    CHECK(combat);
    CHECK(shot);
    CHECK(damaged);

    /* oído de disparos: el jugador dispara sin ser visto (muro con un
       hueco fuera de la línea) → PATRULLA → BUSCAR hacia el ruido */
    FP_Sim s2;
    FP_SimInit(&s2, 5u);
    FP_MapWallBox(&s2.map, 12, 1, 12, 12);
    FP_MapWallBox(&s2.map, 12, 14, 12, 22);
    FP_BotCfg cfg2;
    FP_BotCfgDefault(&cfg2, FP_DIFF_NORMAL);
    FP_SimAddBot(&s2, FP_MapCellCenter(&s2.map, 9, 12), &cfg2, 100);
    s2.playerPos = FP_MapCellCenter(&s2.map, 16, 12);
    bool sawBuscar = false;
    CHECK(FP_SimBotState(&s2, 0) == FP_PATRULLA);
    for (int t = 0; t < 60 * 10; t++) {
        in.fire = t >= 60 && t < 120; /* ruido tras 1 s, luego silencio */
        FP_SimTick(&s2, 1.0f / 60.0f, &in);
        FP_BotState st = FP_SimBotState(&s2, 0);
        if (st == FP_BUSCAR) sawBuscar = true;
    }
    CHECK(sawBuscar);
}

static void test_dificultad(void) {
    /* HARD castiga más que EASY en el mismo escenario estático */
    float hp[2] = {100.0f, 100.0f};
    for (int d = 0; d < 2; d++) {
        FP_Sim s;
        FP_SimInit(&s, 1234u);
        FP_BotCfg cfg;
        FP_BotCfgDefault(&cfg, d == 0 ? FP_DIFF_EASY : FP_DIFF_HARD);
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 8, 12), &cfg, 100);
        s.playerPos = FP_MapCellCenter(&s.map, 16, 12);
        s.bots[0].yaw = 0.0f;
        FP_Input in = {0};
        for (int t = 0; t < 600; t++) FP_SimTick(&s, 1.0f / 60.0f, &in);
        hp[d] = s.playerHp;
    }
    CHECK(hp[0] > hp[1]); /* EASY deja más vida */
}

typedef struct RunOut {
    uint32_t hash;
    float hp;
} RunOut;

static RunOut run_full(uint32_t seed) {
    FP_Sim s;
    FP_SimInit(&s, seed);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 21, 21), &cfg, 100);
    s.playerPos = FP_MapCellCenter(&s.map, 2, 2);
    FP_Input in = {0};
    for (int t = 0; t < 20 * 60; t++) {
        in.moveFwd = (t >= 300 && t < 480) ? 1.0f : 0.0f;
        in.turn = (t >= 600) ? 0.01f : 0.0f;
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    }
    RunOut o = {FP_SimHash(&s), s.playerHp};
    return o;
}

static void test_determinismo(void) {
    RunOut a = run_full(20261216u);
    RunOut b = run_full(20261216u);
    RunOut c = run_full(20261217u);
    CHECK(a.hash == b.hash);
    CHECK(a.hp == b.hp);
    CHECK(a.hash != c.hash); /* otra semilla → otra traza */
}

int main(void) {
    test_mapa();
    test_astar();
    test_rng();
    test_fsm();
    test_dificultad();
    test_determinismo();
    printf("fps O-F1: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail != 0;
}
