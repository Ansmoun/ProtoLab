// test_core.c — oraculo de Particulas (1): determinista, sin raylib.
#define _POSIX_C_SOURCE 199309L
#include "../../modulos/particles/src/rlpt.h"
#include <stdio.h>
#include <math.h>
#include <time.h>
#include <string.h>

static int checks, fails;
#define CHECK(cond) do { checks++; if (!(cond)) { fails++; \
    printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define FEQ(a,b) (fabs((double)(a)-(double)(b)) < 1e-3)

static double now_ms(void)
{
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static RLPT_Emitter base(float rate, float life)
{
    RLPT_Emitter e;
    memset(&e, 0, sizeof e);
    e.dir[0] = 1.0f;
    e.speed = 100.0f;
    e.rate = rate;
    e.life0 = e.life1 = life;
    e.maxLive = RLPT_MAX_PARTICLES;
    e.size0 = e.size1 = 4.0f;
    e.col0[0] = e.col0[1] = e.col0[2] = e.col0[3] = 1.0f;
    e.col1[0] = e.col1[1] = e.col1[2] = e.col1[3] = 1.0f;
    return e;
}

int main(void)
{
    // ---- spawn exacto por caudal + integracion exacta ----
    // rate 60/s, paso fijo 1/120: 2 pasos por Tick -> 1 particula por Tick.
    RLPT_Init(42u);
    RLPT_Emitter e = base(60.0f, 10.0f);
    int id = RLPT_AddEmitter(&e);
    CHECK(id == 0);
    RLPT_Tick(1.0f / 60.0f);
    CHECK(RLPT_LiveCount() == 1);          // paso 1: acc 0.5 no; paso 2: acc 1.0 -> 1 spawn
    const RLPT_Particle *a = RLPT_GetParticle(0);
    CHECK(a);
    // nacio en el paso 2 y se integro 1 vez: pos = 100 * 1/120
    CHECK(FEQ(a->pos[0], 100.0f / 120.0f));

    RLPT_Tick(1.0f / 60.0f);
    RLPT_Tick(1.0f / 60.0f);
    CHECK(RLPT_LiveCount() == 3);          // 1 spawn por Tick
    a = RLPT_GetParticle(0);
    // a nacio en el paso 2 y ha vivido 5 pasos: 5 * 100/120
    CHECK(FEQ(a->pos[0], 5.0f * 100.0f / 120.0f));
    const RLPT_Particle *b = RLPT_GetParticle(2);
    CHECK(b && FEQ(b->pos[0], 100.0f / 120.0f)); // la recien nacida solo 1 paso

    // ---- muerte por vida ----
    RLPT_Init(7u);
    e = base(120.0f, 0.1f);                 // 1 spawn por paso, vida 12 pasos
    id = RLPT_AddEmitter(&e);
    for (int i = 0; i < 12; i++) RLPT_Tick(1.0f / 60.0f);   // 24 pasos
    // vida 12 pasos: nacida en k muere en k+11 -> vivas las de pasos 14..24
    CHECK(RLPT_LiveCount() == 11);
    RLPT_Tick(1.0f / 60.0f);
    CHECK(RLPT_LiveCount() == 11);          // estado estacionario

    // ---- gravedad (semi-implicito: v primero, luego pos) ----
    RLPT_Init(9u);
    e = base(0.0f, 10.0f);
    e.burst = 1;
    e.speed = 0.0f;                         // cae desde el reposo
    e.dir[0] = 0.0f; e.dir[1] = 1.0f;
    e.gravity[1] = -100.0f;
    id = RLPT_AddEmitter(&e);
    RLPT_Burst(id);
    CHECK(RLPT_LiveCount() == 1);
    RLPT_Tick(1.0f / 60.0f);                // 2 pasos
    a = RLPT_GetParticle(0);
    // paso: v=-100/120=-0.8333, pos=v*dt=-0.006944; paso 2: v=-1.6667, pos=-0.020833
    CHECK(FEQ(a->vel[1], -100.0f * 2.0f / 120.0f));
    CHECK(FEQ(a->pos[1], -0.0208333));

    // ---- friccion exponencial (factor 1/(1+drag*dt)) ----
    RLPT_Init(11u);
    e = base(0.0f, 10.0f);
    e.burst = 1;
    e.drag = 2.0f;
    id = RLPT_AddEmitter(&e);
    RLPT_Burst(id);
    RLPT_Tick(1.0f / 60.0f);
    a = RLPT_GetParticle(0);
    float k = 1.0f / (1.0f + 2.0f / 120.0f);
    CHECK(FEQ(a->vel[0], 100.0f * k * k));

    // ---- curvas de vida: tamano y color lerp ----
    RLPT_Init(13u);
    e = base(0.0f, 2.0f);
    e.burst = 1;
    e.size0 = 2.0f; e.size1 = 8.0f;
    e.col0[0] = 1.0f; e.col0[2] = 0.0f;
    e.col1[0] = 0.0f; e.col1[2] = 1.0f;
    id = RLPT_AddEmitter(&e);
    RLPT_Burst(id);
    a = RLPT_GetParticle(0);
    float sz; float rgba[4];
    RLPT_ParticleSize(a, &sz);
    CHECK(FEQ(sz, 2.0f));                   // t=0 -> size0
    RLPT_ParticleColor(a, rgba);
    CHECK(FEQ(rgba[0], 1.0f) && FEQ(rgba[2], 0.0f));
    for (int i = 0; i < 60; i++) RLPT_Tick(1.0f / 60.0f);   // 1 s = mitad de vida
    a = RLPT_GetParticle(0);
    RLPT_ParticleSize(a, &sz);
    CHECK(FEQ(sz, 5.0f));                   // lerp exacto en t=0.5
    RLPT_ParticleColor(a, rgba);
    CHECK(FEQ(rgba[0], 0.5f) && FEQ(rgba[2], 0.5f));
    float t = RLPT_ParticleT(a);
    CHECK(FEQ(t, 0.5f));

    // ---- presupuesto global + escalera de calidad + descartes ----
    RLPT_Init(17u);
    RLPT_SetGlobalBudget(4);
    e = base(240.0f, 10.0f);
    id = RLPT_AddEmitter(&e);
    RLPT_Tick(1.0f / 6.0f);                 // 20 pasos x 2 = 40 intentos
    CHECK(RLPT_LiveCount() <= 4);
    CHECK(RLPT_Dropped() > 0);
    int dropped_hi = RLPT_Dropped();
    CHECK(RLPT_Dropped() >= dropped_hi);    // el contador solo crece
    // la calidad no mata las vivas: escalona los SPWNS nuevos (techo 4*0.5=2)
    RLPT_Init(18u);
    RLPT_SetGlobalBudget(8);
    RLPT_SetQuality(0);                     // 25%: techo efectivo 2
    e = base(240.0f, 10.0f);
    id = RLPT_AddEmitter(&e);
    RLPT_Tick(1.0f / 6.0f);
    CHECK(RLPT_LiveCount() <= 2);

    // ---- presupuesto por emisor (maxLive) ----
    RLPT_Init(19u);
    e = base(240.0f, 10.0f);
    e.maxLive = 8;
    id = RLPT_AddEmitter(&e);
    RLPT_Tick(1.0f / 6.0f);
    int own = 0;
    for (int i = 0; i < RLPT_ParticleCount(); i++)
        if (RLPT_GetParticle(i)->emitter == id) own++;
    CHECK(own <= 8);

    // ---- burst sin caudal ----
    RLPT_Init(23u);
    e = base(0.0f, 5.0f);
    e.burst = 10;
    id = RLPT_AddEmitter(&e);
    RLPT_Tick(1.0f / 60.0f);
    CHECK(RLPT_LiveCount() == 0);
    RLPT_Burst(id);
    CHECK(RLPT_LiveCount() == 10);

    // ---- caja de emision (area): offsets dentro de la semi-extens ----
    RLPT_Init(211u);
    e = base(0.0f, 5.0f);
    e.burst = 40;
    e.area[0] = 10.0f;                      // ±10 en x
    id = RLPT_AddEmitter(&e);
    RLPT_Burst(id);
    for (int i = 0; i < RLPT_ParticleCount(); i++) {
        float dx = RLPT_GetParticle(i)->pos[0];
        CHECK(dx >= -10.0f - 1e-4f && dx <= 10.0f + 1e-4f);
    }
    CHECK(RLPT_ParticleCount() == 40);

    // ---- RemoveEmitter: las vivas siguen, no nace mas ----
    RLPT_Init(29u);
    e = base(60.0f, 5.0f);
    id = RLPT_AddEmitter(&e);
    RLPT_Tick(1.0f / 6.0f);
    int vivas = RLPT_LiveCount();
    RLPT_RemoveEmitter(id);
    RLPT_Tick(1.0f / 6.0f);
    CHECK(RLPT_LiveCount() == vivas);       // sin nuevos spawns
    CHECK(RLPT_EmitterCount() == 0);

    // ---- determinismo: misma semilla -> estado identico ----
    float x1 = 0, x2 = 0;
    for (int run = 0; run < 2; run++) {
        RLPT_Init(99u);
        RLPT_Emitter d = base(180.0f, 3.0f);
        d.spread = 0.4f;
        d.speedJitter = 0.3f;
        int di = RLPT_AddEmitter(&d);
        (void)di;
        for (int i = 0; i < 30; i++) RLPT_Tick(1.0f / 60.0f);
        float sx = 0;
        for (int i = 0; i < RLPT_ParticleCount(); i++)
            sx += RLPT_GetParticle(i)->pos[0] + RLPT_GetParticle(i)->pos[1];
        if (run == 0) x1 = sx; else x2 = sx;
    }
    CHECK(FEQ(x1, x2));
    RLPT_Init(101u);
    RLPT_Emitter d = base(180.0f, 3.0f);
    d.spread = 0.4f; d.speedJitter = 0.3f;
    RLPT_AddEmitter(&d);
    for (int i = 0; i < 30; i++) RLPT_Tick(1.0f / 60.0f);
    float x3 = 0;
    for (int i = 0; i < RLPT_ParticleCount(); i++)
        x3 += RLPT_GetParticle(i)->pos[0] + RLPT_GetParticle(i)->pos[1];
    CHECK(!FEQ(x1, x3));                    // semilla distinta -> distinto mundo

    // ---- limites ----
    RLPT_Init(31u);
    CHECK(RLPT_AddEmitter(NULL) == -1);
    CHECK(RLPT_GetParticle(-1) == NULL);
    CHECK(RLPT_GetParticle(999) == NULL);
    RLPT_Emitter full = base(0.0f, 1.0f);
    for (int i = 0; i < RLPT_MAX_EMITTERS; i++) CHECK(RLPT_AddEmitter(&full) == i);
    CHECK(RLPT_AddEmitter(&full) == -1);

    // ---- presupuesto de coste: <= 0.05 ms con 256 vivas y 4 emisores ----
    RLPT_Init(37u);
    for (int i = 0; i < 4; i++) {
        RLPT_Emitter c = base(30.0f, 4.0f);
        c.dir[0] = 0.0f; c.dir[1] = 1.0f;
        c.spread = 0.5f;
        c.gravity[1] = -60.0f;
        c.drag = 0.4f;
        c.size0 = 3.0f; c.size1 = 1.0f;
        c.maxLive = 64;
        int ci = RLPT_AddEmitter(&c);
        (void)ci;
    }
    // llena hasta ~256 vivas
    for (int i = 0; i < 120; i++) RLPT_Tick(1.0f / 60.0f);
    int vivas4 = RLPT_LiveCount();
    CHECK(vivas4 >= 200);
    const int N = 2000;
    double t0 = now_ms();
    for (int i = 0; i < N; i++) RLPT_Tick(1.0f / 60.0f);
    double per = (now_ms() - t0) / N;
    printf("coste Tick: %.6f ms con %d vivas (contrato <= 0.05)\n", per, vivas4);
    CHECK(per <= 0.05);

    printf("\n%d/%d checks en verde\n", checks - fails, checks);
    return fails ? 1 : 0;
}
