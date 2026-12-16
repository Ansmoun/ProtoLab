/* test_fps.c — oráculo del prototipo FPS (unidad O-F1). Sin ventana.
 *
 * Cubre: mapa (borde sólido, LOS casos sí/no), A* (camino evita
 * sólidos, inalcanzable=0, determinismo ×2), rng determinista, FSM
 * (PATRULLA→COMBATE al ver; COMBATE→BUSCAR al perder memoria;
 * reacción antes del primer disparo), daño por dificultad
 * (EASY < NORMAL < HARD en ticks con daño), y determinismo global ×2
 * del sim completo con hash FNV-1a. */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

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
    FP_SimAddBot(&s, bp, &cfg, 100, 1);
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
    FP_SimAddBot(&s2, FP_MapCellCenter(&s2.map, 9, 12), &cfg2, 100, 1);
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
    /* HARD castiga más que EASY: daño total (muertes×100 + vida perdida) */
    float dmg[2] = {0.0f, 0.0f};
    for (int d = 0; d < 2; d++) {
        FP_Sim s;
        FP_SimInit(&s, 1234u);
        FP_BotCfg cfg;
        FP_BotCfgDefault(&cfg, d == 0 ? FP_DIFF_EASY : FP_DIFF_HARD);
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 8, 12), &cfg, 100, 1);
        s.playerPos = FP_MapCellCenter(&s.map, 16, 12);
        s.bots[0].yaw = 0.0f;
        FP_Input in = {0};
        for (int t = 0; t < 600; t++) FP_SimTick(&s, 1.0f / 60.0f, &in);
        dmg[d] = (float)s.playerDeaths * 100.0f + (FP_PLAYER_HP - s.playerHp);
    }
    CHECK(dmg[0] < dmg[1]); /* EASY hace menos daño total */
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
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 21, 21), &cfg, 100, 1);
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

static void test_dm(void) {
    /* DM a 3 bajas: dos bots se ven y pelean; la partida debe terminar */
    FP_Sim s;
    FP_SimSetup(&s, 777u, FP_MODE_DM, 3);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 12), &cfg, 100, 1);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 20, 12), &cfg, 100, 2);
    s.bots[0].yaw = 0.0f;
    s.bots[1].yaw = 3.14159265f;
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
    FP_Input in = {0};
    for (int t = 0; t < 60 * 120 && !s.matchDone; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.matchDone);
    int totalKills = s.playerScore;
    for (int b = 0; b < s.nBots; b++) totalKills += s.bots[b].score;
    CHECK(totalKills >= 3);
    CHECK(s.winner >= 1 && s.winner <= 2);
}

static void test_tdm(void) {
    /* TDM: equipo del jugador (1 bot) vs 2 rivales; el marcador por
       equipo se lleva la suma de bajas del equipo */
    FP_Sim s;
    FP_SimSetup(&s, 4242u, FP_MODE_TDM, 5);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 12), &cfg, 100, 0);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 20, 12), &cfg, 100, 1);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 20, 16), &cfg, 100, 1);
    s.bots[0].yaw = 3.14159265f; /* el aliado mira a los rivales */
    s.bots[1].yaw = 0.0f;
    s.bots[2].yaw = 0.0f;
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
    FP_Input in = {0};
    for (int t = 0; t < 60 * 180 && !s.matchDone; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.teamScore[0] + s.teamScore[1] >= 5);
    CHECK(s.matchDone);
    CHECK(s.winner == 0 || s.winner == 1);
    /* coherencia del marcador por equipo: suma de bajas de sus miembros */
    int bajasT0 = s.playerScore, bajasT1 = 0;
    for (int b = 0; b < s.nBots; b++) {
        if (s.bots[b].team == 1) bajasT1 += s.bots[b].score;
        else bajasT0 += s.bots[b].score;
    }
    CHECK(s.teamScore[1] == bajasT1);
    CHECK(s.teamScore[0] == bajasT0);
}

static void test_respawn(void) {
    FP_Sim s;
    FP_SimSetup(&s, 31u, FP_MODE_DM, 0);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    int idx = FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 12, 12), &cfg, 100, 1);
    CHECK(idx == 0);
    CHECK(FP_SimBotAlive(&s, 0));
    /* forzar muerte y comprobar respawn */
    s.bots[0].alive = false;
    s.bots[0].respawnLeft = 0.1f;
    FP_Input in = {0};
    FP_SimTick(&s, 1.0f / 60.0f, &in); /* 0.1 s > dt: aún muerto */
    CHECK(!FP_SimBotAlive(&s, 0));
    for (int t = 0; t < 30; t++) FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(FP_SimBotAlive(&s, 0));
    CHECK(s.bots[0].hp == 100);
}

static void test_proteccion_spawn(void) {
    /* protección de spawn: 1 s sin recibir daño; se cancela al disparar */
    FP_Sim s;
    FP_SimSetup(&s, 557u, FP_MODE_DM, 0);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 12, 12), &cfg, 100, 1);
    s.bots[0].hp = 10;
    s.bots[0].yaw = 3.14159265f;
    s.playerPos = FP_MapCellCenter(&s.map, 10, 12);
    s.playerYaw = 0.0f;
    s.gun.hitAngleDeg = 25.0f;
    CHECK(s.bots[0].protLeft > 0.9f);
    /* con disparo sostenido: mientras protege no baja hp; al expirar cae */
    FP_Input in = {0};
    in.fire = true;
    float hp0 = s.playerHp;
    for (int t = 0; t < 60 && s.bots[0].hp == 10; t++) {
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        CHECK(s.bots[0].protLeft >= -0.001f);
    }
    CHECK(s.bots[0].protLeft <= 0.0f); /* expiró por tiempo */
    CHECK(s.playerHp < hp0 || s.bots[0].hp < 10);
    /* el jugador también protege tras reaparecer */
    s.playerAlive = false;
    s.playerRespawnLeft = 0.1f;
    in.fire = false;
    FP_SimTick(&s, 1.0f / 60.0f, &in);
    for (int t = 0; t < 30 && !s.playerAlive; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.playerAlive);
    CHECK(s.playerProt > 0.9f);
    /* disparar cancela la protección del jugador (cuando sale el tiro) */
    in.fire = true;
    for (int t = 0; t < 20 && s.playerProt > 0.0f; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.playerProt <= 0.0f);
}

static void test_arms(void) {
    /* escalera: una baja sube un escalón */
    FP_Sim s;
    FP_SimSetup(&s, 555u, FP_MODE_ARMS, 0);
    CHECK(s.ladderN == 5);
    CHECK(s.playerTier == 0);
    FP_Input in = {0};
    /* cono ancho para que el test no dependa del strafe del bot */
    s.ladder[0].hitAngleDeg = 25.0f;
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 12, 12), &cfg, 100, 1);
    /* baja 1: bot delante del jugador, con 10 hp */
    s.playerPos = FP_MapCellCenter(&s.map, 10, 12);
    s.playerYaw = 0.0f;
    s.bots[0].hp = 10;
    s.bots[0].protLeft = 0.0f; /* escenario controlado: sin protección */
    s.bots[0].yaw = 3.14159265f; /* mira al jugador, dispara también */
    for (int t = 0; t < 60 * 8 && s.playerTier == 0; t++) {
        in.fire = true;
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    }
    CHECK(s.playerTier == 1);
    /* arma del jugador ahora es la escalera 1 (smg) */
    CHECK(s.ladder[s.playerTier].fireSec < 0.2f);
}

static void test_arms_win(void) {
    /* jugador en el último escalón: su siguiente baja gana la partida */
    FP_Sim s;
    FP_SimSetup(&s, 556u, FP_MODE_ARMS, 0);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 12, 12), &cfg, 100, 1);
    s.playerTier = s.ladderN - 1;
    s.ladder[s.ladderN - 1].hitAngleDeg = 25.0f;
    s.playerPos = FP_MapCellCenter(&s.map, 10, 12);
    s.playerYaw = 0.0f;
    s.bots[0].hp = 10;
    s.bots[0].protLeft = 0.0f; /* escenario controlado: sin protección */
    s.bots[0].yaw = 3.14159265f;
    FP_Input in = {0};
    for (int t = 0; t < 60 * 8 && !s.matchDone; t++) {
        in.fire = true;
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    }
    CHECK(s.matchDone);
    CHECK(s.winner == 0);
}

static void test_demo_bomba(void) {
    /* plantar → explota → ronda para el atacante; a rondas, el match */
    FP_Sim s;
    FP_SimSetup(&s, 888u, FP_MODE_DEMO, 2);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 6, 6), &cfg, 100, 1);
    s.playerPos = s.bombPos; /* atacante en el sitio */
    s.playerYaw = 3.14159265f;
    s.bots[0].alive = 0;     /* sin defensores vivos: nada contesta */
    s.bots[0].respawnLeft = 1e9f;
    FP_Input in = {0};
    for (int t = 0; t < 60 * 400 && !s.matchDone; t++) {
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        if (!s.roundEnd) {
            /* scripted: el atacante vuelve al sitio y el defensor no
               reaparece → cada ronda termina con la bomba explotando */
            s.playerPos = s.bombPos;
            s.bots[0].alive = 0;
            s.bots[0].respawnLeft = 1e9f;
        }
    }
    /* ronda 1: bomba plantada y explotada (equipo 0) */
    CHECK(s.teamScore[0] >= 1);
    CHECK(s.matchDone);
    CHECK(s.winner == 0);
}

static void test_demo_defuse(void) {
    /* plantada + defensor en el sitio → desactiva → ronda del defensor */
    FP_Sim s;
    FP_SimSetup(&s, 889u, FP_MODE_DEMO, 2);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    int def = FP_SimAddBot(&s, s.bombPos, &cfg, 100, 1);
    (void)def;
    s.bombPlanted = true; /* estado de partida: ya plantada */
    s.bombTimer = 10.0f;
    s.playerAlive = false;
    s.playerRespawnLeft = 1e9f; /* sin atacantes vivos salvo la bomba */
    FP_Input in = {0};
    for (int t = 0; t < 60 * 400 && !s.matchDone; t++) {
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        if (!s.roundEnd) {
            /* scripted: la bomba está siempre plantada; el defensor en
               el sitio desactiva antes de que explote */
            s.bombPlanted = true;
        }
    }
    CHECK(s.teamScore[1] >= 1);
    CHECK(s.winner == 1);
}

static void test_mapa_dust(void) {
    /* segundo mapa por código ("dust"): A* cruza por mid, DM termina */
    FP_Sim s;
    FP_SimSetup(&s, 606u, FP_MODE_DM, 3);
    FP_SimMap(&s, 1);
    /* mid abierto: LOS de lado a lado por el pasillo central */
    CHECK(FP_MapLos(&s.map, FP_MapCellCenter(&s.map, 4, 12),
                    FP_MapCellCenter(&s.map, 19, 12)));
    /* bloqueado en diagonal por el muro central */
    CHECK(!FP_MapLos(&s.map, FP_MapCellCenter(&s.map, 4, 4),
                     FP_MapCellCenter(&s.map, 19, 4)));
    FP_Nav n;
    FP_NavInit(&n, &s.map);
    FP_Vec2 path[FP_PATH_MAX];
    int len = FP_NavPath(&n, FP_MapCellCenter(&s.map, 4, 4),
                         FP_MapCellCenter(&s.map, 19, 19), path);
    CHECK(len > 20); /* rodea por mid: camino largo */

    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 4, 12), &cfg, 100, 1);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 19, 12), &cfg, 100, 2);
    s.bots[0].yaw = 0.0f;          /* se miran por mid */
    s.bots[1].yaw = 3.14159265f;
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
    FP_Input in = {0};
    for (int t = 0; t < 60 * 300 && !s.matchDone; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.matchDone); /* el modo juega igual en el segundo mapa */
}

static void test_personalidad(void) {
    FP_BotCfg a, b2;
    FP_BotCfgPersonality(&a, FP_DIFF_NORMAL, 0);
    FP_BotCfgPersonality(&b2, FP_DIFF_NORMAL, 1);
    CHECK(a.idealRange < b2.idealRange); /* agresivo vs cauteloso */
    CHECK(a.maxSpeed > 0 && b2.maxSpeed > 0);
    /* determinista: misma variante, mismo cfg */
    FP_BotCfg a2;
    FP_BotCfgPersonality(&a2, FP_DIFF_NORMAL, 0);
    CHECK(a.idealRange == a2.idealRange && a.seeFovDeg == a2.seeFovDeg);
}

static void test_cover_dan(void) {
    /* bot herido con cobertura cerca → entra en REPOS a un sitio sin LOS */
    FP_Sim s;
    FP_SimSetup(&s, 404u, FP_MODE_DM, 0);
    FP_MapWallBox(&s.map, 12, 8, 12, 16); /* muro con cover detrás */
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 10, 12), &cfg, 100, 1);
    s.bots[0].hp = 80; /* sobrevive al primer intercambio */
    s.bots[0].yaw = 3.14159265f; /* mirando al jugador: COMBATE inmediato */
    s.playerPos = FP_MapCellCenter(&s.map, 4, 12);
    s.playerYaw = 0.0f; /* el jugador mira al bot */
    s.gun.hitAngleDeg = 30.0f;
    s.gun.dmg = 10.0f;  /* fuego suave: el bot sobrevive y busca cover */
    s.gun.fireSec = 0.5f;
    FP_Input in = {0};
    bool sawRepos = false;
    for (int t = 0; t < 60 * 6 && !sawRepos; t++) {
        in.fire = t % 10 != 0;
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        if (FP_SimBotState(&s, 0) == FP_REPOS) sawRepos = true;
    }
    CHECK(sawRepos);
}

static void test_flanqueo(void) {
    /* pierde de vista al objetivo → BUSCAR con goal lateral (no frontal) */
    FP_Sim s;
    FP_SimSetup(&s, 405u, FP_MODE_DM, 0);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 8, 12), &cfg, 100, 1);
    s.bots[0].yaw = 0.0f;
    s.playerPos = FP_MapCellCenter(&s.map, 16, 12);
    FP_Input in = {0};
    for (int t = 0; t < 120; t++) FP_SimTick(&s, 1.0f / 60.0f, &in);
    /* el muro ya no debe permitir ver al jugador desde el spawn del bot */
    CHECK(FP_SimBotState(&s, 0) == FP_COMBATE);
    /* el objetivo queda tras un muro hermético; la memoria se agota */
    FP_MapWallBox(&s.map, 14, 1, 14, 22);
    for (int t = 0; t < 60 * 6; t++) {
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        if (FP_SimBotState(&s, 0) == FP_BUSCAR) break;
    }
    CHECK(FP_SimBotState(&s, 0) == FP_BUSCAR);
    CHECK(s.bots[0].goal.x != s.bots[0].lastSeen.x
          || s.bots[0].goal.y != s.bots[0].lastSeen.y); /* flanquea */
}

static void test_mapa_oficina(void) {
    /* tercer mapa: A* entre salas por las puertas y DM completo */
    FP_Sim s;
    FP_SimSetup(&s, 707u, FP_MODE_DM, 3);
    FP_SimMap(&s, 2);
    FP_Nav n;
    FP_NavInit(&n, &s.map);
    FP_Vec2 path[FP_PATH_MAX];
    int len = FP_NavPath(&n, FP_MapCellCenter(&s.map, 4, 4),
                         FP_MapCellCenter(&s.map, 19, 19), path);
    CHECK(len > 0); /* hay ruta entre salas */
    for (int i = 0; i < len; i++) {
        int cx, cy;
        FP_MapWorldToCell(&s.map, path[i].x, path[i].y, &cx, &cy);
        CHECK(!FP_MapSolid(&s.map, cx, cy));
    }
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 14), &cfg, 100, 1);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 16), &cfg, 100, 2);
    s.bots[0].yaw = 3.14159265f;
    s.bots[1].yaw = 3.14159265f;
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
    FP_Input in = {0};
    for (int t = 0; t < 60 * 300 && !s.matchDone; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.matchDone);
}

static void test_mapa_cruce(void) {
    /* cuarto mapa ("cruce"): plaza central abierta y 4 corredores */
    FP_Sim s;
    FP_SimSetup(&s, 909u, FP_MODE_DM, 3);
    FP_SimMap(&s, 3);
    /* corredor superior abierto de lado a lado */
    CHECK(FP_MapLos(&s.map, FP_MapCellCenter(&s.map, 2, 4),
                    FP_MapCellCenter(&s.map, 21, 4)));
    /* lateral bloqueado por el muro horizontal izquierdo */
    CHECK(!FP_MapLos(&s.map, FP_MapCellCenter(&s.map, 4, 12),
                     FP_MapCellCenter(&s.map, 19, 12)));
    /* hay ruta A* entre esquinas opuestas por la plaza central */
    FP_Nav n;
    FP_NavInit(&n, &s.map);
    FP_Vec2 path[FP_PATH_MAX];
    int len = FP_NavPath(&n, FP_MapCellCenter(&s.map, 2, 4),
                         FP_MapCellCenter(&s.map, 21, 19), path);
    CHECK(len > 0);
    for (int i = 0; i < len; i++) {
        int cx, cy;
        FP_MapWorldToCell(&s.map, path[i].x, path[i].y, &cx, &cy);
        CHECK(!FP_MapSolid(&s.map, cx, cy));
    }
    /* DM completo en el cruce termina */
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 10, 10), &cfg, 100, 1);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 13, 13), &cfg, 100, 2);
    s.bots[0].yaw = 3.14159265f;
    s.bots[1].yaw = 3.14159265f;
    s.playerPos = FP_MapCellCenter(&s.map, 2, 2);
    FP_Input in = {0};
    for (int t = 0; t < 60 * 300 && !s.matchDone; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.matchDone);
}

static void test_matriz_modos_mapas(void) {
    /* oráculo combinatorio: los 4 modos terminan en los 4 mapas */
    for (int mode = 0; mode <= 3; mode++) {
        for (int layout = 0; layout <= 4; layout++) {
            FP_Sim s;
            FP_SimSetup(&s, (uint32_t)(1000 + mode * 10 + layout),
                        (FP_Mode)mode, 3);
            if (layout != 0) FP_SimMap(&s, layout);
            FP_BotCfg cfg;
            FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
            /* spawns válidos del mapa (deterministas) en vez de celdas fijas */
            int nsp = s.nSpawns;
            FP_Vec2 p0 = FP_MapCellCenter(&s.map, s.spawns[0] % s.map.w,
                                          s.spawns[0] / s.map.w);
            FP_Vec2 p1 = FP_MapCellCenter(&s.map, s.spawns[nsp / 3] % s.map.w,
                                          s.spawns[nsp / 3] / s.map.w);
            s.playerPos = FP_MapCellCenter(&s.map, s.spawns[nsp - 1] % s.map.w,
                                           s.spawns[nsp - 1] / s.map.w);
            if (mode == FP_MODE_TDM) {
                FP_SimAddBot(&s, p0, &cfg, 100, 0);
            }
            FP_SimAddBot(&s, p0, &cfg, 100, mode == FP_MODE_DEMO ? 0 : 1);
            if (mode == FP_MODE_TDM || mode == FP_MODE_DEMO)
                FP_SimAddBot(&s, p1, &cfg, 100, 1);
            else
                FP_SimAddBot(&s, p1, &cfg, 100, 2);
            s.bots[0].yaw = 3.14159265f;
            if (s.nBots > 1) s.bots[1].yaw = 3.14159265f;
            FP_Input in = {0};
            for (int t = 0; t < 60 * 300 && !s.matchDone; t++) {
                in.turn = 0.7f / 60.0f;
                in.fire = t % 7 != 0;
                FP_SimTick(&s, 1.0f / 60.0f, &in);
                if (mode == FP_MODE_DEMO && !s.roundEnd)
                    s.bombPlanted = true; /* script de plantado */
            }
            CHECK(s.matchDone);
        }
    }
}

static void test_pasos(void) {
    /* sigilo: correr sin disparar alerta al bot a media distancia de oído.
       seeRange = 0 aísla el oído: si se alerta, fue por los pasos. */
    FP_Sim s;
    FP_SimSetup(&s, 1111u, FP_MODE_DM, 0);
    FP_SimMap(&s, 1); /* dust: corredor mid recto */
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    cfg.seeRange = 0.0f; /* ciego: solo puede oír */
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 19, 12), &cfg, 100, 1);
    s.bots[0].yaw = 0.0f; /* mira away del jugador */
    s.playerPos = FP_MapCellCenter(&s.map, 4, 12);
    s.playerYaw = 0.0f;   /* corre hacia el bot por el corredor */
    FP_Input in = {0};
    in.moveFwd = 1.0f;
    bool alerted = false;
    for (int t = 0; t < 60 * 10 && !alerted; t++) {
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        if (s.bots[0].state != FP_PATRULLA
            && fabsf(s.bots[0].lastSeen.x - s.playerPos.x) < 10.0f
            && fabsf(s.bots[0].lastSeen.y - s.playerPos.y) < 10.0f)
            alerted = true;
    }
    CHECK(alerted);
}

static void test_silencio(void) {
    /* caminar (walk) es silencioso: el bot ciego sigue de patrulla */
    FP_Sim s;
    FP_SimSetup(&s, 1112u, FP_MODE_DM, 0);
    FP_SimMap(&s, 1);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    cfg.seeRange = 0.0f; /* ciego: solo puede oír */
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 19, 12), &cfg, 100, 1);
    s.bots[0].yaw = 0.0f;
    s.playerPos = FP_MapCellCenter(&s.map, 4, 12);
    s.playerYaw = 0.0f;
    FP_Input in = {0};
    in.moveFwd = 1.0f;
    in.walk = true;
    bool alerted = false;
    for (int t = 0; t < 60 * 10 && !alerted; t++) {
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        if (s.bots[0].state != FP_PATRULLA) alerted = true;
    }
    CHECK(!alerted);
}

static void test_eventos(void) {
    /* registro: DM produce KILL coherentes con el marcador y MATCH_END */
    FP_Sim s;
    FP_SimSetup(&s, 1213u, FP_MODE_DM, 3);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 12), &cfg, 100, 1);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 20, 12), &cfg, 100, 2);
    s.bots[0].yaw = 3.14159265f;
    s.bots[1].yaw = 3.14159265f;
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
    FP_Input in = {0};
    in.turn = 0.7f / 60.0f;
    in.fire = true;
    for (int t = 0; t < 60 * 300 && !s.matchDone; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.matchDone);
    FP_Event ev[FP_EVENTS_MAX];
    int n = FP_SimEvents(&s, ev, FP_EVENTS_MAX);
    CHECK(n > 0);
    int kills = 0, killsJ = 0, matchEnds = 0;
    for (int i = 0; i < n; i++) {
        if (i > 0) CHECK(ev[i - 1].tick <= ev[i].tick); /* orden temporal */
        if (ev[i].type == FP_EV_KILL) {
            kills++;
            if (ev[i].actor == 0) killsJ++;
            CHECK(ev[i].victim >= 0);
            CHECK(ev[i].victim <= s.nBots); /* 0=jugador, 1..n=bot */
            CHECK(ev[i].victim != ev[i].actor); /* nadie se mata a sí mismo */
        }
        if (ev[i].type == FP_EV_MATCH_END) {
            matchEnds++;
            CHECK(ev[i].actor == s.winner);
        }
    }
    CHECK(matchEnds == 1);
    int scoreBots = 0;
    for (int b = 0; b < s.nBots; b++) scoreBots += s.bots[b].score;
    CHECK(killsJ == s.playerScore);
    CHECK(kills - killsJ == scoreBots);
}

static void test_eventos_demo(void) {
    /* registro en DEMO: PLANT y ROUND_END presentes */
    FP_Sim s;
    FP_SimSetup(&s, 1314u, FP_MODE_DEMO, 1);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 12), &cfg, 100, 1);
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
    FP_Input in = {0};
    for (int t = 0; t < 60 * 400 && !s.matchDone; t++) {
        s.playerPos = s.bombPos; /* el atacante-jugador vigila el sitio */
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    }
    CHECK(s.matchDone);
    FP_Event ev[FP_EVENTS_MAX];
    int n = FP_SimEvents(&s, ev, FP_EVENTS_MAX);
    int plants = 0, roundEnds = 0;
    for (int i = 0; i < n; i++) {
        if (ev[i].type == FP_EV_PLANT) plants++;
        if (ev[i].type == FP_EV_ROUND_END) roundEnds++;
    }
    CHECK(plants >= 1);
    CHECK(roundEnds >= 1);
}

static void test_bots_solo(void) {
    /* IA vs IA: dos bots solos resuelven la partida sin disparos del
       jugador (el jugador no dispara ni se mueve) */
    FP_Sim s;
    FP_SimSetup(&s, 1415u, FP_MODE_DM, 3);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 12), &cfg, 100, 1);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 20, 12), &cfg, 100, 2);
    s.bots[0].yaw = 0.0f; /* se miran entre sí */
    s.bots[1].yaw = 3.14159265f;
    s.playerPos = FP_MapCellCenter(&s.map, 2, 2);
    FP_Input in = {0}; /* jugador pasivo */
    for (int t = 0; t < 60 * 300 && !s.matchDone; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.matchDone);
    CHECK(s.playerScore == 0);
    CHECK(s.bots[0].score + s.bots[1].score >= 3);
}

static void test_personalidades_divergen(void) {
    /* dos bots con distinta personalidad, mismo seed: las trayectorias
       difieren (la personalidad cambia el comportamiento, no es cosmética) */
    uint32_t h[2];
    for (int v = 0; v < 2; v++) {
        FP_Sim s;
        FP_SimSetup(&s, 1516u, FP_MODE_DM, 0);
        FP_BotCfg cfg;
        FP_BotCfgPersonality(&cfg, FP_DIFF_NORMAL, v);
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 12), &cfg, 100, 1);
        s.bots[0].yaw = 3.14159265f;
        s.playerPos = FP_MapCellCenter(&s.map, 2, 2);
        FP_Input in = {0};
        for (int t = 0; t < 60 * 20; t++)
            FP_SimTick(&s, 1.0f / 60.0f, &in);
        h[v] = FP_SimHash(&s);
    }
    CHECK(h[0] != h[1]);
}

static void test_invariantes(void) {
    /* invariantes de toda la simulación: nadie dentro de un muro, hp en
       rango y yaw normalizado, en cada tick de una partida completa */
    FP_Sim s;
    FP_SimSetup(&s, 1617u, FP_MODE_DM, 5);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 12), &cfg, 100, 1);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 20, 12), &cfg, 100, 2);
    s.bots[0].yaw = 3.14159265f;
    s.bots[1].yaw = 3.14159265f;
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
    FP_Input in = {0};
    in.turn = 0.7f / 60.0f;
    in.moveFwd = 0.8f;
    for (int t = 0; t < 60 * 120 && !s.matchDone; t++) {
        in.fire = t % 7 != 0;
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        if (s.playerAlive) {
            int cx, cy;
            CHECK(isfinite(s.playerPos.x) && isfinite(s.playerPos.y));
            FP_MapWorldToCell(&s.map, s.playerPos.x, s.playerPos.y, &cx, &cy);
            CHECK(!FP_MapSolid(&s.map, cx, cy));
            CHECK(s.playerHp >= 0.0f && s.playerHp <= 100.0f);
        }
        for (int b = 0; b < s.nBots; b++) {
            if (!s.bots[b].alive) continue;
            int cx, cy;
            CHECK(isfinite(s.bots[b].pos.x) && isfinite(s.bots[b].pos.y));
            FP_MapWorldToCell(&s.map, s.bots[b].pos.x, s.bots[b].pos.y,
                              &cx, &cy);
            CHECK(!FP_MapSolid(&s.map, cx, cy));
            CHECK(s.bots[b].hp > 0 && s.bots[b].hp <= 100);
        }
    }
}

static void test_determinismo_lote(void) {
    /* determinismo ×2 sobre un lote de semillas y modos */
    for (int seed = 0; seed < 6; seed++) {
        for (int mode = 0; mode <= 2; mode++) {
            uint32_t h[2];
            for (int r = 0; r < 2; r++) {
                FP_Sim s;
                FP_SimSetup(&s, (uint32_t)(2000 + seed * 7 + mode),
                            (FP_Mode)mode, 3);
                FP_BotCfg cfg;
                FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
                FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 12), &cfg, 100,
                             mode == FP_MODE_TDM ? 0 : 1);
                FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 20, 12), &cfg, 100,
                             mode == FP_MODE_TDM ? 1 : 2);
                s.bots[0].yaw = 3.14159265f;
                s.bots[1].yaw = 3.14159265f;
                s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
                FP_Input in = {0};
                in.turn = 0.7f / 60.0f;
                for (int t = 0; t < 60 * 60; t++) {
                    in.fire = t % 7 != 0;
                    FP_SimTick(&s, 1.0f / 60.0f, &in);
                }
                h[r] = FP_SimHash(&s);
            }
            CHECK(h[0] == h[1]);
        }
    }
}

static void test_conectividad(void) {
    /* cada mapa: desde la celda libre más baja, BFS 4-dir sobre celdas
       libres; TODAS las celdas libres deben ser alcanzables (si no, un
       bot podría nacer o querer ir a una bolsa inaccesible) */
    for (int layout = 0; layout <= 4; layout++) {
        FP_Sim s;
        FP_SimSetup(&s, 1718u, FP_MODE_DM, 0);
        FP_SimMap(&s, layout);
        const FP_Map* m = &s.map;
        int total = m->w * m->h;
        char* seen = calloc((size_t)total, 1);
        int start = -1;
        for (int i = 0; i < total && start < 0; i++)
            if (!FP_MapSolid(m, i % m->w, i / m->w)) start = i;
        CHECK(start >= 0);
        int* queue = malloc(sizeof(int) * total);
        int qh = 0, qt = 0;
        queue[qt++] = start;
        seen[start] = 1;
        while (qh < qt) {
            int cur = queue[qh++];
            int cx = cur % m->w, cy = cur / m->w;
            static const int dx[4] = {1, -1, 0, 0};
            static const int dy[4] = {0, 0, 1, -1};
            for (int d = 0; d < 4; d++) {
                int nx = cx + dx[d], ny = cy + dy[d];
                if (nx < 0 || ny < 0 || nx >= m->w || ny >= m->h) continue;
                int ni = ny * m->w + nx;
                if (seen[ni] || FP_MapSolid(m, nx, ny)) continue;
                seen[ni] = 1;
                queue[qt++] = ni;
            }
        }
        for (int i = 0; i < total; i++)
            if (!FP_MapSolid(m, i % m->w, i / m->w)) CHECK(seen[i]);
        free(seen);
        free(queue);
    }
}

static void test_capacidad(void) {
    /* aforo máximo (FP_BOTS_MAX bots): la partida termina y es determinista */
    uint32_t h[2];
    for (int r = 0; r < 2; r++) {
        FP_Sim s;
        FP_SimSetup(&s, 1819u, FP_MODE_DM, 12);
        FP_BotCfg cfg;
        FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
        for (int i = 0; i < FP_BOTS_MAX; i++)
            CHECK(FP_SimAddBot(&s,
                               FP_MapCellCenter(&s.map, 2 + i * 2, 12), &cfg,
                               100, 1 + (i % 3)) >= 0);
        CHECK(FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 2, 2), &cfg, 100, 1)
              == -1); /* sin hueco: se rechaza */
        s.bots[0].yaw = 3.14159265f;
        s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
        FP_Input in = {0};
        in.turn = 0.7f / 60.0f;
        for (int t = 0; t < 60 * 300 && !s.matchDone; t++) {
            in.fire = t % 7 != 0;
            FP_SimTick(&s, 1.0f / 60.0f, &in);
        }
        CHECK(s.matchDone);
        h[r] = FP_SimHash(&s);
    }
    CHECK(h[0] == h[1]);
}

static void test_reaccion_dano(void) {
    /* traza del impacto: bot ciego herido por detrás registra de dónde
       vino el daño (lastSeen = posición del tirador) y va a investigar */
    FP_Sim s;
    FP_SimSetup(&s, 1920u, FP_MODE_DM, 0);
    FP_SimMap(&s, 1);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    cfg.seeRange = 0.0f; /* ciego: solo oye */
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 19, 12), &cfg, 100, 1);
    s.bots[0].yaw = 0.0f; /* mira away */
    s.playerPos = FP_MapCellCenter(&s.map, 4, 12);
    s.playerYaw = 0.0f;   /* mira al bot por el corredor mid */
    FP_Input in = {0};
    in.fire = true;
    for (int t = 0; t < 60 * 2; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.bots[0].hp < 100); /* recibió daño */
    CHECK(FP_SimBotState(&s, 0) != FP_PATRULLA); /* investiga */
    CHECK(fabsf(s.bots[0].lastSeen.x - s.playerPos.x) < 8.0f
          && fabsf(s.bots[0].lastSeen.y - s.playerPos.y) < 8.0f);
}

static void test_los_simetria(void) {
    /* propiedad: LOS es simétrica en los 4 mapas (DDA sin sesgo de
       dirección), sobre 200 pares deterministas por mapa */
    for (int layout = 0; layout <= 4; layout++) {
        FP_Sim s;
        FP_SimSetup(&s, 2122u, FP_MODE_DM, 0);
        FP_SimMap(&s, layout);
        uint32_t rng = 2654435761u;
        for (int k = 0; k < 200; k++) {
            rng = rng * 1664525u + 1013904223u;
            int ax = (int)(rng % 24);
            rng = rng * 1664525u + 1013904223u;
            int ay = (int)(rng % 24);
            rng = rng * 1664525u + 1013904223u;
            int bx = (int)(rng % 24);
            rng = rng * 1664525u + 1013904223u;
            int by = (int)(rng % 24);
            FP_Vec2 a = FP_MapCellCenter(&s.map, ax, ay);
            FP_Vec2 b = FP_MapCellCenter(&s.map, bx, by);
            int ab = FP_MapLos(&s.map, a, b);
            int ba = FP_MapLos(&s.map, b, a);
            CHECK(ab == ba);
        }
    }
}

static void test_ast_sano(void) {
    /* propiedad: toda ruta A* tiene longitud >= distancia Manhattan de
       sus extremos (4-dir: cada paso reduce Manhattan como mucho 1) */
    for (int layout = 0; layout <= 4; layout++) {
        FP_Sim s;
        FP_SimSetup(&s, 2323u, FP_MODE_DM, 0);
        FP_SimMap(&s, layout);
        FP_Nav n;
        FP_NavInit(&n, &s.map);
        FP_Vec2 pairs[3][2] = {
            {{5.0f, 5.0f}, {42.0f, 42.0f}},
            {{5.0f, 42.0f}, {42.0f, 5.0f}},
            {{5.0f, 24.0f}, {42.0f, 24.0f}},
        };
        for (int k = 0; k < 3; k++) {
            FP_Vec2 path[FP_PATH_MAX];
            int len = FP_NavPath(&n, pairs[k][0], pairs[k][1], path);
            if (len <= 0) continue; /* par bloqueado: lo cubre conectividad */
            int ax, ay, bx, by;
            FP_MapWorldToCell(&s.map, pairs[k][0].x, pairs[k][0].y, &ax, &ay);
            FP_MapWorldToCell(&s.map, pairs[k][1].x, pairs[k][1].y, &bx, &by);
            int manhattan = (bx > ax ? bx - ax : ax - bx)
                + (by > ay ? by - ay : ay - by);
            CHECK(len >= manhattan);
            /* cota superior: sin detours absurdos (A* con heurística
               admisible y costes unitarios acota contra 3× Manhattan) */
            CHECK(len <= 3 * manhattan + 2);
            for (int i = 0; i < len; i++) {
                int cx, cy;
                FP_MapWorldToCell(&s.map, path[i].x, path[i].y, &cx, &cy);
                CHECK(!FP_MapSolid(&s.map, cx, cy));
            }
        }
    }
}

static void test_mapa_tuneles(void) {
    /* quinto mapa ("tuneles"): 3 carriles + 2 conectores verticales */
    FP_Sim s;
    FP_SimSetup(&s, 2424u, FP_MODE_DM, 3);
    FP_SimMap(&s, 4);
    /* carril superior abierto de lado a lado */
    CHECK(FP_MapLos(&s.map, FP_MapCellCenter(&s.map, 2, 6),
                    FP_MapCellCenter(&s.map, 21, 6)));
    /* entre carriles: bloqueado por la banda central */
    CHECK(!FP_MapLos(&s.map, FP_MapCellCenter(&s.map, 2, 6),
                     FP_MapCellCenter(&s.map, 2, 17)));
    /* carril medio conecta con el superior por el conector x=6-7 */
    FP_Nav n;
    FP_NavInit(&n, &s.map);
    FP_Vec2 path[FP_PATH_MAX];
    int len = FP_NavPath(&n, FP_MapCellCenter(&s.map, 2, 11),
                         FP_MapCellCenter(&s.map, 21, 6), path);
    CHECK(len > 0);
    for (int i = 0; i < len; i++) {
        int cx, cy;
        FP_MapWorldToCell(&s.map, path[i].x, path[i].y, &cx, &cy);
        CHECK(!FP_MapSolid(&s.map, cx, cy));
    }
    /* DM completa en tuneles termina */
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 21, 6), &cfg, 100, 1);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 21, 17), &cfg, 100, 2);
    s.bots[0].yaw = 3.14159265f;
    s.bots[1].yaw = 3.14159265f;
    s.playerPos = FP_MapCellCenter(&s.map, 2, 2);
    FP_Input in = {0};
    for (int t = 0; t < 60 * 300 && !s.matchDone; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.matchDone);
}

static void test_marcador(void) {
    /* el summary refleja exactamente el estado al terminar */
    FP_Sim s;
    FP_SimSetup(&s, 808u, FP_MODE_TDM, 3);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 16, 12), &cfg, 100, 0);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 20, 12), &cfg, 100, 1);
    s.bots[0].yaw = 3.14159265f;
    s.bots[1].yaw = 0.0f;
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
    FP_Input in = {0};
    for (int t = 0; t < 60 * 300 && !s.matchDone; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.matchDone);
    FP_Summary sum;
    FP_SimSummaryGet(&s, &sum);
    CHECK(sum.done);
    CHECK(sum.mode == FP_MODE_TDM);
    CHECK(sum.teamScore[0] + sum.teamScore[1] >= 3);
    CHECK(sum.playerScore == s.playerScore);
    CHECK(sum.playerDeaths == s.playerDeaths);
    CHECK(sum.botScore[0] == s.bots[0].score);
    CHECK(sum.tEnd == s.tSec);
    int bajasT1 = 0;
    for (int b = 0; b < s.nBots; b++)
        if (s.bots[b].team == 1) bajasT1 += s.bots[b].score;
    CHECK(sum.teamScore[1] == bajasT1);
}

static void test_deathcam_spawn(void) {
    /* espectador de muerte: registra posición y asesino de la muerte */
    FP_Sim s;
    FP_SimSetup(&s, 909u, FP_MODE_DM, 0);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 10, 12), &cfg, 100, 1);
    s.bots[0].yaw = 3.14159265f; /* mira al jugador */
    s.playerPos = FP_MapCellCenter(&s.map, 16, 12);
    FP_Vec2 dpos;
    float dyaw;
    int killer;
    FP_SimDeathCam(&s, &dpos, &dyaw, &killer);
    CHECK(killer == 0); /* sin muertes aún */
    FP_Input in = {0};
    for (int t = 0; t < 60 * 300 && s.playerAlive; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(!s.playerAlive);
    FP_SimDeathCam(&s, &dpos, &dyaw, &killer);
    CHECK(killer == 1); /* el bot 1 lo mató */
    CHECK(dpos.x >= 0.0f && dpos.y >= 0.0f);
    /* el respawn aparece lejos del asesino (bonus de spawn sin LOS) */
    for (int t = 0; t < 60 * 5 && !s.playerAlive; t++)
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    CHECK(s.playerAlive);
    float dx = s.playerPos.x - s.bots[0].pos.x;
    float dy = s.playerPos.y - s.bots[0].pos.y;
    CHECK(sqrtf(dx * dx + dy * dy) > 20.0f);
}

int main(void) {
    test_mapa();
    test_astar();
    test_rng();
    test_fsm();
    test_dificultad();
    test_determinismo();
    test_dm();
    test_tdm();
    test_respawn();
    test_proteccion_spawn();
    test_arms();
    test_arms_win();
    test_demo_bomba();
    test_demo_defuse();
    test_mapa_dust();
    test_personalidad();
    test_cover_dan();
    test_flanqueo();
    test_mapa_oficina();
    test_mapa_cruce();
    test_marcador();
    test_matriz_modos_mapas();
    test_pasos();
    test_silencio();
    test_bots_solo();
    test_personalidades_divergen();
    test_mapa_tuneles();
    test_ast_sano();
    test_los_simetria();
    test_reaccion_dano();
    test_capacidad();
    test_conectividad();
    test_invariantes();
    test_determinismo_lote();
    test_eventos();
    test_eventos_demo();
    test_deathcam_spawn();
    printf("fps O-F1/O-F3/O-F4/O-F6: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail != 0;
}
