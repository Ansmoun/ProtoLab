/* test_gvfx_f0 — oráculo F0 de gvfx (gtest, la casa).
 *
 * Contrato: docs/DISENO.md. La casa:
 *   - H2: la misma secuencia Add/Tick produce vistas BIT A BIT idénticas
 *     (gemelos memcmp + golden del digest)
 *   - errores como valores: -1 SIN efecto parcial (digest de la vista
 *     idéntico tras el rechazo)
 *   - compactación ESTABLE: los supervivientes conservan orden (ids
 *     internos vivos no cambian — lección texturas)
 *   - fade con fórmula canónica repetida por el oráculo
 *   - fuzz 20k con modelo espejo por iteración
 *   - presupuesto GT_Budget (Tick/View/Add casa llena)
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../modulos/gvfx/src/gvfx.h"
#include "gtest.h"

/* fórmula canónica de la vista, repetida aquí (debe ser LA MISMA) */
static float fade_canonico(float age, float ttl)
{
    float f = 1.f - age / ttl;
    return f < 0.f ? 0.f : f;
}

static uint64_t digest_vista(const GVView* v)
{
    uint64_t h = 1469598103934665603ull;
    const unsigned char* b = (const unsigned char*)v;
    for (size_t i = 0; i < sizeof *v; i++) {
        h ^= b[i];
        h *= 1099511628211ull;
    }
    return h;
}

static void llena_casa(GVFx* fx)
{
    float p[3] = {0.5f, 1.f, -0.25f}, n[3] = {0.f, 1.f, 0.f};
    for (uint32_t i = 0; i < GV_MAX_DECALS; i++) {
        float q[3] = {(float)i * 0.001f, 0.f, 0.f};
        GV_Decal(fx, q, n, 0.5f, 0xFF0000FFu, 1.f + (float)i * 0.001f);
    }
    for (uint32_t i = 0; i < GV_MAX_FLASHES; i++)
        GV_Flash(fx, p, 2.f + (float)i, 0x00FF00FFu, 0.5f);
    for (uint32_t i = 0; i < GV_MAX_TRAILS; i++)
        for (uint32_t k = 0; k < GV_TRAIL_POINTS; k++) {
            float q[3] = {(float)k, (float)i, 0.f};
            GV_TrailPoint(fx, 1000u + i, q, 2.f);
        }
}

static int fase_basica(GTTester* t)
{
    GVFx fx;
    GT_CheckEqI64(t, GV_Init(&fx), 0, "init");
    GT_CheckEqI64(t, GV_Init(NULL), -1, "init NULL");

    float p[3] = {0.f, 0.f, 0.f}, n[3] = {0.f, 1.f, 0.f};
    GT_CheckEqI64(t, GV_Decal(&fx, p, n, 1.f, 0xFFFFFFFFu, 1.f), 0,
                  "decal ok");
    GT_CheckEqI64(t, GV_Flash(&fx, p, 2.f, 0xFF00FFFFu, 1.f), 0,
                  "flash ok");
    GT_CheckEqI64(t, GV_TrailPoint(&fx, 7u, p, 1.f), 0, "trail ok");

    GVView v;
    GV_View(&fx, &v);
    GT_CheckEqU64(t, v.nDecals, 1, "1 decal");
    GT_CheckEqU64(t, v.nFlashes, 1, "1 flash");
    GT_CheckEqU64(t, v.nTrails, 1, "1 trail");
    GT_CheckEqU64(t, v.trails[0].nPts, 1, "trail con 1 punto");
    GT_CheckEqU64(t, v.trails[0].id, 7u, "id del trail");
    GT_Check(t, fabsf(v.decals[0].alpha - 1.f) == 0.f, "alpha inicial = 1");
    GT_Check(t, fabsf(v.flashes[0].intensidad - 1.f) == 0.f,
             "intensidad inicial = 1");

    /* fade: a mitad de vida alpha 0.5, flash 0.25 (fórmula canónica) */
    GT_CheckEqI64(t, GV_Tick(&fx, 0.5f), 0, "tick 0.5");
    GV_View(&fx, &v);
    GT_Check(t, fabsf(v.decals[0].alpha - fade_canonico(0.5f, 1.f)) == 0.f,
             "alpha decal = fórmula canónica");
    GT_Check(t, fabsf(v.flashes[0].intensidad - 0.25f) == 0.f,
             "intensidad flash = (1-edad/ttl)^2");

    /* expiración exacta: edad == ttl muere (borde cerrado) */
    GT_CheckEqI64(t, GV_Tick(&fx, 0.25f), 0, "tick 0.25");
    GV_View(&fx, &v);
    GT_Check(t, fabsf(v.flashes[0].intensidad - 0.0625f) == 0.f,
             "intensidad flash a edad 0.75 = 0.25^2");
    GT_CheckEqI64(t, GV_Tick(&fx, 0.25f), 0, "tick 0.25 final");
    GV_View(&fx, &v);
    GT_CheckEqU64(t, v.nDecals, 0, "decal muere a edad == ttl");

    /* errores SIN efecto parcial */
    GVFx fx2;
    GV_Init(&fx2);
    GV_Decal(&fx2, p, n, 1.f, 1u, 1.f);
    GVView v2;
    GV_View(&fx2, &v2);
    uint64_t d0 = digest_vista(&v2);
    float nula[3] = {NAN, 0, 0};
    GT_CheckEqI64(t, GV_Decal(&fx2, p, n, 0.f, 1u, 1.f), -1, "size 0");
    GT_CheckEqI64(t, GV_Decal(&fx2, p, n, 1.f, 1u, 0.f), -1, "ttl 0");
    GT_CheckEqI64(t, GV_Decal(&fx2, p, nula, 1.f, 1u, 1.f), -1, "normal NaN");
    GT_CheckEqI64(t, GV_Decal(NULL, p, n, 1.f, 1u, 1.f), -1, "fx NULL");
    GT_CheckEqI64(t, GV_Flash(&fx2, p, -1.f, 1u, 1.f), -1, "radio neg");
    GT_CheckEqI64(t, GV_TrailPoint(&fx2, 1u, p, -2.f), -1, "ttl trail neg");
    GT_CheckEqI64(t, GV_Tick(&fx2, -0.1f), -1, "dt negativo");
    GT_CheckEqI64(t, GV_Tick(NULL, 0.1f), -1, "tick NULL");
    GV_View(&fx2, &v2);
    GT_Check(t, digest_vista(&v2) == d0,
             "rechazos SIN efecto parcial (digest idéntico)");

    /* techos exactos */
    GVFx fx3;
    GV_Init(&fx3);
    for (uint32_t i = 0; i < GV_MAX_DECALS; i++) {
        float q[3] = {0, 0, 0};
        GT_CheckEqI64(t, GV_Decal(&fx3, q, n, 1.f, 1u, 1.f), 0, "decal llena");
    }
    GT_CheckEqI64(t, GV_Decal(&fx3, p, n, 1.f, 1u, 1.f), -1,
                  "decal 1025 = -1");
    for (uint32_t i = 0; i < GV_MAX_FLASHES; i++) {
        float q[3] = {0, 0, 0};
        GV_Flash(&fx3, q, 1.f, 1u, 1.f);
    }
    GT_CheckEqI64(t, GV_Flash(&fx3, p, 1.f, 1u, 1.f), -1, "flash 65 = -1");
    for (uint32_t i = 0; i < GV_MAX_TRAILS; i++)
        GV_TrailPoint(&fx3, 5000u + i, p, 1.f);
    GT_CheckEqI64(t, GV_TrailPoint(&fx3, 9999u, p, 1.f), -1,
                  "trail 65 = -1");
    for (uint32_t k = 1; k < GV_TRAIL_POINTS; k++)
        GT_CheckEqI64(t, GV_TrailPoint(&fx3, 5000u, p, 1.f), 0,
                      "anillo hasta lleno");
    GT_CheckEqI64(t, GV_TrailPoint(&fx3, 5000u, p, 1.f), 0,
                  "anillo lleno: el más viejo muere (FIFO), no -1");
    GV_View(&fx3, &v);
    GT_CheckEqU64(t, v.trails[0].nPts, GV_TRAIL_POINTS, "anillo sigue lleno");
    GT_Check(t, v.trails[0].alphas[0] <= v.trails[0].alphas[1],
             "el más viejo es el más tenue");

    /* Clear vuelve a vacío y no rebobina ids */
    GV_Clear(&fx3);
    GV_View(&fx3, &v);
    GT_CheckEqU64(t, v.nDecals, 0, "clear: sin decals");
    GT_CheckEqU64(t, v.nTrails, 0, "clear: sin trails");
    return 0;
}

static int fase_compactacion(GTTester* t)
{
    /* ORDEN ESTABLE: expirar intercalados y verificar que los
     * supervivientes conservan el orden relativo de inserción */
    GVFx fx;
    GV_Init(&fx);
    float n[3] = {0, 1, 0};
    /* ttls escalonados: mueren 1, 3, 5 primero; 0,2,4,6,7 sobreviven */
    float ttls[8] = {9.f, 0.5f, 9.f, 1.5f, 9.f, 2.5f, 9.f, 9.f};
    for (int i = 0; i < 8; i++) {
        float p[3] = {(float)i, 0, 0};
        GV_Decal(&fx, p, n, 1.f, (GVColor)i, ttls[i]);
    }
    GV_Tick(&fx, 0.5f); /* mueren el 1 (0.5) y el 3 (1.5>0.5 vivo) */
    GV_Tick(&fx, 0.5f); /* muere el 3 (1.5) */
    GV_Tick(&fx, 1.5f); /* muere el 5 (2.5) */
    GVView v;
    GV_View(&fx, &v);
    GT_CheckEqU64(t, v.nDecals, 5, "supervivientes: 0,2,4,6,7");
    {
        float want[5] = {0.f, 2.f, 4.f, 6.f, 7.f};
        for (uint32_t i = 0; i < 5; i++)
            GT_Check(t, v.decals[i].pos[0] == want[i],
                     "orden de inserción preservado (pos %u = %.1f)", i,
                     v.decals[i].pos[0]);
    }
    return 0;
}

static int fase_gemelos(GTTester* t)
{
    /* H2: dos instancias, misma secuencia → vistas memcmp idénticas */
    GVFx a, b;
    GV_Init(&a);
    GV_Init(&b);
    uint32_t s = 0x47564658u;
    float n[3] = {0, 1, 0};
    for (int i = 0; i < 200; i++) {
        s = s * 1664525u + 1013904223u;
        float p[3] = {(float)(s % 100) / 50.f - 1.f,
                      (float)((s >> 8) % 100) / 50.f - 1.f,
                      (float)((s >> 16) % 100) / 50.f - 1.f};
        switch (i % 3) {
        case 0:
            GV_Decal(&a, p, n, 0.5f, (GVColor)s, 0.5f + (float)(s % 100) / 100.f);
            GV_Decal(&b, p, n, 0.5f, (GVColor)s,
                     0.5f + (float)(s % 100) / 100.f);
            break;
        case 1:
            GV_Flash(&a, p, 1.f, (GVColor)s, 0.25f);
            GV_Flash(&b, p, 1.f, (GVColor)s, 0.25f);
            break;
        default:
            GV_TrailPoint(&a, (uint32_t)i % 16u, p, 0.75f);
            GV_TrailPoint(&b, (uint32_t)i % 16u, p, 0.75f);
        }
        if (i % 7 == 6) {
            float dt = (float)(s % 5) / 100.f;
            GV_Tick(&a, dt);
            GV_Tick(&b, dt);
        }
    }
    GVView va, vb;
    GV_View(&a, &va);
    GV_View(&b, &vb);
    GT_Check(t, memcmp(&va, &vb, sizeof va) == 0,
             "gemelos H2: vistas memcmp idénticas");
    GT_Check(t, va.nDecals > 0 && va.nTrails > 0, "gemelos con sustancia");

    /* golden del digest */
    char golden[32];
    snprintf(golden, sizeof golden, "%016llx",
             (unsigned long long)digest_vista(&va));
    GT_Golden(t, "../../test/gvfx/golden/gvfx_digest_v1.txt", golden, strlen(golden));
    return 0;
}

/* ---- fuzz 20k: modelo espejo por iteración ------------------------------ */

typedef struct {
    GVFx fx;
    GVView v;
    /* espejo */
    struct {
        float ttl;
        float age;
        float x, y, z;
        uint32_t color;
    } mdec[GV_MAX_DECALS];
    uint32_t mndec;
    struct {
        float ttl, age, radio, x, y, z;
    } mfld[GV_MAX_FLASHES];
    uint32_t mnfld;
} FzCtx;

static int fz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    FzCtx* z = (FzCtx*)ud;
    float fx = (float)(a % 200) / 100.f - 1.f;
    float fy = (float)(b % 200) / 100.f - 1.f;
    float fz = (float)((a + b) % 200) / 100.f - 1.f;
    float p[3] = {fx, fy, fz};
    float n[3] = {0.f, 1.f, 0.f};
    switch (caso % 4) {
    case 0: { /* decal + espejo */
        float ttl = 0.1f + (float)(b % 100) / 100.f;
        int rc = GV_Decal(&z->fx, p, n, 0.5f, a, ttl);
        if (z->mndec < GV_MAX_DECALS) {
            if (rc != 0) return 1;
            z->mdec[z->mndec].ttl = ttl;
            z->mdec[z->mndec].age = 0.f;
            z->mdec[z->mndec].x = fx;
            z->mdec[z->mndec].y = fy;
            z->mdec[z->mndec].z = fz;
            z->mdec[z->mndec].color = a;
            z->mndec++;
        } else if (rc != -1)
            return 2;
        break;
    }
    case 1: { /* flash + espejo */
        float ttl = 0.1f + (float)(a % 100) / 100.f;
        int rc = GV_Flash(&z->fx, p, 1.f, b, ttl);
        if (z->mnfld < GV_MAX_FLASHES) {
            if (rc != 0) return 3;
            z->mfld[z->mnfld].ttl = ttl;
            z->mfld[z->mnfld].age = 0.f;
            z->mfld[z->mnfld].radio = 1.f;
            z->mfld[z->mnfld].x = fx;
            z->mfld[z->mnfld].y = fy;
            z->mfld[z->mnfld].z = fz;
            z->mnfld++;
        } else if (rc != -1)
            return 4;
        break;
    }
    case 2: { /* tick + espejo de edades + counts */
        float dt = (float)(a % 30) / 100.f;
        if (GV_Tick(&z->fx, dt) != 0) return 5;
        uint32_t wd = 0;
        for (uint32_t i = 0; i < z->mndec; i++) {
            z->mdec[i].age += dt;
            if (z->mdec[i].age < z->mdec[i].ttl)
                z->mdec[wd++] = z->mdec[i];
        }
        z->mndec = wd;
        uint32_t wf = 0;
        for (uint32_t i = 0; i < z->mnfld; i++) {
            z->mfld[i].age += dt;
            if (z->mfld[i].age < z->mfld[i].ttl) z->mfld[wf++] = z->mfld[i];
        }
        z->mnfld = wf;
        break;
    }
    default: { /* vista contra espejo */
        GV_View(&z->fx, &z->v);
        if (z->v.nDecals != z->mndec) return 6;
        for (uint32_t i = 0; i < z->mndec; i++) {
            if (z->v.decals[i].pos[0] != z->mdec[i].x ||
                z->v.decals[i].color != z->mdec[i].color)
                return 7;
            float f = 1.f - z->mdec[i].age / z->mdec[i].ttl;
            if (f < 0.f) f = 0.f;
            if (z->v.decals[i].alpha != f) return 8;
        }
        if (z->v.nFlashes != z->mnfld) return 9;
        break;
    }
    }
    return 0;
}

static int fase_fuzz(GTTester* t)
{
    FzCtx* z = calloc(1, sizeof(FzCtx));
    GV_Init(&z->fx);
    GT_Fuzz(t, "gvfx-f0-fuzz", 0x47564658u, 20000u, fz_op, z);
    free(z);
    return 0;
}

/* ---- presupuesto -------------------------------------------------------- */

static int fase_presupuesto(GTTester* t)
{
#ifdef __SANITIZE_ADDRESS__
    const double factor = 4.0;
#else
    const double factor = 1.0;
#endif
    GVFx fx;
    GV_Init(&fx);
    llena_casa(&fx);

    const int N = 500;
    double t0 = GT_NowMs();
    for (int i = 0; i < N; i++) GV_Tick(&fx, 0.001f);
    double tickMs = (GT_NowMs() - t0) / N;
    printf("presupuesto: GV_Tick casa llena = %.5f ms (<= %.2f)\n", tickMs,
           0.05 * factor);
    GT_Budget(t, "GV_Tick casa llena", tickMs, 0.05 * factor);

    GVView v;
    t0 = GT_NowMs();
    for (int i = 0; i < N; i++) GV_View(&fx, &v);
    double viewMs = (GT_NowMs() - t0) / N;
    printf("presupuesto: GV_View casa llena = %.5f ms (<= %.2f)\n", viewMs,
           0.10 * factor);
    GT_Budget(t, "GV_View casa llena", viewMs, 0.10 * factor);

    float p[3] = {0, 1, 0}, n[3] = {0, 1, 0};
    GVFx fx2;
    GV_Init(&fx2);
    t0 = GT_NowMs();
    for (uint32_t i = 0; i < GV_MAX_DECALS; i++)
        GV_Decal(&fx2, p, n, 1.f, i, 1.f);
    double addMs = GT_NowMs() - t0;
    printf("presupuesto: GV_Decal x1024 = %.5f ms (<= %.2f)\n", addMs,
           0.10 * factor);
    GT_Budget(t, "GV_Decal x1024", addMs, 0.10 * factor);
    return 0;
}

static void fase_pool(GTTester* t)
{
    GVFx fx;
    GV_Init(&fx);
    float p[3] = {0, 0, 0}, n[3] = {0, 1, 0};
    for (int i = 0; i < 3; i++) GV_Decal(&fx, p, n, 1.0f, (GVColor)i, 0.1f);
    GT_CheckEqU64(t, fx.decalHighWater, 3, "pool: decal high-water=3");
    GV_Tick(&fx, 1.0f);
    GT_CheckEqU64(t, fx.nDecals, 0, "pool: decals expirados");
    GT_CheckEqU64(t, fx.decalHighWater, 3, "pool: high-water persiste tras expirar");
    for (int i = 0; i < 2; i++) GV_Decal(&fx, p, n, 1.0f, (GVColor)i, 1.0f);
    GT_CheckEqU64(t, fx.decalHighWater, 3, "pool: reutilización no sube high-water");
    GV_Clear(&fx);
    GT_CheckEqU64(t, fx.decalHighWater, 3, "pool: Clear conserva high-water");
    GT_CheckEqU64(t, fx.nDecals, 0, "pool: Clear vacía efectos");
    GV_Init(&fx);
    GT_CheckEqU64(t, fx.decalHighWater, 0, "pool: Init reinicia high-water");
    GV_Flash(&fx, p, 1.0f, 0xFFFFFFFFu, 1.0f);
    GV_TrailPoint(&fx, 7, p, 1.0f);
    GT_CheckEqU64(t, fx.flashHighWater, 1, "pool: flash high-water=1");
    GT_CheckEqU64(t, fx.trailHighWater, 1, "pool: trail high-water=1");
    GV_Clear(&fx);
    GT_CheckEqU64(t, fx.flashHighWater, 1, "pool: Clear conserva flash high-water");
    GT_CheckEqU64(t, fx.trailHighWater, 1, "pool: Clear conserva trail high-water");
}

int main(void)
{
    GTTester* t = GT_New("gvfx-f0");
    fase_basica(t);
    fase_compactacion(t);
    fase_gemelos(t);
    fase_pool(t);
    fase_fuzz(t);
    fase_presupuesto(t);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
