/* evolve_ai — evolucion de la IA del pong estilo antena ST5 de la NASA.
 *
 * La NASA evoluciono los parametros de la antena ST5 (algoritmo de Horn)
 * contra fitness MEDIDO, no disenado: la antena resultante batio records.
 * Aqui es lo mismo: el genoma (6 genes x 3 niveles de IA) se muta y se
 * cruza, y cada candidato se PONE A JUGAR en simulacion headless
 * determinista (pong_core completo, sin raylib). El fitness es medido:
 * tasa de devolucion contra un objetivo por nivel (facil debe fallar a
 * proposito ~65%, medio ~85%, dificil maximiza) menos goles recibidos.
 *
 * Honestidad ST5: se evolve con semillas de entrenamiento y el mejor
 * genoma se verifica con semillas de retencion que jamas vio el buscador.
 *
 * RESULTADO (sesion de maduracion): el GA NO supera a las tablas horneadas
 * en retencion (dificil 0.89 vs 0.89, tanto con 2 como con 4 semillas de
 * train; los genomas evolvedos sobreajustan hacia "devolver todo").
 * Conclusion: las tablas actuales son un optimo local de esta arquitectura
 * (la tasa maxima ~0.89 la pone el predictor + deadzone, no los
 * parametros) y quedan VALIDADAS por el metodo, no reemplazadas. El
 * genoma no se hornea; el harness queda como herramienta re-ejecutable
 * para futuras arquitecturas de IA.
 *
 *
 * Uso:  make evolve          (imprime el mejor genoma como C literal)
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../src/pong_core.h"
#include "gconf.h"

#define POP        16
#define GENS       15
#define ELITE      3
#define LEVEL_EPS  4                 /* episodios por nivel (semillas train) */
#define EP_FRAMES  1200              /* 20 s de juego por episodio */
#define MAX_GOL_EP 5                 /* corte temprano: la IA ya fue goleada */

/* genes: [0]=maxSpeed [1]=turnRate [2]=error [3]=reacc [4]=muerto [5]=arrive */
static const float LO[6] = { 220.0f, 1.5f,   0.0f, 0.03f,  6.0f, 10.0f };
static const float HI[6] = { 600.0f, 8.0f, 220.0f, 0.45f, 90.0f, 60.0f };
/* sigma de mutacion por gen */
static const float SIG[6] = { 45.0f, 0.5f, 22.0f, 0.05f, 10.0f, 9.0f };

/* tasas de devolucion objetivo: facil falla a proposito, dificil maximiza */
static const float TARGET[3] = { 0.65f, 0.85f, 1.02f };

static const float DEF_GEN[PONG_AI_GEN_N] = {
    300.0f, 2.2f, 160.0f, 0.38f, 70.0f, 30.0f,     /* facil  */
    400.0f, 3.4f,  60.0f, 0.20f, 42.0f, 30.0f,     /* medio  */
    520.0f, 5.0f,  14.0f, 0.07f, 18.0f, 30.0f      /* dificil*/
};

/* xorshift64 determinista (el buscador NO usa el rng del juego) */
static unsigned long long rs = 88172645463325252ull;
static unsigned long long rnd64(void)
{
    rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17;
    return rs;
}
static float rnd01(void) { return (float)(rnd64() >> 11) * (1.0f / 9007199254740992.0f); }
static float gauss(void)  /* Box-Muller con el xorshift */
{
    float u1 = rnd01(), u2 = rnd01();
    if (u1 < 1e-9f) u1 = 1e-9f;
    return sqrtf(-2.0f * logf(u1)) * cosf(6.2831853f * u2);
}

typedef struct { float dev, gol; int maxRally; } Ep;

static void run_episodio(unsigned long long seed, int level, int tag, Ep *out)
{
    char save[64];
    snprintf(save, sizeof save, "/tmp/pong_evol_%d.save", tag & 1);
    PONG_Init(seed, save, false);
    GC_SetInt(GC_Id("ai.nivel"), level);
    PONG_FreshMatch();
    out->dev = 0.0f; out->gol = 0.0f; out->maxRally = 0;
    PONG_TestSacar(0);                    /* saca la izquierda: bola a la IA */
    int prevState = P.state, lastI = 0;
    float prevVx = 0.0f;
    for (int f = 0; f < EP_FRAMES; f++) {
        PONG_Update(1.0f / 60.0f);
        float vx = P.ball.vx;
        /* devolucion de la IA: la bola venia hacia la derecha y vuelve */
        if (prevVx > 120.0f && vx < -120.0f && P.ball.x > PONG_FIELD_W * 0.4f)
            out->dev += 1.0f;
        prevVx = vx;
        if (P.left_score > lastI) {          /* la izquierda anota: gol a la IA */
            out->gol += (float)(P.left_score - lastI);
            lastI = P.left_score;
        }
        if (P.maxRally > out->maxRally) out->maxRally = P.maxRally;
        if (P.state == PONG_SACANDO && prevState != PONG_SACANDO)
            PONG_TestSacar(0);            /* re-sacar hacia la IA siempre */
        prevState = P.state;
        if (out->gol >= MAX_GOL_EP) break;
    }
    PONG_Shutdown();
}

static float fitness(const float g[PONG_AI_GEN_N], float fitLevel[3], float tasaOut[3])
{
    PONG_SetAiGenome(g);
    static const unsigned long long sems[LEVEL_EPS] = { 777, 4242, 1234, 5555 };
    float total = 0.0f;
    for (int level = 0; level < 3; level++) {
        float dev = 0.0f, gol = 0.0f;
        int maxRally = 0;
        for (int e = 0; e < LEVEL_EPS; e++) {
            Ep ep;
            run_episodio(sems[e], level, e, &ep);
            dev += ep.dev; gol += ep.gol;
            if (ep.maxRally > maxRally) maxRally = ep.maxRally;
        }
        float tasa = dev / (dev + gol + 1.0f);
        tasaOut[level] = tasa;
        /* fitness medido: cerca del objetivo por nivel, pocos goles, rallies */
        float f = 100.0f * (1.0f - fabsf(tasa - TARGET[level]))
                - 6.0f * gol + 0.5f * dev + 0.2f * (float)maxRally;
        fitLevel[level] = f;
        total += f;
    }
    PONG_SetAiGenome(NULL);               /* vuelve a las tablas horneadas */
    return total;
}

static void clamp_gen(float g[PONG_AI_GEN_N])
{
    for (int l = 0; l < 3; l++)
        for (int k = 0; k < 6; k++) {
            float v = g[l * 6 + k];
            if (v < LO[k]) v = LO[k];
            if (v > HI[k]) v = HI[k];
            g[l * 6 + k] = v;
        }
}

static void mutar(const float base[PONG_AI_GEN_N], float out[PONG_AI_GEN_N], float escala)
{
    memcpy(out, base, PONG_AI_GEN_N * sizeof(float));
    for (int l = 0; l < 3; l++)
        for (int k = 0; k < 6; k++) {
            if (rnd01() < 0.45f)
                out[l * 6 + k] += gauss() * SIG[k] * escala;
        }
    clamp_gen(out);
}

int main(void)
{
    printf("== evolve_ai: antena ST5 del pong (pop %d, gens %d) ==\n", POP, GENS);

    float gen[POP][PONG_AI_GEN_N];
    float fit[POP], fitN[POP][3], tasa[POP][3];
    for (int i = 0; i < POP; i++) {
        if (i == 0) memcpy(gen[i], DEF_GEN, sizeof(gen[i]));
        else        mutar(DEF_GEN, gen[i], 1.0f);
    }

    float best_genome[PONG_AI_GEN_N];
    float bestFit = -1e30f, bestN[3] = {0,0,0}, bestT[3] = {0,0,0};
    memcpy(best_genome, DEF_GEN, sizeof(best_genome));

    for (int g = 0; g < GENS; g++) {
        for (int i = 0; i < POP; i++)
            fit[i] = fitness(gen[i], fitN[i], tasa[i]);
        /* estadisticas + elitismo */
        int best = 0;
        for (int i = 1; i < POP; i++) if (fit[i] > fit[best]) best = i;
        if (fit[best] > bestFit) {
            bestFit = fit[best];
            memcpy(best_genome, gen[best], sizeof(best_genome));
            memcpy(bestN, fitN[best], sizeof(bestN));
            memcpy(bestT, tasa[best], sizeof(bestT));
        }
        printf("gen %2d  mejor=%7.1f  tasas F/M/D = %.2f/%.2f/%.2f\n",
               g, fit[best], tasa[best][0], tasa[best][1], tasa[best][2]);
        fflush(stdout);

        if (g == GENS - 1) break;

        /* siguientes: elites + descendencia por torneo */
        float next[POP][PONG_AI_GEN_N];
        int idx[POP];
        for (int i = 0; i < POP; i++) idx[i] = i;
        for (int i = 0; i < POP; i++)          /* orden por fitness (sel. simple) */
            for (int j = i + 1; j < POP; j++)
                if (fit[idx[j]] > fit[idx[i]]) { int t = idx[i]; idx[i] = idx[j]; idx[j] = t; }
        for (int i = 0; i < ELITE; i++) memcpy(next[i], gen[idx[i]], sizeof(next[i]));
        float escala = 1.0f - 0.6f * (float)g / (float)(GENS - 1);
        for (int i = ELITE; i < POP; i++) {
            int a = idx[rnd64() % POP], b = idx[rnd64() % POP];
            float child[PONG_AI_GEN_N];
            for (int k = 0; k < PONG_AI_GEN_N; k++)
                child[k] = (rnd01() < 0.5f) ? gen[a][k] : gen[b][k];
            mutar(child, next[i], escala);
        }
        memcpy(gen, next, sizeof(gen));
    }

    /* ---- verificacion con semilla de retencion (nunca evolveda) ---- */
    printf("\n-- verificacion (retencion, semilla 90210 x2) --\n");
    PONG_SetAiGenome(best_genome);
    float devM = 0, golM = 0;
    float devD = 0, golD = 0;
    for (int level = 0; level < 3; level++) {
        /* el mejor genoma por nivel: mide con semillas nuevas */
        unsigned long long hold[2] = { 90210, 31337 };
        PONG_SetAiGenome(best_genome);
        for (int e = 0; e < 2; e++) {
            Ep ep;
            run_episodio(hold[e], level, e, &ep);
            devM += ep.dev; golM += ep.gol;
        }
        PONG_SetAiGenome(DEF_GEN);
        for (int e = 0; e < 2; e++) {
            Ep ep;
            run_episodio(hold[e], level, e, &ep);
            devD += ep.dev; golD += ep.gol;
        }
        float tM = devM / (devM + golM + 1.0f);
        float tD = devD / (devD + golD + 1.0f);
        printf("nivel %d: horneada dev=%.0f gol=%.0f (%.2f)  evolveda dev=%.0f gol=%.0f (%.2f)\n",
               level, devD, golD, tD, devM, golM, tM);
        devM = golM = devD = golD = 0.0f;
    }
    PONG_SetAiGenome(NULL);

    printf("\n-- mejor genoma (C literal, orden F/M/D) --\n");
    printf("static const float iaGenEvol[18] = {\n");
    for (int l = 0; l < 3; l++) {
        printf("    ");
        for (int k = 0; k < 6; k++)
            printf("%s%.1ff, ", k == 3 ? "" : "", best_genome[l * 6 + k]);
        printf("     /* %s */\n", l == 0 ? "facil" : l == 1 ? "medio" : "dificil");
    }
    printf("};\n");
    printf("fitness final (train) = %.1f  [F=%.1f M=%.1f D=%.1f]\n",
           bestFit, bestN[0], bestN[1], bestN[2]);
    printf("tasas train           = %.2f/%.2f/%.2f\n",
           bestT[0], bestT[1], bestT[2]);
    return 0;
}
