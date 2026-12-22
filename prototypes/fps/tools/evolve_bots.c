/*
 * evolve_bots.c — afina el genoma de los bots del FPS por evolución.
 *
 * Misma mecánica que la antena ST5 del pong (feedback del admin: "IA
 * estilo antenas de evolución de la NASA"): hill-climbing determinista
 * (LCG, sin rand) sobre escenarios headless. Fitness = daño infligido +
 * flanqueo + presion, CON restricciones de balance duras:
 *   - un bot a 8 m con vista NO mata a un jugador a plena vida en 10 s;
 *   - los bots nunca salen de la arena (lo garantiza fps_bots_update).
 * Imprime el mejor genoma como literal C para hornear en fps_bots.c.
 *
 * Uso:  ./build/evolve_bots        (~10-30 s, determinista)
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../stubs/fps_bots_stub.h"

#define DT (1.0f / 60.0f)

static uint32_t lcg = 20261217u;
static uint32_t lcg_next(void) { lcg = lcg * 1664525u + 1013904223u; return lcg; }
static float lcg_uniform(void) { return (float)(lcg_next() >> 8) / 16777216.0f; }

/* ---- escenarios ------------------------------------------------------- */
static void map_wall(FpsMap *m) {          /* S1: muro entre ambos */
    fps_map_clear(m);
    fps_map_add(m, 0, -0.5f, 0, 20, 0.5f, 20);
    fps_map_add(m, 0, 1.5f, -10, 10, 1.5f, 0.5f);
}
static void map_duelo(FpsMap *m) {         /* S2/S3: plaza abierta */
    fps_map_clear(m);
    fps_map_add(m, 0, -0.5f, 0, 20, 0.5f, 20);
    fps_map_add(m, 5, 1, 0, 1, 1, 1);
    fps_map_add(m, -5, 1, 0, 1, 1, 1);
}

/* S1: bot tras un muro, alertado. Premio por flanquear y por dañar. */
static float fit_flanqueo(const FpsBotGen *g) {
    FpsMap m; map_wall(&m);
    FpsTargetSet r; memset(&r, 0, sizeof r);
    r.n_static_entities = 0; r.rng_bots = 0x1234567u;
    FpsPlayer p; fps_player_init(&p, 0, 0);
    FpsStats s; fps_stats_init(&s);
    fps_bots_reset(); fps_bots_navigate(&m); fps_bots_genome(g);
    fps_bots_spawn(&r, 1);
    r.targets[0].x = 0; r.targets[0].z = -30;
    fps_bots_alert(&r, 0);
    float fit = 0.0f; bool flanqueo = false;
    for (int i = 0; i < 720; i++) {
        fps_bots_update(&r, &m, &p, &s, DT);
        if (r.targets[0].z > -9.4f) flanqueo = true;
    }
    float damage = 100.0f - (float)s.health;
    fit += damage * 1.0f;
    if (flanqueo) fit += 40.0f;
    else fit -= 60.0f;
    return fit;
}

/* S2: duelo a 8 m con vista contra un jugador que strafea (script). */
static float fit_duelo(const FpsBotGen *g) {
    FpsMap m; map_duelo(&m);
    FpsTargetSet r; memset(&r, 0, sizeof r);
    r.n_static_entities = 0; r.rng_bots = 0x1234567u;
    FpsPlayer p; fps_player_init(&p, 0, 0);
    FpsStats s; fps_stats_init(&s);
    fps_bots_reset(); fps_bots_navigate(&m); fps_bots_genome(g);
    fps_bots_spawn(&r, 1);
    r.targets[0].x = 0; r.targets[0].z = -8;
    float t = 0.0f;
    for (int i = 0; i < 480; i++) {
        p.x = sinf(t * 1.3f) * 3.0f;            /* strafe del jugador */
        fps_bots_update(&r, &m, &p, &s, DT);
        t += DT;
    }
    return (100.0f - (float)s.health) * 1.2f;
}

/* S3: presión — 3 bots en campo abierto contra el jugador. */
static float fit_pressure(const FpsBotGen *g) {
    FpsMap m; map_duelo(&m);
    FpsTargetSet r; memset(&r, 0, sizeof r);
    r.n_static_entities = 0; r.rng_bots = 0x9999999u;
    FpsPlayer p; fps_player_init(&p, 0, 0);
    FpsStats s; fps_stats_init(&s);
    fps_bots_reset(); fps_bots_navigate(&m); fps_bots_genome(g);
    fps_bots_spawn(&r, 3);
    float t = 0.0f;
    for (int i = 0; i < 480; i++) {
        p.x = sinf(t * 0.9f) * 4.0f;
        p.z = cosf(t * 0.7f) * 4.0f;
        fps_bots_update(&r, &m, &p, &s, DT);
        t += DT;
    }
    return (100.0f - (float)s.health) * 0.8f;
}

/* Restricción de balance: 1 bot a 8 m con vista, jugador quieto a plena
 * vida: tras 10 s debe seguir vivo (contrato de la suite). */
static bool balance_ok(const FpsBotGen *g) {
    FpsMap m; map_duelo(&m);
    FpsTargetSet r; memset(&r, 0, sizeof r);
    r.n_static_entities = 0; r.rng_bots = 0x1234567u;
    FpsPlayer p; fps_player_init(&p, 0, 0);
    FpsStats s; fps_stats_init(&s);
    fps_bots_reset(); fps_bots_navigate(&m); fps_bots_genome(g);
    fps_bots_spawn(&r, 1);
    r.targets[0].x = 0; r.targets[0].z = -8;
    for (int i = 0; i < 600; i++) fps_bots_update(&r, &m, &p, &s, DT);
    return s.alive && s.health > 0;
}

static float fitness(const FpsBotGen *g) {
    if (!balance_ok(g)) return -1000.0f;
    return fit_flanqueo(g) + fit_duelo(g) + fit_pressure(g);
}

static const char *k_names[7] = {
    "reaccion", "spread", "cadencia", "rafaga", "agresion", "strafe_amp",
    "velocidad"
};
static const float k_min[7] = { 0.05f, 0.005f, 0.25f, 1.0f, 0.0f, 0.0f, 0.5f };
static const float k_max[7] = { 1.0f, 0.30f, 3.0f, 6.0f, 1.0f, 1.5f, 1.6f };

int main(void) {
    FpsBotGen best = FPS_BOT_GEN_BASE;
    float fit_best = fitness(&best);
    printf("== evolve_bots: genoma del FPS (hill-climbing determinista) ==\n");
    printf("base  fitness = %.1f  (F1 flanqueo + F2 duelo + F3 presion)\n",
           fit_best);

    const int GENS = 24, POBLACION = 8;
    for (int gen = 0; gen < GENS; gen++) {
        FpsBotGen best_gen = best;
        float fit_gen = fit_best;
        for (int k = 0; k < POBLACION; k++) {
            FpsBotGen c = best;
            int np = 1 + (int)(lcg_next() % 3);      /* 1..3 genes mutan */
            for (int m = 0; m < np; m++) {
                int gi = (int)(lcg_next() % 7);
                float step = (lcg_uniform() - 0.5f)
                           * (k_max[gi] - k_min[gi]) * 0.4f;
                c = best;
                (&c.reaction)[gi] += step;
                if ((&c.reaction)[gi] < k_min[gi]) (&c.reaction)[gi] = k_min[gi];
                if ((&c.reaction)[gi] > k_max[gi]) (&c.reaction)[gi] = k_max[gi];
            }
            float f = fitness(&c);
            if (f > fit_gen) { fit_gen = f; best_gen = c; }
        }
        if (fit_gen > fit_best) { fit_best = fit_gen; best = best_gen; }
        printf("gen %2d  fitness = %8.1f   rafaga=%.0f cadencia=%.2f "
               "agresion=%.2f vel=%.2f\n",
               gen, fit_best, best.rafaga, best.fire_rate,
               best.agresion, best.speed);
    }

    printf("\n-- verificacion de balance (semilla fija) --\n");
    printf("  balance_ok = %s\n", balance_ok(&best) ? "SI" : "NO");
    printf("  fitness final = %.1f\n", fit_best);

    printf("\n-- mejor genoma (C literal, orden reaccion spread cadencia "
           "rafaga agresion strafe_amp velocidad) --\n");
    printf("static const FpsBotGen FPS_BOT_GEN_EVOL = {\n");
    printf("    %.3ff, %.3ff, %.3ff, %.1ff, %.3ff, %.3ff, %.3ff\n",
           best.reaction, best.spread, best.fire_rate, best.rafaga,
           best.agresion, best.strafe_amp, best.speed);
    printf("};\n");
    (void)k_names;
    return 0;
}
