#define _POSIX_C_SOURCE 199309L

/* demo_gvfx_f0 — demo headless de gvfx F0 (OMEGA).
 *
 * GUION que MUESTRA el sistema funcionando (no un cartel):
 *   1. una impact zone: 3 decals escalonados + flash de impacto + trail
 *      del proyectil — todo como DATOS (recuento exacto)
 *   2. el fade SE VE en los datos: alpha decrece con la fórmula canónica
 *      y la intensidad del flash es cuadrática
 *   3. expiración: a ttl exacto muere (borde cerrado) y los que siguen
 *      conservan su orden de inserción (compactación estable)
 *   4. trail FIFO: al llenarse el anillo el punto más viejo muere y el
 *      más viejo vivo es el más tenue
 *   5. determinismo ×2: la misma secuencia ×2 = vistas byte a byte
 *   6. coste: Tick casa llena dentro del presupuesto
 *
 * make f0demo && build/demo_gvfx_f0   (EXIT 0 = demo en verde)
 */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gvfx.h"

static int g_phases_ok;
static int g_phases_total;

static void phase(const char* name, bool ok) {
    g_phases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (ok) g_phases_ok++;
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

int main(void) {
    printf("== gvfx F0 — demo headless ==\n");

    /* 1. impact zone como datos */
    GVFx fx;
    GV_Init(&fx);
    float n[3] = {0, 1, 0};
    for (int i = 0; i < 3; i++) {
        float p[3] = {(float)i * 0.3f, 0.f, 0.f};
        GV_Decal(&fx, p, n, 0.5f - (float)i * 0.1f, 0x333333FFu,
                 1.f - (float)i * 0.2f);
    }
    float ip[3] = {0.3f, 0.f, 0.f};
    GV_Flash(&fx, ip, 1.5f, 0xFFFF88FFu, 0.4f);
    for (int k = 0; k < 5; k++) {
        float tp[3] = {0.3f, (float)k * 0.5f, 0.f};
        GV_TrailPoint(&fx, 42u, tp, 1.5f);
    }
    GVView v;
    GV_View(&fx, &v);
    phase("1. impact zone (3 decals + flash + trail) como datos",
         v.nDecals == 3 && v.nFlashes == 1 && v.nTrails == 1 &&
             v.trails[0].nPts == 5);

    /* 2. el fade se ve en los datos */
    bool ok2 = true;
    for (uint32_t i = 0; i < v.nDecals; i++) {
        float age = (float)i * 0.1f; /* nadie ha hecho tick: age 0 */
        (void)age;
        ok2 = ok2 && v.decals[i].alpha == 1.f;
    }
    GV_Tick(&fx, 0.2f);
    GV_View(&fx, &v);
    ok2 = ok2 && fabsf(v.decals[0].alpha - 0.8f) < 1e-6f &&
          fabsf(v.decals[1].alpha - 0.75f) < 1e-6f &&
          fabsf(v.decals[2].alpha - 0.6666667f) < 1e-5f &&
          fabsf(v.flashes[0].intensity - 0.25f) < 1e-6f;
    printf("   edad 0.2: alphas %.3f/%.3f/%.3f, flash %.3f\n",
           v.decals[0].alpha, v.decals[1].alpha, v.decals[2].alpha,
           v.flashes[0].intensity);
    phase("2. fade canónico visible (alpha 1-edad/ttl, flash ^2)", ok2);

    /* 3. expiración con orden estable */
    GV_Tick(&fx, 0.2f); /* el decal 2 (ttl 0.6) muere a edad exacta 0.6? no:
                           su ttl es 0.6, edad 0.4 aún vivo */
    GV_Tick(&fx, 0.2f); /* edad 0.6: muere el decal 2 */
    GV_View(&fx, &v);
    bool ok3 = v.nDecals == 2 && v.decals[0].pos[0] == 0.f &&
               v.decals[1].pos[0] == 0.3f;
    phase("3. expiración ttl exacto + orden estable", ok3);

    /* 4. trail FIFO */
    GVFx fx2;
    GV_Init(&fx2);
    for (int k = 0; k < GV_TRAIL_POINTS + 3; k++) {
        float tp[3] = {(float)k, 0, 0};
        GV_TrailPoint(&fx2, 7u, tp, 10.f);
    }
    GV_View(&fx2, &v);
    bool ok4 = v.nTrails == 1 && v.trails[0].nPts == GV_TRAIL_POINTS &&
               v.trails[0].pts[0][0] == 3.f &&
               v.trails[0].alphas[0] <= v.trails[0].alphas[1] &&
               v.trails[0].alphas[GV_TRAIL_POINTS - 1] == 1.f;
    phase("4. trail FIFO: el más viejo muere y es el más tenue", ok4);

    /* 5. determinismo ×2 */
    GVFx fxa, fxb;
    GV_Init(&fxa);
    GV_Init(&fxb);
    uint32_t s = 0x47564658u;
    for (int i = 0; i < 300; i++) {
        s = s * 1664525u + 1013904223u;
        float p[3] = {(float)(s % 100) / 50.f - 1.f,
                      (float)((s >> 8) % 100) / 50.f - 1.f,
                      (float)((s >> 16) % 100) / 50.f - 1.f};
        switch (i % 3) {
        case 0:
            GV_Decal(&fxa, p, n, 0.5f, (GVColor)s, 0.5f);
            GV_Decal(&fxb, p, n, 0.5f, (GVColor)s, 0.5f);
            break;
        case 1:
            GV_Flash(&fxa, p, 1.f, (GVColor)s, 0.3f);
            GV_Flash(&fxb, p, 1.f, (GVColor)s, 0.3f);
            break;
        default:
            GV_TrailPoint(&fxa, (uint32_t)i % 8u, p, 0.8f);
            GV_TrailPoint(&fxb, (uint32_t)i % 8u, p, 0.8f);
        }
        if (i % 5 == 4) {
            float dt = (float)(s % 7) / 100.f;
            GV_Tick(&fxa, dt);
            GV_Tick(&fxb, dt);
        }
    }
    GVView va, vb;
    GV_View(&fxa, &va);
    GV_View(&fxb, &vb);
    phase("5. determinismo ×2 byte a byte",
         memcmp(&va, &vb, sizeof va) == 0 && va.nDecals > 0);

    /* 6. presupuesto: Tick casa llena ≤ 0.05 ms */
    GVFx full;
    GV_Init(&full);
    float p[3] = {0.5f, 1.f, -0.25f};
    for (uint32_t i = 0; i < GV_MAX_DECALS; i++) {
        float q[3] = {(float)i * 0.001f, 0, 0};
        GV_Decal(&full, q, n, 0.5f, 1u, 2.f);
    }
    for (uint32_t i = 0; i < GV_MAX_FLASHES; i++)
        GV_Flash(&full, p, 2.f, 1u, 1.f);
    for (uint32_t i = 0; i < GV_MAX_TRAILS; i++)
        for (uint32_t k = 0; k < GV_TRAIL_POINTS; k++) {
            float q[3] = {(float)k, (float)i, 0.f};
            GV_TrailPoint(&full, 1000u + i, q, 2.f);
        }
    double t0 = now_ms();
    for (int i = 0; i < 500; i++) GV_Tick(&full, 0.001f);
    double tickMs = (now_ms() - t0) / 500.0;
    printf("   presupuesto: Tick casa llena = %.5f ms (<= 0.05)\n", tickMs);
    phase("6. Tick casa llena en presupuesto", tickMs <= 0.05);

    printf("== %d/%d fases DEMO_OK ==\n", g_phases_ok, g_phases_total);
    return g_phases_ok == g_phases_total ? 0 : 1;
}
