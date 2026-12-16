/* demo_match.c — demo O-F3: modos de juego de inicio a fin (sin ventana).
 *
 * DM: jugador (spinbot de práctica) + 3 bots, límite 10 bajas.
 * TDM: jugador + 1 aliado vs 2 rivales, límite 10 bajas por equipo.
 * Ambas partidas deben terminar (matchDone) con marcador coherente y
 * determinismo ×2 (hash del estado final idéntico). */
#define _POSIX_C_SOURCE 199309L
#include <math.h>
#include <string.h>
#include <time.h>
#include <stdio.h>

#include "fps_core.h"

typedef struct MatchOut {
    uint32_t hash;
    int done, winner;
    int playerScore, playerDeaths;
    int teamScore[2];
    int botScore[FP_BOTS_MAX];
    double tEnd;
} MatchOut;

static MatchOut run_match_map(FP_Mode mode, int limit, uint32_t seed,
                              int layout, int trace);

static MatchOut run_match(FP_Mode mode, int limit, uint32_t seed, int trace) {
    return run_match_map(mode, limit, seed, 0, trace);
}

static MatchOut run_match_map(FP_Mode mode, int limit, uint32_t seed,
                              int layout, int trace) {
    FP_Sim s;
    FP_SimSetup(&s, seed, mode, limit);
    if (layout != 0) FP_SimMap(&s, layout);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    FP_BotCfg p;
    if (mode == FP_MODE_DM || mode == FP_MODE_ARMS) {
        FP_BotCfgPersonality(&p, FP_DIFF_NORMAL, 0); /* agresivo */
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 18, 6), &p, 100, 1);
        FP_BotCfgPersonality(&p, FP_DIFF_NORMAL, 1); /* cauteloso */
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 6, 18), &p, 100, 2);
        FP_BotCfgPersonality(&p, FP_DIFF_NORMAL, 2); /* explorador */
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 18, 18), &p, 100, 3);
    } else if (mode == FP_MODE_TDM) {
        FP_BotCfgPersonality(&p, FP_DIFF_NORMAL, 3); /* tirador aliado */
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 12, 6), &p, 100, 0);
        FP_BotCfgPersonality(&p, FP_DIFF_NORMAL, 0);
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 18, 6), &p, 100, 1);
        FP_BotCfgPersonality(&p, FP_DIFF_NORMAL, 2);
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 6, 18), &p, 100, 1);
    } else { /* DEMO: 2 atacantes (jugador+bot) vs 2 defensores */
        FP_BotCfgPersonality(&p, FP_DIFF_NORMAL, 0); /* agresivo aliado */
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 6, 6), &p, 100, 0);
        FP_BotCfgPersonality(&p, FP_DIFF_NORMAL, 1);
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 6, 18), &p, 100, 1);
        FP_BotCfgPersonality(&p, FP_DIFF_NORMAL, 3);
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 18, 6), &p, 100, 1);
    }
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);

    MatchOut o;
    memset(&o, 0, sizeof o);
    FP_Input in = {0};
    for (int t = 0; t < 60 * 300 && !s.matchDone; t++) {
        in.turn = 0.7f / 60.0f; /* spinbot: gira y dispara */
        in.fire = t % 7 != 0;   /* cadencia pseudo-humana */
        FP_SimTick(&s, 1.0f / 60.0f, &in);
        if (mode == FP_MODE_DEMO && !s.roundEnd && s.bombPlanted) {
            /* el atacante-jugador vigila el sitio tras plantar */
            in.moveFwd = 0.0f;
        }
        if (trace && t % (60 * 10) == 0) {
            printf("  t=%4.0fs hp=%5.1f scoreJ=%d muertesJ=%d "
                   "T[%d|%d] bots[%d %d %d] done=%d\n",
                   (double)t / 60.0, (double)s.playerHp, s.playerScore,
                   s.playerDeaths, s.teamScore[0], s.teamScore[1],
                   s.bots[0].score, s.bots[1].score, s.bots[2].score,
                   s.matchDone);
        }
    }
    FP_Summary sum;
    FP_SimSummaryGet(&s, &sum);
    printf("  MARCADOR FINAL: winner=%d | J %d/%d | bots[%d %d %d] | T[%d|%d]\n",
           sum.winner, sum.playerScore, sum.playerDeaths, sum.botScore[0],
           sum.botScore[1], sum.botScore[2], sum.teamScore[0],
           sum.teamScore[1]);
    FP_Event ev[FP_EVENTS_MAX];
    int nEv = FP_SimEvents(&s, ev, FP_EVENTS_MAX);
    int from = nEv > 5 ? nEv - 5 : 0;
    printf("  últimos eventos:");
    for (int i = from; i < nEv; i++) {
        const char* names[] = {"KILL", "PLANT", "DEFUSE", "ROUND_END",
                               "MATCH_END"};
        if (ev[i].type == FP_EV_KILL)
            printf(" [t=%u %s %d->%d]", ev[i].tick, names[ev[i].type],
                   ev[i].actor, ev[i].victim);
        else
            printf(" [t=%u %s]", ev[i].tick, names[ev[i].type]);
    }
    printf("\n");
    o.hash = FP_SimHash(&s);
    o.done = s.matchDone;
    o.winner = s.winner;
    o.playerScore = s.playerScore;
    o.playerDeaths = s.playerDeaths;
    o.teamScore[0] = s.teamScore[0];
    o.teamScore[1] = s.teamScore[1];
    for (int b = 0; b < s.nBots; b++) o.botScore[b] = s.bots[b].score;
    o.tEnd = s.tSec;
    return o;
}

/* sonda de rendimiento (lado host): ms de host por segundo simulado */
static double perf_probe(int nBots) {
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    FP_Sim s;
    FP_SimSetup(&s, 1u, FP_MODE_DM, 0);
    FP_BotCfg cfg;
    FP_BotCfgDefault(&cfg, FP_DIFF_NORMAL);
    for (int i = 0; i < nBots; i++)
        FP_SimAddBot(&s, FP_MapCellCenter(&s.map, 4 + i * 2, 4 + i * 2), &cfg,
                     100, 1 + i);
    s.playerPos = FP_MapCellCenter(&s.map, 4, 4);
    FP_Input in = {0};
    in.fire = true;
    for (int t = 0; t < 60 * 60; t++) {
        in.turn = 0.01f;
        FP_SimTick(&s, 1.0f / 60.0f, &in);
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double ms = (double)(t1.tv_sec - t0.tv_sec) * 1000.0
        + (double)(t1.tv_nsec - t0.tv_nsec) / 1e6;
    return ms / 1000.0;
}

int main(void) {
    int fail = 0;
    printf("=== Rendimiento (1 jugador + 6 bots) ===\n");
    double cost = perf_probe(6);
    printf("coste: %.3f ms de host por segundo simulado (x%.0f de margen)\n",
           cost, 16.7 / cost);
    double cost8 = perf_probe(8);
    printf("coste 8 bots: %.3f ms de host por segundo simulado "
           "(x%.0f de margen)\n", cost8, 16.7 / cost8);
    printf("=== DM (límite 10) ===\n");
    MatchOut a = run_match(FP_MODE_DM, 10, 20261216u, 1);
    MatchOut b = run_match(FP_MODE_DM, 10, 20261216u, 0);
    MatchOut e, f, g, h;
    printf("hash1=%08x hash2=%08x done=%d winner=%d (J %d/%d) "
           "bots[%d %d %d] fin=%.1fs\n",
           a.hash, b.hash, a.done, a.winner, a.playerScore, a.playerDeaths,
           a.botScore[0], a.botScore[1], a.botScore[2], a.tEnd);
    if (!a.done) { printf("FALLO: DM no termina\n"); fail = 1; }
    if (a.hash != b.hash) { printf("FALLO: DM no determinista\n"); fail = 1; }

    printf("=== Arms Race (escalera de 5) ===\n");
    e = run_match(FP_MODE_ARMS, 0, 31337u, 1);
    f = run_match(FP_MODE_ARMS, 0, 31337u, 0);
    printf("hash1=%08x hash2=%08x done=%d winner=%d fin=%.1fs\n",
           e.hash, f.hash, e.done, e.winner, e.tEnd);
    if (!e.done) { printf("FALLO: ARMS no termina\n"); fail = 1; }
    if (e.hash != f.hash) { printf("FALLO: ARMS no determinista\n"); fail = 1; }

    printf("=== Demolición (a 2 rondas) ===\n");
    g = run_match(FP_MODE_DEMO, 2, 90210u, 1);
    h = run_match(FP_MODE_DEMO, 2, 90210u, 0);
    printf("hash1=%08x hash2=%08x done=%d winner=rondas[%d|%d] equipo%d fin=%.1fs\n",
           g.hash, h.hash, g.done, g.teamScore[0], g.teamScore[1], g.winner,
           g.tEnd);
    if (!g.done) { printf("FALLO: DEMO no termina\n"); fail = 1; }
    if (g.hash != h.hash) { printf("FALLO: DEMO no determinista\n"); fail = 1; }

    printf("=== TDM (límite 10 por equipo) ===\n");
    MatchOut c = run_match_map(FP_MODE_TDM, 10, 777u, 0, 1);
    MatchOut d = run_match_map(FP_MODE_TDM, 10, 777u, 0, 0);
    printf("=== TDM en \"cruce\" (escolta del aliado, límite 10) ===\n");
    MatchOut k = run_match_map(FP_MODE_TDM, 10, 778u, 3, 1);
    MatchOut l = run_match_map(FP_MODE_TDM, 10, 778u, 3, 0);
    printf("hash1=%08x hash2=%08x done=%d winner=equipo%d T[%d|%d] fin=%.1fs\n",
           k.hash, l.hash, k.done, k.winner, k.teamScore[0], k.teamScore[1],
           k.tEnd);
    if (!k.done) { printf("FALLO: TDM cruce no termina\n"); fail = 1; }
    if (k.hash != l.hash) { printf("FALLO: TDM cruce no determinista\n"); fail = 1; }
    printf("hash1=%08x hash2=%08x done=%d winner=equipo%d "
           "T[%d|%d] fin=%.1fs\n",
           c.hash, d.hash, c.done, c.winner, c.teamScore[0], c.teamScore[1],
           c.tEnd);
    if (!c.done) { printf("FALLO: TDM no termina\n"); fail = 1; }
    if (c.hash != d.hash) { printf("FALLO: TDM no determinista\n"); fail = 1; }

    printf("=== DM en \"cruce\" (4º mapa, límite 10) ===\n");
    MatchOut i = run_match_map(FP_MODE_DM, 10, 555u, 3, 1);
    MatchOut j = run_match_map(FP_MODE_DM, 10, 555u, 3, 0);
    printf("hash1=%08x hash2=%08x done=%d winner=%d (J %d/%d) fin=%.1fs\n",
           i.hash, j.hash, i.done, i.winner, i.playerScore, i.playerDeaths,
           i.tEnd);
    if (!i.done) { printf("FALLO: DM cruce no termina\n"); fail = 1; }
    if (i.hash != j.hash) { printf("FALLO: DM cruce no determinista\n"); fail = 1; }

    printf(fail ? "DEMO FALLIDA\n" : "DEMO OK\n");
    return fail;
}
