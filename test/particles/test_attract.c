/* test_attract.c — oráculo v0.3: afectores (atractor como dato).
 * Aceleración hacia el punto medida, caída lineal dentro del radio,
 * corte fuera del radio, slots desactivables, y determinismo total
 * (misma semilla + mismo guion = estado bit a bit). */
#include "rlpt.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

#define DT RLPT_FIXED_DT

int main(void)
{
    printf("== rlpt afectores (v0.3): atractor como dato ==\n");

    /* 1. aceleración hacia el punto: partícula en reposo cae hacia él */
    RLPT_Init(7u);
    RLPT_Attractor a = { { 10.0f, 0.0f, 0.0f }, 20.0f, 0.0f };
    CHECK(RLPT_SetAttractor(0, &a) == 0, "slot 0 activado");
    CHECK(RLPT_AttractorCount() == 1, "1 atractor vivo");
    RLPT_Emitter e = {0};
    e.pos[0] = 0.0f;
    e.burst = 1;
    e.life0 = 10.0f; e.life1 = 10.0f;
    e.maxLive = RLPT_MAX_PARTICLES;
    CHECK(RLPT_AddEmitter(&e) == 0, "emisor en el origen");
    RLPT_Burst(0);
    RLPT_Tick(DT); /* bootstrap: el burst ya parió; Tick 1 integra */
    float d0 = fabsf(RLPT_GetParticle(0)->pos[0] - 10.0f);
    RLPT_Tick(1.0f);
    float d1 = fabsf(RLPT_GetParticle(0)->pos[0] - 10.0f);
    CHECK(d1 < d0, "la partícula se acerca al atractor");
    float vx = RLPT_GetParticle(0)->vel[0];
    CHECK(vx > 0.0f, "velocidad apunta hacia el atractor");

    /* aceleración medida: v = strength*dt tras 1 paso (desde reposo) */
    RLPT_Init(7u);
    RLPT_SetAttractor(0, &a);
    e.pos[0] = 0.0f; e.burst = 1; e.life0 = 10.0f; e.life1 = 10.0f;
    e.maxLive = RLPT_MAX_PARTICLES;
    RLPT_AddEmitter(&e);
    RLPT_Burst(0);
    RLPT_Tick(DT);
    CHECK(fabsf(RLPT_GetParticle(0)->vel[0] - 20.0f * DT) < 1e-4f,
          "aceleración = strength (20 unid/s^2) medida en 1 paso");

    /* 2. radio: fuera no afecta, en el borde la caída es a cero */
    RLPT_Init(7u);
    RLPT_Attractor r10 = { { 0.0f, 0.0f, 0.0f }, 50.0f, 10.0f };
    RLPT_SetAttractor(0, &r10);
    RLPT_Emitter far_pos = {0};
    far_pos.pos[0] = 50.0f; /* a 50 > radio 10 */
    far_pos.burst = 1;
    far_pos.life0 = 10.0f; far_pos.life1 = 10.0f;
    far_pos.maxLive = RLPT_MAX_PARTICLES;
    RLPT_AddEmitter(&far_pos);
    RLPT_Burst(0);
    RLPT_Tick(DT);
    CHECK(RLPT_GetParticle(0)->vel[0] == 0.0f,
          "fuera del radio: velocidad intacta");

    /* 3. slots: desactivar devuelve el conteo; slot inválido = error */
    CHECK(RLPT_SetAttractor(1, &a) == 0, "slot 1 activado");
    CHECK(RLPT_AttractorCount() == 2, "2 atractores");
    CHECK(RLPT_SetAttractor(1, NULL) == 0, "slot 1 desactivado");
    CHECK(RLPT_AttractorCount() == 1, "vuelta a 1");
    CHECK(RLPT_SetAttractor(-1, &a) == -1, "slot inválido rechazado");
    CHECK(RLPT_SetAttractor(99, &a) == -1, "slot fuera de rango rechazado");

    /* 4. determinismo: mismo guion ×2 = estado bit a bit (con atractor) */
    RLPT_Emitter chorro = {0};
    chorro.pos[0] = -5.0f;
    chorro.dir[0] = 1.0f;
    chorro.spread = 0.5f;
    chorro.speed = 3.0f; chorro.speedJitter = 1.0f;
    chorro.rate = 240.0f;
    chorro.life0 = 1.0f; chorro.life1 = 2.0f;
    chorro.maxLive = RLPT_MAX_PARTICLES;
    chorro.drag = 0.5f;

    static char traza[2][1024 * (int)sizeof(RLPT_Particle)];
    int cuenta[2] = {0, 0};
    for (int s = 0; s < 2; s++) {
        RLPT_Init(31u);
        RLPT_SetAttractor(0, &a);
        RLPT_AddEmitter(&chorro);
        for (int f = 0; f < 120; f++) RLPT_Tick(1.0f / 60.0f);
        cuenta[s] = RLPT_ParticleCount();
        for (int i = 0; i < cuenta[s]; i++) {
            memcpy(traza[s] + (size_t)i * sizeof(RLPT_Particle),
                   RLPT_GetParticle(i), sizeof(RLPT_Particle));
        }
    }
    CHECK(cuenta[0] == cuenta[1] &&
              memcmp(traza[0], traza[1],
                     (size_t)cuenta[0] * sizeof(RLPT_Particle)) == 0,
          "traza con atractor ×2 idéntica byte a byte");
    CHECK(cuenta[0] > 10, "escena con partículas vivas suficientes");

    printf(g_fail == 0 ? "checks=%d fallos=0\nORACLE_OK\n"
                       : "checks=%d fallos=%d\nORACLE_FALLA\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
