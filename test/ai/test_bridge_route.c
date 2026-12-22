/* test_bridge_route.c — oracle puente: Representacion 3D (7) + Procedural (9)
 * -> IA (11). Solo API pública: los agentes patrullan la ruta Catmull-Rom
 * de un mazo procedural y se ven entre sí sobre el terreno. */
#define _POSIX_C_SOURCE 199309L
#include "../../modules/ai/src/rl_ai.h"
#include "../../modules/procedural/src/rlpg.h"
#include "../../modules/repr3d/src/rlr3.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>

#define NPT 256

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-52s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-52s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

static float dist3(const float a[3], const float b[3]) {
    float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

static int build_route(float out[NPT * 3]) {
    RLPG_DungeonCfg dc = { 48, 48, 8, 3, 3, 6, 6, 40 };
    RLPG_Dungeon d;
    if (RLPG_DungeonGen(202u, &dc, &d) <= 0) return -1;
    float field[64 * 64];
    RLPG_Fbm2Field(202u, 0.0f, 0.0f, 0.09f, 4, 0.5f, field, 64, 64);
    float wp[RLPG_MAX_ROOMS * 3];
    for (int i = 0; i < d.roomCount; i++) {
        int cx = d.rooms[i].x + d.rooms[i].w / 2;
        int cy = d.rooms[i].y + d.rooms[i].h / 2;
        if (cx > 63) cx = 63;
        if (cy > 63) cy = 63;
        wp[i * 3 + 0] = (float)cx;
        wp[i * 3 + 1] = field[cy * 64 + cx] * 8.0f + 1.5f;
        wp[i * 3 + 2] = (float)cy;
    }
    RLR3_Init(9u);
    int route = RLR3_AddRoute(wp, d.roomCount, NPT);
    if (route < 0) { RLR3_Shutdown(); return -1; }
    int n = 0;
    const float *rp = RLR3_RoutePts(route, &n);
    if (!rp || n != NPT) { RLR3_Shutdown(); return -1; }
    memcpy(out, rp, sizeof(float) * NPT * 3);
    RLR3_Shutdown();
    return route;
}

static void patrol_setup(const float rt[NPT * 3], int *a, int *b) {
    RL_AI_AgentCfg c;
    memset(&c, 0, sizeof c);
    memcpy(c.pos, &rt[0], sizeof(float) * 3);
    c.maxSpeed = 8.0f;
    c.turnRate = 6.0f;
    c.arriveRadius = 0.5f;
    c.seeRange = 30.0f;
    c.seeFovDeg = 180.0f;
    c.panicRange = 4.0f;
    c.wanderAmp = 0.0f;
    c.wanderFreq = 1.0f;
    c.seekEnabled = true;
    c.fleeEnabled = true;
    c.wanderEnabled = false;
    c.plane = RL_AI_PLANE_3D;
    *a = RL_AI_AddAgent(&c);
    memcpy(c.pos, &rt[3 * 40], sizeof(float) * 3);
    *b = RL_AI_AddAgent(&c);
}

int main(void) {
    printf("== Puente Ruta 3D (procedural+repr3d) -> IA ==\n");

    float rt[NPT * 3];
    CHECK(build_route(rt) >= 0, "ruta procedural construida", "");

    RL_AI_Init(1u);
    int a, b;
    patrol_setup(rt, &a, &b);
    CHECK(a >= 0 && b >= 0, "agentes spawneados en la ruta", "a=%d b=%d",
          a, b);

    /* patrulla: el agente A persigue los waypoints en orden */
    int reached = 0;
    int wpIdx = 4;
    RL_AI_SetTarget(a, &rt[wpIdx * 3]);
    for (int i = 0; i < 60 * 20 && wpIdx < NPT; i++) {
        RL_AI_Tick(1.0f / 60.0f);
        if (dist3(RL_AI_GetPos(a), &rt[wpIdx * 3]) < 1.0f) {
            reached++;
            wpIdx += 16;
            if (wpIdx < NPT) RL_AI_SetTarget(a, &rt[wpIdx * 3]);
        }
    }
    CHECK(reached >= 8, "el agente patrulla los waypoints de la ruta",
          "%d alcanzados", reached);
    CHECK(strcmp(RL_AI_StateName(a), "SEEK") == 0 ||
          strcmp(RL_AI_StateName(a), "IDLE") == 0,
          "estado coherente al final de la patrulla", "%s",
          RL_AI_StateName(a));

    float pa[3];
    memcpy(pa, RL_AI_GetPos(a), sizeof pa);
    RL_AI_Shutdown();

    /* percepción: B está a la vista si cae en rango (corrida aparte) */
    RL_AI_Init(1u);
    int ap, bp;
    patrol_setup(rt, &ap, &bp);
    RL_AI_SetTarget(ap, &rt[3 * 40]);
    int saw = 0;
    for (int i = 0; i < 60 * 30; i++) {
        RL_AI_Tick(1.0f / 60.0f);
        if (RL_AI_CanSee(ap, RL_AI_GetPos(bp), 30.0f, 180.0f)) saw = 1;
        if (RL_AI_GetState(ap) == RL_AI_FLEE) break;
    }
    CHECK(saw || RL_AI_GetState(ap) == RL_AI_FLEE,
          "percepción sobre la ruta: lo ve o huye de él", "");

    /* determinismo bit a bit de la patrulla completa */
    RL_AI_Shutdown();

    RL_AI_Init(1u);
    int a2, b2;
    patrol_setup(rt, &a2, &b2);
    wpIdx = 4;
    RL_AI_SetTarget(a2, &rt[wpIdx * 3]);
    for (int i = 0; i < 60 * 20 && wpIdx < NPT; i++) {
        RL_AI_Tick(1.0f / 60.0f);
        if (dist3(RL_AI_GetPos(a2), &rt[wpIdx * 3]) < 1.0f) {
            wpIdx += 16;
            if (wpIdx < NPT) RL_AI_SetTarget(a2, &rt[wpIdx * 3]);
        }
    }
    CHECK(a2 == a && memcmp(pa, RL_AI_GetPos(a2), sizeof pa) == 0,
          "determinismo bit a bit de la patrulla", "");

    /* presupuesto: 64 agentes sobre la ruta, tick < 0.05 ms */
    RL_AI_Shutdown();
    RL_AI_Init(2u);
    RL_AI_AgentCfg c;
    memset(&c, 0, sizeof c);
    memcpy(c.pos, &rt[0], sizeof(float) * 3);
    c.maxSpeed = 5.0f;
    c.turnRate = 4.0f;
    c.arriveRadius = 0.5f;
    c.seeRange = 20.0f;
    c.seeFovDeg = 180.0f;
    c.panicRange = 3.0f;
    c.plane = RL_AI_PLANE_3D;
    c.seekEnabled = true;
    for (int i = 0; i < 64; i++) {
        c.pos[0] = rt[(i * 3 % NPT) * 3];
        c.pos[2] = rt[(i * 3 % NPT) * 3 + 2];
        RL_AI_AddAgent(&c);
    }
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int i = 0; i < 1000; i++) RL_AI_Tick(1.0f / 60.0f);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double ms = (t1.tv_sec - t0.tv_sec) * 1000.0 +
                (t1.tv_nsec - t0.tv_nsec) / 1e6;
    CHECK(ms / 1000.0 < 0.05, "presupuesto: 64 agentes < 0.05 ms/tick",
          "%.5f ms", ms / 1000.0);
    RL_AI_Shutdown();

    printf("== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
