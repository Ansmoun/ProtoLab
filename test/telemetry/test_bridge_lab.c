/* test_bridge_lab.c — oracle puente: TODO el laboratorio -> Telemetria (14).
 * Solo API pública: un frame multi-módulo (mazo + campo + ruta + camara +
 * agentes + particulas + audio + textures + deformacion + postfx) medido
 * canal a canal por RLT, con presupuestos y gauges verificados.
 * v2 (2026-12-15): los 9 modulos consumidores de ALFA componen el MISMO
 * frame; Telemetria (14) es el decimo modulo y solo mide. */
#include "../../modules/telemetry/src/rlt.h"
#include "../../modules/procedural/src/rlpg.h"
#include "../../modules/repr3d/src/rlr3.h"
#include "../../modules/camera/src/rlc.h"
#include "../../modules/ai/src/rl_ai.h"
#include "../../modules/particles/src/rlpt.h"
#include "../../modules/audio/src/rla.h"
#include "../../modules/textures/src/rl_tex.h"
#include "../../modules/deform/src/rldf.h"
#include "../../modules/postfx/src/rlp.h"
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
    RLT_Budget("rl_ai_tick", 0.05);
    RLT_Budget("rlpt_tick", 0.5);
    RLT_Budget("rla_tick", 0.02);
    RLT_Budget("rl_tex_anim", 0.5);
    RLT_Budget("rldf_tick", 0.5);
    RLT_Budget("rlp_tick", 0.5);

    RLPG_DungeonCfg dc = { 48, 48, 8, 3, 3, 6, 6, 40 };
    RLPG_Dungeon d;
    RL_AI_Init(1u);
    RLPT_Init(1u);
    RLA_Init(16);
    RLA_SetListener(24, 0, 24, RLA_DIM_3D);
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR_CLAMPED, 0.0f);

    float rt[NPT * 3];
    int route = -1;
    int dmesh = -1;
    int animMidURec[2] = { -1, -1 };
    float dispAfterImpact = -1.0f, dispFinal = -1.0f;
    int   fxMid = -1, fxFull = -1;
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
            RL_AI_AgentCfg ac;
            memset(&ac, 0, sizeof ac);
            memcpy(ac.pos, &rt[0], sizeof(float) * 3);
            ac.maxSpeed = 6.0f;
            ac.turnRate = 5.0f;
            ac.arriveRadius = 0.5f;
            ac.seeRange = 25.0f;
            ac.seeFovDeg = 180.0f;
            ac.plane = RL_AI_PLANE_3D;
            ac.seekEnabled = true;
            for (int i = 0; i < 8; i++) {
                ac.pos[0] = rt[(i * 5 % NPT) * 3];
                ac.pos[2] = rt[(i * 5 % NPT) * 3 + 2];
                int ag = RL_AI_AddAgent(&ac);
                RL_AI_SetTarget(ag, &rt[(NPT - 1) * 3]);
            }
            RLPT_Emitter em;
            memset(&em, 0, sizeof em);
            em.pos[0] = 24; em.pos[1] = 4; em.pos[2] = 24;
            em.dir[1] = 1; em.rate = 90; em.life0 = 0.4f; em.life1 = 0.9f;
            RLPT_AddEmitter(&em);

            /* Texturas (5): textura procedural -> decal animado + atlas */
            RL_TEX_Init(7u);
            uint8_t px[16 * 16 * 4];
            for (int y = 0; y < 16; y++)
                for (int x = 0; x < 16; x++) {
                    int o = (y * 16 + x) * 4;
                    px[o + 0] = (uint8_t)((x * 17) & 255);
                    px[o + 1] = (uint8_t)((y * 23) & 255);
                    px[o + 2] = (uint8_t)(((x ^ y) * 11) & 255);
                    px[o + 3] = 255;
                }
            int tex = RL_TEX_AddTexture(px, 16, 16);
            RL_TEX_Decal dec;
            memset(&dec, 0, sizeof dec);
            dec.texId = tex; dec.u = 0.2f; dec.v = 0.5f;
            dec.w = 0.1f; dec.h = 0.1f; dec.layer = 1;
            dec.blend = RL_TEX_BLEND_ALPHA; dec.visible = true;
            int dcid = RL_TEX_AddDecal(&dec);
            RL_TEX_Anim an;
            memset(&an, 0, sizeof an);
            an.decalId = dcid; an.a = dec;
            an.b = dec; an.b.u = 0.8f;
            an.duration = 2.0f; an.ease = RL_TEX_EASE_LINEAR;
            an.playing = true;
            RL_TEX_AddAnim(&an);
            RL_TEX_AtlasBuild();

            /* Deformacion (19): chapa de goma que recibe un impacto */
            RLDF_Init(7u);
            float verts[8 * 8 * 3];
            for (int z = 0; z < 8; z++)
                for (int x = 0; x < 8; x++) {
                    int o = (z * 8 + x) * 3;
                    verts[o + 0] = (float)x;
                    verts[o + 1] = 0.0f;
                    verts[o + 2] = (float)z;
                }
            RLDF_Material mat = RLDF_Rubber();
            dmesh = RLDF_AddMesh(verts, 8 * 8, &mat);
            RLDF_SetQuality(2);

            /* Post-proceso (18): 5 efectos declarados (pesos por defecto
             * 0.02+0.02+0.03+0.01+0.01 = 0.09); presupuesto 0.06 sacrifica
             * los LOW -> 3 activos */
            RLP_Init();
            RLP_Add(RLP_PALETTE, 0.8f, RLP_PRI_LOW);
            RLP_Add(RLP_QUANTIZE, 0.8f, RLP_PRI_HIGH);
            RLP_Add(RLP_DITHER, 0.5f, RLP_PRI_HIGH);
            RLP_Add(RLP_SCANLINE, 0.6f, RLP_PRI_MID);
            RLP_Add(RLP_VIGNETTE, 0.4f, RLP_PRI_LOW);
            RLP_SetBudget(0.06f);
        }

        int id = RLT_Begin("rlc_tick");
        RLC_MoveShot(RLC_ActiveShot(), rt[(frame % NPT) * 3],
                     rt[(frame % NPT) * 3 + 1], rt[(frame % NPT) * 3 + 2]);
        RLC_Tick(1.0f / 60.0f);
        if (id >= 0) RLT_End();

        id = RLT_Begin("rl_ai_tick");
        RL_AI_SetTarget(0, &rt[((frame + 8) % NPT) * 3]);
        RL_AI_Tick(1.0f / 60.0f);
        if (id >= 0) RLT_End();

        id = RLT_Begin("rlpt_tick");
        RLPT_Tick(1.0f / 60.0f);
        RLT_Gauge("vivas", RLPT_ParticleCount());
        if (id >= 0) RLT_End();

        id = RLT_Begin("rla_tick");
        RLA_Tick(1.0f / 60.0f);
        if (id >= 0) RLT_End();

        id = RLT_Begin("rl_tex_anim");
        RL_TEX_AnimTick(1.0f / 60.0f);
        const RL_TEX_Decal *dd = RL_TEX_GetDecal(0);
        if (dd) RLT_Gauge("decal_u", dd->u);
        if (dd && frame == 10) animMidURec[0] = (int)(dd->u * 10000.0f);
        if (dd && frame == 20) animMidURec[1] = (int)(dd->u * 10000.0f);
        if (id >= 0) RLT_End();

        id = RLT_Begin("rldf_tick");
        if (frame == 5 && dmesh >= 0) {
            float p[3] = { 3.5f, 0.0f, 3.5f };
            float dir[3] = { 0.0f, -1.0f, 0.0f };
            RLDF_Impact(dmesh, p, dir, 2.0f, 2.0f);
        }
        RLDF_Tick(1.0f / 60.0f);
        if (dmesh >= 0) {
            float disp = RLDF_MaxDisplacement(dmesh);
            RLT_Gauge("abolladura", disp);
            if (frame == 6)  dispAfterImpact = disp;
            if (frame == 29) dispFinal = disp;
        }
        if (id >= 0) RLT_End();

        id = RLT_Begin("rlp_tick");
        if (frame == 20) RLP_SetBudget(0.0f);   /* sin presupuesto: todos */
        RLP_Tick();
        RLT_Gauge("fx_activos", RLP_ActiveN());
        if (frame == 10) fxMid = RLP_ActiveN();
        if (frame == 29) fxFull = RLP_ActiveN();
        if (id >= 0) RLT_End();

        RLT_FrameEnd();
    }

    CHECK(route >= 0, "frame multi-módulo construido", "ruta=%d", route);

    CHECK(RLT_N() >= 7, "un canal por subsistema del laboratorio",
          "%d canales", RLT_N());
    CHECK(RLT_Find("rlpg_dungeon") >= 0 && RLT_Find("rl_ai_tick") >= 0 &&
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

    int ai = RLT_Find("rl_ai_tick");
    if (RLT_Get(ai, &ch)) {
        CHECK(ch.totalCount == 30,
              "rl_ai_tick medido en cada frame", "%d muestras",
              (int)ch.totalCount);
        CHECK(ch.ms <= 0.05, "rl_ai_tick dentro de su presupuesto",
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

    /* --- v2: textures, deformacion y postfx en el MISMO frame --- */
    CHECK(RLT_Find("rl_tex_anim") >= 0 && RLT_Find("rldf_tick") >= 0 &&
          RLT_Find("rlp_tick") >= 0,
          "canales de textures, deform y postfx presentes", "");
    CHECK(RLT_N() >= 10, "un canal por cada subsistema (10 módulos)",
          "%d canales", RLT_N());

    CHECK(RL_TEX_TextureCount() == 1 && RL_TEX_DecalCount() == 1 &&
          RL_TEX_AnimCount() == 1,
          "textures: 1 textura, 1 decal, 1 canal vivo", "");
    CHECK(animMidURec[0] >= 0 && animMidURec[1] >= 0 &&
          animMidURec[0] != animMidURec[1],
          "textures: la animacion MUEVE el decal (u frame10 != u frame20)",
          "%d vs %d", animMidURec[0], animMidURec[1]);
    float u0 = -1, v0 = -1, u1 = -1, v1 = -1;
    CHECK(RL_TEX_AtlasRegion(0, &u0, &v0, &u1, &v1) == 0 &&
          u0 >= 0 && v0 >= 0 && u1 <= 1 && v1 <= 1 && u1 > u0 && v1 > v0,
          "textures: atlas construido, region UV valida",
          "[%.3f %.3f]-[%.3f %.3f]", u0, v0, u1, v1);

    CHECK(dispAfterImpact > 0.0f,
          "deform: el impacto hunde vertices", "%.4f", dispAfterImpact);
    CHECK(dispFinal < dispAfterImpact,
          "deform: la goma RECUPERA (goma vuelve, plastilina no)",
          "%.4f -> %.4f", dispAfterImpact, dispFinal);

    CHECK(fxMid == 3,
          "postfx: presupuesto 0.06 deja 3 de 5 efectos activos",
          "%d activos", fxMid);
    CHECK(fxFull == 5,
          "postfx: presupuesto 0 corre TODA la cadena", "%d activos", fxFull);
    int orderOk = 1, lastType = -1;
    for (int i = 0; i < RLP_N(); i++) {
        RLP_Eff ef;
        if (!RLP_Get(i, &ef)) { orderOk = 0; break; }
        if (ef.type < lastType) { orderOk = 0; break; }
        lastType = ef.type;
    }
    CHECK(orderOk, "postfx: orden canonico intacto en lectura", "");

    RLT_Shutdown();
    RL_AI_Shutdown();
    RLPT_Shutdown();
    RLA_Shutdown();
    RL_TEX_Shutdown();
    RLDF_Shutdown();
    RLP_Shutdown();

    printf("== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
