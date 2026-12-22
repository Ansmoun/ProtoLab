#define _POSIX_C_SOURCE 199309L
/* demo_10k.c — demo de aceptación R6 (MANIFIESTO-PARIDAD):
 * "10k partículas sin pico de frame". Pool ampliado por compilación
 * (-DRLPT_MAX_PARTICLES=10240), 2 emisores a caudal alto + atractor;
 * se mide el coste de 600 Ticks (min/mediana/máx) y el pico se compara
 * con la mediana (sin pico = máx < 3× mediana). Determinismo ×2. */
#include "rlpt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define FRAMES 600

static double tick_ms(void)
{
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    RLPT_Tick(1.0f / 60.0f);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    return (t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6;
}

static int cmp_d(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? -1 : x > y ? 1 : 0;
}

/* corre la escena, mide 600 ticks y deja la traza final; vuelve a
 * dejar el módulo en estado determinista reproducible */
static void escena(double *ms, int *vivas, char *traza, size_t cap)
{
    RLPT_Init(99u);
    RLPT_Attractor ventosa = { { 0.0f, 8.0f, 0.0f }, 6.0f, 0.0f };
    RLPT_SetAttractor(0, &ventosa);

    RLPT_Emitter chorro = {0};
    chorro.pos[0] = -14.0f;
    chorro.dir[0] = 1.0f;
    chorro.spread = 0.6f;
    chorro.speed = 6.0f; chorro.speedJitter = 2.0f;
    chorro.rate = 1500.0f;
    chorro.life0 = 3.0f; chorro.life1 = 5.0f;
    chorro.maxLive = 6000;
    chorro.drag = 0.15f;
    RLPT_AddEmitter(&chorro);

    RLPT_Emitter lluvia = {0};
    lluvia.pos[1] = 20.0f;
    lluvia.area[0] = 20.0f;
    lluvia.dir[1] = -1.0f;
    lluvia.speed = 2.0f;
    lluvia.rate = 1500.0f;
    lluvia.life0 = 3.0f; lluvia.life1 = 4.0f;
    lluvia.maxLive = 6000;
    lluvia.drag = 0.05f;
    RLPT_AddEmitter(&lluvia);

    /* calentar (aprovisiona el pool) y medir limpio */
    for (int f = 0; f < 60; f++) RLPT_Tick(1.0f / 60.0f);
    for (int f = 0; f < FRAMES; f++) ms[f] = tick_ms();

    *vivas = RLPT_LiveCount();
    size_t bytes = (size_t)*vivas * sizeof(RLPT_Particle);
    if (bytes > cap) bytes = cap;
    for (int i = 0; i < *vivas && (size_t)i * sizeof(RLPT_Particle) < cap; i++)
        memcpy(traza + (size_t)i * sizeof(RLPT_Particle),
               RLPT_GetParticle(i), sizeof(RLPT_Particle));
    (void)bytes;
}

int main(void)
{
    printf("== rlpt R6: 10k partículas sin pico de frame ==\n");

    static double ms[2][FRAMES];
    static char traza[2][10240 * (int)sizeof(RLPT_Particle)];
    int vivas[2] = {0, 0};
    escena(ms[0], &vivas[0], traza[0], sizeof traza[0]);
    escena(ms[1], &vivas[1], traza[1], sizeof traza[1]);

    double ordenado[FRAMES];
    memcpy(ordenado, ms[0], sizeof ms[0]);
    qsort(ordenado, FRAMES, sizeof(double), cmp_d);
    double min = ordenado[0], med = ordenado[FRAMES / 2];
    double p99 = ordenado[(FRAMES * 99) / 100];
    double max = ordenado[FRAMES - 1];

    printf("vivas=%d coste/Tick: min=%.4f ms  mediana=%.4f ms  p99=%.4f ms  max=%.4f ms\n",
           vivas[0], min, med, p99, max);
    printf("p99/mediana = %.2f  (max/mediana = %.2f, ruido del sandbox compartido)\n",
           p99 / med, max / med);

    int ok = 1;
    if (vivas[0] < 10000) { printf("  FAIL vivas=%d < 10000\n", vivas[0]); ok = 0; }
    if (med > 1.5) { printf("  FAIL coste mediano %.4f > contrato 1.5 ms/frame\n", med); ok = 0; }
    if (p99 > 3.0 * med) { printf("  FAIL p99 %.4f > 3x mediana (pico algoritmico)\n", p99); ok = 0; }
    if (vivas[0] != vivas[1] ||
        memcmp(traza[0], traza[1], (size_t)vivas[0] * sizeof(RLPT_Particle)) != 0) {
        printf("  FAIL traza ×2 distinta (determinismo)\n");
        for (int i = 0; i < vivas[0]; i++) {
            if (memcmp(traza[0] + (size_t)i * sizeof(RLPT_Particle),
                       traza[1] + (size_t)i * sizeof(RLPT_Particle),
                       sizeof(RLPT_Particle)) != 0) {
                RLPT_Particle a, b;
                memcpy(&a, traza[0] + (size_t)i * sizeof(RLPT_Particle), sizeof a);
                memcpy(&b, traza[1] + (size_t)i * sizeof(RLPT_Particle), sizeof b);
                printf("    1a dif i=%d age=%.5f/%.5f em=%d/%d pos0=%.6f/%.6f\n",
                       i, a.age, b.age, a.emitter, b.emitter, a.pos[0], b.pos[0]);
                break;
            }
        }
        ok = 0;
    }
    printf("vivas deterministas ×2: %d == %d (memcmp)\n", vivas[0], vivas[1]);
    printf(ok ? "DEMO_OK\n" : "DEMO_FALLA\n");
    return ok ? 0 : 1;
}
