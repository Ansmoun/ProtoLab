/* test_bridge_lab.c — oraculo puente: TODO el laboratorio -> Telemetria (14).
 * Solo API pública: un frame multi-módulo (mazo + campo + ruta + camara +
 * agentes + particulas + audio) medido canal a canal por RLT, con
 * presupuestos y gauges verificados. */
#include "../src/rlt.h"
#include "../../procedural/src/rlpg.h"
#include "../../representa3d/src/rlr3.h"
#include "../../camera/src/rlc.h"
#include "../../ia/src/rlia.h"
#include "../../particles/src/rlpt.h"
#include "../../audio/src/rla.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

#define NPT 128

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-52s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-52s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

int main(void) {
    printf("== Puente Laboratorio completo -> Telemetria ==\n");

    RLT_Init(16.7);
    RLT_Budget("rlpg_dungeon", 1.0);
    RLT_Budget("rlpg_fbm", 1.0);
    RLT_Budget("rlr3_route", 1.0);
    RLT_Budget("rlc_tick", 0.5);
    RLT_Budget("rlia_tick", 0.05);
    RLT_Budget("rlpt_tick", 0.5);
    RLT_Budget("rla_tick", 0.02);

    RLPG_DungeonCfg dc = { 48, 48, 8, 3, 3, 6, 6, 40 };
    RLPG_Dungeon d;
    RLIA_Init(1u);
    RLPT_Init(1u);
    RLA_Init(16);
    RLA_SetListener(24, 0, 24, RLA_DIM_3D);
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR_CLAMPED, 0.0f);

    float rt[NPT * 3];
    int route = -1;
    for (int frame = 0; frame < 30; frame++) {
        RLT_FrameBegin();

        if (frame == 0) {
            int id = RLT_Begin("rlpg_dungeon");
            RLPG_DungeonGen(707u, &dc, &d);
            RLT_Gauge("salas", d.roomCount);
            if (id >= 0) RLT_End();

            id = RLT_Begin("rlpg_fbm");
            float f[64 * 64];
            RLPG_Fbm2Field(707u, 0, 0, 0.09f, 4, 0.5f, f, 64, 64);
            RLT_Count("celdas", 64 * 64);
            if (id >= 0) RLT_End();

            id = RLT_Begin("rlr3_route");
            float wp[RLPG_MAX_ROOMS * 3];
            for (int i = 0; i < d.roomCount; i++) {
                int cx = d.rooms[i].x + d.rooms[i].w / 2;
                int cy = d.rooms[i].y + d.rooms[i].h / 2;
                if (cx > 63) cx = 63;
                if (cy > 63) cy = 63;
                wp[i * 3 + 0] = (float)cx;
                wp[i * 3 + 1] = 2.0f;
                wp[i * 3 + 2] = (float)cy;
            }
            RLR3_Init(4u);
            route = RLR3_AddRoute(wp, d.roomCount, NPT);
            int rn = 0;
            const float *rp = RLR3_RoutePts(route, &rn);
            if (rp) memcpy(rt, rp, sizeof(float) * NPT * 3);
            RLR3_Shutdown();
            if (id >= 0) RLT_End();

            RLC_Init();
            int shot = RLC_AddShot3D("vuelo", &rt[0], &rt[3 * 8], 60.0f);
            RLC_Go(shot, 0.0f);
            RLIA_AgentCfg ac;
            memset(&ac, 0, sizeof ac);
            memcpy(ac.pos, &rt[0], sizeof(float) * 3);
            ac.maxSpeed = 6.0f;
            ac.turnRate = 5.0f;
            ac.arriveRadius = 0.5f;
            ac.seeRange = 25.0f;
            ac.seeFovDeg = 180.0f;
            ac.plane = RLIA_PLANE_3D;
            ac.seekEnabled = true;
            for (int i = 0; i < 8; i++) {
                ac.pos[0] = rt[(i * 5 % NPT) * 3];
                ac.pos[2] = rt[(i * 5 % NPT) * 3 + 2];
                int ag = RLIA_AddAgent(&ac);
                RLIA_SetTarget(ag, &rt[(NPT - 1) * 3]);
            }
            RLPT_Emitter em;
            memset(&em, 0, sizeof em);
            em.pos[0] = 24; em.pos[1] = 4; em.pos[2] = 24;
            em.dir[1] = 1; em.rate = 90; em.life0 = 0.4f; em.life1 = 0.9f;
            RLPT_AddEmitter(&em);
        }

        int id = RLT_Begin("rlc_tick");
        RLC_MoveShot(RLC_ActiveShot(), rt[(frame % NPT) * 3],
                     rt[(frame % NPT) * 3 + 1], rt[(frame % NPT) * 3 + 2]);
        RLC_Tick(1.0f / 60.0f);
        if (id >= 0) RLT_End();

        id = RLT_Begin("rlia_tick");
        RLIA_SetTarget(0, &rt[((frame + 8) % NPT) * 3]);
        RLIA_Tick(1.0f / 60.0f);
        if (id >= 0) RLT_End();

        id = RLT_Begin("rlpt_tick");
        RLPT_Tick(1.0f / 60.0f);
        RLT_Gauge("vivas", RLPT_ParticleCount());
        if (id >= 0) RLT_End();

        id = RLT_Begin("rla_tick");
        RLA_Tick(1.0f / 60.0f);
        if (id >= 0) RLT_End();

        RLT_FrameEnd();
    }

    CHECK(route >= 0, "frame multi-módulo construido", "ruta=%d", route);

    CHECK(RLT_N() >= 7, "un canal por subsistema del laboratorio",
          "%d canales", RLT_N());
    CHECK(RLT_Find("rlpg_dungeon") >= 0 && RLT_Find("rlia_tick") >= 0 &&
          RLT_Find("rla_tick") >= 0,
          "scopes del mazo, la IA y el audio presentes", "");

    RLT_Info ch;
    int ok = 1;
    for (int i = 0; i < RLT_N(); i++) {
        if (!RLT_Get(i, &ch)) { ok = 0; break; }
        if (ch.type < 0 || ch.type > 2) { ok = 0; break; }
        if (ch.ms < 0 || ch.count < 0) { ok = 0; break; }
    }
    CHECK(ok, "RLT_Get devuelve canales consistentes", "");

    int ia = RLT_Find("rlia_tick");
    if (RLT_Get(ia, &ch)) {
        CHECK(ch.totalCount == 30,
              "rlia_tick medido en cada frame", "%d muestras",
              (int)ch.totalCount);
        CHECK(ch.ms <= 0.05, "rlia_tick dentro de su presupuesto",
              "%.5f ms", ch.ms);
        CHECK(ch.over == 0, "sin over-budget en IA", "");
    }

    int dch = RLT_Find("rlpg_dungeon");
    if (RLT_Get(dch, &ch)) {
        CHECK(ch.totalCount == 1, "rlpg_dungeon generado UNA vez", "%d",
              (int)ch.totalCount);
        CHECK(ch.avgMs > 0, "coste del mazo medido", "%.4f ms", ch.avgMs);
    }

    int gch = RLT_Find("vivas");
    if (RLT_Get(gch, &ch)) {
        CHECK(ch.type == RLT_GAUGE_CH && ch.ms >= 0,
              "gauge 'vivas' reportado por partículas", "%.0f", ch.ms);
    }

    RLT_Shutdown();
    RLIA_Shutdown();
    RLPT_Shutdown();
    RLA_Shutdown();

    printf("== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
