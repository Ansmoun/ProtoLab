/* demo_headless.c — demo O-F1 del prototipo FPS (sin ventana).
 *
 * Escenario: mapa de bloques 24x24 con paredes interiores; el jugador
 * arranca quieto en una esquina y un bot (NORMAL) en la opuesta. Corre
 * 20 s a 60 Hz con inputs del jugador escritos (sin leer relojes ni
 * teclado: determinista). El bot debe: PATRULLA → oír/ver → COMBATE,
 * perseguir (la distancia baja), strafear y disparar (hp del jugador
 * baja). Luego repite la corrida con la misma semilla y compara el
 * hash del estado: determinismo ×2. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "fps_core.h"

typedef struct RunResult {
    uint32_t hash;
    FP_BotState lastState;
    float dist0, distMin;
    int shots;
    int playerDeaths;
    float playerHp;
    int sawCombat;
} RunResult;

static float fp_demo_dist(const FP_Sim* s) {
    float dx = s->playerPos.x - s->bots[0].pos.x;
    float dy = s->playerPos.y - s->bots[0].pos.y;
    return sqrtf(dx * dx + dy * dy);
}

/* A/B: mismo escenario, bot con percepción ON (A) vs OFF (B).
 * Evidencia de árbitro: sin percepción el bot no encuentra ni dispara. */
static RunResult run_ab(uint32_t seed, bool percepcion) {
    FP_Sim s;
    FP_SimInit(&s, seed);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    cfg.hearRange = 28.0f;
    if (!percepcion) {
        cfg.seeRange = 0.0f;
        cfg.hearRange = 0.0f;
    }
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 10, 10), &cfg, 100, 1);
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
    FP_Input in = {0};
    RunResult r;
    memset(&r, 0, sizeof r);
    r.distMin = 1e30f;
    r.dist0 = fp_demo_dist(&s);
    for (int t = 0; t < 20 * 60; t++) {
        in.fire = t >= 30;
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        float d = fp_demo_dist(&s);
        if (d < r.distMin) r.distMin = d;
        if (s.bots[0].shooting) r.shots++;
        if (FP_SimBotState(&s, 0) == FP_COMBATE) r.sawCombat = 1;
    }
    r.playerDeaths = s.playerDeaths;
    return r;
}

static RunResult run(uint32_t seed, int trace) {
    RunResult r = {0};
    FP_Sim s;
    FP_SimInit(&s, seed);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    cfg.hearRange = 28.0f; /* el ruido de disparos se oye lejos */
    FP_Vec2 p0 = FP_MapCellCenter(&s.map, 4, 4);
    FP_Vec2 b0 = FP_MapCellCenter(&s.map, 10, 10);
    s.playerPos = p0;
    s.playerYaw = -2.35f;
    FP_SimAddBot(&s, b0, &cfg, 100, 1);
    r.dist0 = fp_demo_dist(&s);
    r.distMin = r.dist0;

    FP_Input in = {0};
    for (int t = 0; t < 20 * 60; t++) {
        /* script del jugador: dispara girando (spinbot de práctica),
           avanza 3 s; el bot lo oye, lo busca, lo ve, persigue,
           strafea y dispara */
        in.moveFwd = (t >= 300 && t < 480) ? 1.0f : 0.0f;
        in.turn = (t >= 600) ? 0.6f / 60.0f : 0.0f;
        in.fire = t >= 30;
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        float d = fp_demo_dist(&s);
        if (d < r.distMin) r.distMin = d;
        if (FP_SimBotState(&s, 0) == FP_COMBATE) r.sawCombat = 1;
        if (s.bots[0].shooting) r.shots++;
        if (trace && t % 60 == 0) {
            const char* names[] = {"PATRULLA", "BUSCAR", "COMBATE", "REPOS"};
            printf("t=%5.1fs estado=%s dist=%5.2f hp=%5.1f\n",
                   (double)t / 60.0, names[FP_SimBotState(&s, 0)], (double)d,
                   (double)s.playerHp);
        }
    }
    r.hash = FP_SimHash(&s);
    r.lastState = FP_SimBotState(&s, 0);
    r.playerDeaths = s.playerDeaths;
    r.playerHp = s.playerHp;
    return r;
}

/* A/B pasos: bot ciego (solo oído). El jugador corre o camina hacia él.
 * Evidencia: correr alerta al bot (sale de PATRULLA); caminar, no. */
static int run_pasos(bool corre, int* estadoFinal) {
    FP_Sim s;
    FP_SimInit(&s, 2718u);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    cfg.seeRange = 0.0f; /* ciego: solo el oído */
    FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 19, 12), &cfg, 100, 1);
    s.bots[0].yaw = 0.0f; /* mira away del jugador */
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
    FP_Vec2 goal = FP_MapCellCenter(&s.map, 19, 12);
    FP_Vec2 d = {goal.x - s.playerPos.x, goal.y - s.playerPos.y};
    s.playerYaw = atan2f(d.y, d.x);
    FP_Input in = {0};
    in.moveFwd = 1.0f;
    in.walk = !corre;
    int alertado = 0;
    for (int t = 0; t < 20 * 60; t++) {
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        if (FP_SimBotState(&s, 0) != FP_PATRULLA) alertado = 1;
    }
    *estadoFinal = (int)FP_SimBotState(&s, 0);
    return alertado;
}

int main(void) {
    RunResult a = run(20261216u, 1);
    RunResult b = run(20261216u, 0);
    RunResult on = run_ab(20261216u, true);
    RunResult off = run_ab(20261216u, false);
    printf("\n--- A/B percepción (ON vs OFF) ---\n");
    printf("ON : distMin=%6.2f shots=%3d combat=%d muertesJ=%d\n",
           (double)on.distMin, on.shots, on.sawCombat, on.playerDeaths);
    printf("OFF: distMin=%6.2f shots=%3d combat=%d muertesJ=%d\n",
           (double)off.distMin, off.shots, off.sawCombat, off.playerDeaths);
    if (!(on.distMin < off.distMin && on.shots > off.shots)) {
        printf("FALLO: la percepción no marca diferencia A/B\n");
        return 1;
    }

    printf("\n--- A/B sigilo (correr vs caminar, bot ciego) ---\n");
    int estA, estB;
    int pasosA = run_pasos(true, &estA);
    int pasosB = run_pasos(false, &estB);
    printf("CORRER : alerta=%d estadoFinal=%d\n", pasosA, estA);
    printf("CAMINAR: alerta=%d estadoFinal=%d\n", pasosB, estB);
    if (!(pasosA == 1 && pasosB == 0)) {
        printf("FALLO: el sigilo no marca diferencia A/B\n");
        return 1;
    }

    printf("\n--- oráculo O-F1 (demo headless) ---\n");
    printf("hash corrida 1 = %08x\n", a.hash);
    printf("hash corrida 2 = %08x\n", b.hash);
    printf("dist0=%f distMin=%f shots=%d muertesJ=%d hp=%f sawCombat=%d estadoFinal=%d\n",
           (double)a.dist0, (double)a.distMin, a.shots, a.playerDeaths,
           (double)a.playerHp, a.sawCombat, (int)a.lastState);

    int fail = 0;
    if (a.hash != b.hash) {
        printf("FALLO: no determinista\n");
        fail = 1;
    }
    if (!a.sawCombat) {
        printf("FALLO: el bot nunca entró en COMBATE\n");
        fail = 1;
    }
    if (a.distMin >= 20.0f) {
        printf("FALLO: el bot no persigue (distMin grande)\n");
        fail = 1;
    }
    if (a.shots == 0) {
        printf("FALLO: el bot nunca disparó\n");
        fail = 1;
    }
    if (a.playerDeaths == 0 && a.playerHp >= 100.0f) {
        printf("FALLO: el jugador nunca recibió daño\n");
        fail = 1;
    }
    printf(fail ? "DEMO FALLIDA\n" : "DEMO OK\n");
    return fail;
}
