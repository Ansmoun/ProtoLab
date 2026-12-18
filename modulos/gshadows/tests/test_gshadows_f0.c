/* test_gshadows_f0.c — oráculo F3 #11 de gshadows: splits log-uniformes
 * (I1) contra modelo espejo, base de luz ortonormal con fallback (I2),
 * fit + texel snap (I3) con contención de esquinas del slice, matrices
 * world->shadow (proj*vista) contra multiplicación manual, selección de
 * cascada con borde inferior inclusive y clamp honesto (I5), test de
 * receptor coplanar = iluminado (I6), args honestos (I7). Golden de
 * traza SIN timings + FNV; presupuestos GT_Budget (los 0.05/0.002 ms del
 * catálogo como TEST); fuzz 20k con modelo espejo. Determinista,
 * headless, sin raylib.
 */
#include "../src/gshadows.h"
#include "../../gtest/src/gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#if defined(__SANITIZE_ADDRESS__) || \
    (defined(__has_feature) && __has_feature(address_sanitizer))
#define ASAN_X 10
#else
#define ASAN_X 1
#endif

/* frustum de prueba: cámara mirando -Z, near (±2,±2,-z0), far (±60,±60,-z1) */
static void frustum_lleno(float z0, float z1, float esquinas[8][3])
{
    static const float s0[2] = { -2.0f, 2.0f };
    static const float s1[2] = { -60.0f, 60.0f };
    for (int k = 0; k < 4; ++k) {
        esquinas[k][0]     = s0[k & 1];
        esquinas[k][1]     = s0[(k >> 1) & 1];
        esquinas[k][2]     = -z0;
        esquinas[k + 4][0] = s1[k & 1];
        esquinas[k + 4][1] = s1[(k >> 1) & 1];
        esquinas[k + 4][2] = -z1;
    }
}

static void config_base(GSH_Config* c, float z0, float z1)
{
    memset(c, 0, sizeof *c);
    c->dir[0] = 0.3f; c->dir[1] = -0.8f; c->dir[2] = 0.5f;
    frustum_lleno(z0, z1, c->esquinas);
    c->cerca      = z0;
    c->lejos      = z1;
    c->cascadas   = 3;
    c->mapa       = 1024;
    c->lambda     = 0.6f;
    c->bias_const = 0.0015f;
    c->bias_slope = 1.0f;
}

/* espejo exacto de splits_de (I1) para el fuzz y los checks */
static void splits_espejo(float z0, float z1, uint32_t n, float lambda,
                          float out[GSH_MAX_CASCADAS + 1])
{
    float raz = powf(z1 / z0, 1.0f / (float)n);
    for (uint32_t i = 0; i <= n; ++i) {
        float lg = z0 * powf(raz, (float)i);
        float un = z0 + (z1 - z0) * ((float)i / (float)n);
        out[i] = un + (lg - un) * lambda;
    }
}

/* ortonormalidad de la base de luz leída de vista_luz (I2) */
static int base_ok(const GSH_Resultado* r)
{
    const float* m = r->vista_luz.m;
    float x[3] = { m[0], m[4], m[8] };
    float y[3] = { m[1], m[5], m[9] };
    float f[3] = { m[2], m[6], m[10] };
    float dxx = x[0] * x[0] + x[1] * x[1] + x[2] * x[2];
    float dyy = y[0] * y[0] + y[1] * y[1] + y[2] * y[2];
    float dff = f[0] * f[0] + f[1] * f[1] + f[2] * f[2];
    float dxy = x[0] * y[0] + x[1] * y[1] + x[2] * y[2];
    float dxf = x[0] * f[0] + x[1] * f[1] + x[2] * f[2];
    float dyf = y[0] * f[0] + y[1] * f[1] + y[2] * f[2];
    return fabsf(dxx - 1) < 1e-5f && fabsf(dyy - 1) < 1e-5f &&
           fabsf(dff - 1) < 1e-5f && fabsf(dxy) < 1e-5f &&
           fabsf(dxf) < 1e-5f && fabsf(dyf) < 1e-5f;
}

/* ---------------- 1. args honestos (I7) ------------------------------ */

static void sección_args(GTTester* t)
{
    GSH_Config c;
    GSH_Resultado r;
    config_base(&c, 1.0f, 100.0f);

    GT_CheckEqI64(t, GSH_Calcular(0, &r), GSH_ERR_ARGS, "config NULL = ARGS");
    GT_CheckEqI64(t, GSH_Calcular(&c, 0), GSH_ERR_ARGS, "out NULL = ARGS");

    c.dir[0] = 0; c.dir[1] = 0; c.dir[2] = 0;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_ERR_ARGS, "dir cero = ARGS");
    config_base(&c, 1.0f, 100.0f);

    c.cerca = 0.0f;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_ERR_ARGS, "cerca 0 = ARGS");
    c.cerca = 100.0f;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_ERR_ARGS, "cerca >= lejos = ARGS");
    config_base(&c, 1.0f, 100.0f);

    c.cascadas = 1;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_ERR_ARGS, "1 cascada = ARGS");
    c.cascadas = (uint32_t)GSH_MAX_CASCADAS + 1;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_ERR_ARGS,
                  "cascadas > techo = ARGS");
    config_base(&c, 1.0f, 100.0f);

    c.lambda = -0.1f;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_ERR_ARGS, "lambda < 0 = ARGS");
    c.lambda = 1.1f;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_ERR_ARGS, "lambda > 1 = ARGS");
    config_base(&c, 1.0f, 100.0f);

    c.bias_const = -1.0f;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_ERR_ARGS, "bias negativo = ARGS");
    config_base(&c, 1.0f, 100.0f);
    c.mapa = 0;   /* 0 = default 1024, válido */
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_OK, "mapa 0 = default, OK");
    GT_CheckEqU64(t, r.mapa, GSH_MAPA_DEF, "mapa default = 1024");

    float p[3] = { 0, 0, 0 }, uvz[3];
    GT_CheckEqI64(t, GSH_Coord(0, 0, p, uvz), GSH_ERR_ARGS, "coord r NULL");
    GT_CheckEqI64(t, GSH_Coord(&r, 0, 0, uvz), GSH_ERR_ARGS, "coord p NULL");
    GT_CheckEqI64(t, GSH_Coord(&r, 0, p, 0), GSH_ERR_ARGS, "coord uvz NULL");
    GT_CheckEqI64(t, GSH_Coord(&r, 3, p, uvz), GSH_ERR_ARGS,
                  "cascada fuera de rango = ARGS");
    GT_CheckEqU64(t, GSH_CascadaDe(0, 10.0f), 0, "cascadaDe r NULL = 0");
    GT_CheckEqI64(t, GSH_EnSombra(0, 0.5f, 0.6f, 0.0f), 0,
                  "enSombra config NULL = iluminado");
}

/* ---------------- 2. splits log-uniformes (I1) ----------------------- */

static void sección_splits(GTTester* t)
{
    GSH_Config c;
    GSH_Resultado r;
    config_base(&c, 1.0f, 1000.0f);
    c.cascadas = 4 > (uint32_t)GSH_MAX_CASCADAS ? (uint32_t)GSH_MAX_CASCADAS
                                                : 3;
    c.lambda = 0.75f;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_OK, "calcular base OK");

    float esp[GSH_MAX_CASCADAS + 1];
    splits_espejo(1.0f, 1000.0f, c.cascadas, 0.75f, esp);
    for (uint32_t i = 0; i <= c.cascadas; ++i) {
        char que[96];
        snprintf(que, sizeof que, "split[%u] contra espejo", (unsigned)i);
        GT_CheckEqF64(t, r.split[i], esp[i], 1e-4, que);
    }
    GT_CheckEqF64(t, r.split[0], 1.0f, 1e-6, "split[0] = cerca");
    GT_CheckEqF64(t, r.split[c.cascadas], 1000.0f, 5e-4,
                  "split[n] = lejos");
    int mono = 1;
    for (uint32_t i = 0; i < c.cascadas; ++i)
        if (!(r.split[i] < r.split[i + 1])) mono = 0;
    GT_Check(t, mono, "splits monótonos ascendentes");

    /* lambda 0 = uniformes puros */
    config_base(&c, 2.0f, 100.0f);
    c.lambda = 0.0f;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_OK, "lambda 0 OK");
    for (uint32_t i = 0; i <= c.cascadas; ++i) {
        char que[96];
        snprintf(que, sizeof que, "uniforme split[%u]", (unsigned)i);
        GT_CheckEqF64(t, r.split[i],
                      2.0f + 98.0f * ((float)i / (float)c.cascadas), 1e-5, que);
    }

    /* lambda 1 = logarítmicos puros */
    config_base(&c, 2.0f, 100.0f);
    c.lambda = 1.0f;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_OK, "lambda 1 OK");
    float raz = powf(50.0f, 1.0f / (float)c.cascadas);
    for (uint32_t i = 0; i <= c.cascadas; ++i) {
        char que[96];
        snprintf(que, sizeof que, "log split[%u]", (unsigned)i);
        GT_CheckEqF64(t, r.split[i], 2.0f * powf(raz, (float)i), 1e-4, que);
    }
}

/* ---------------- 3. base de luz ortonormal (I2) --------------------- */

static void sección_base(GTTester* t)
{
    GSH_Config c;
    GSH_Resultado r;
    config_base(&c, 1.0f, 100.0f);
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_OK, "calcular genérico OK");
    GT_Check(t, base_ok(&r), "base ortonormal (dir genérica)");

    /* luz vertical: fallback arriba = (0,0,1) */
    memset(&c, 0, sizeof c);
    c.dir[1] = -1.0f;
    frustum_lleno(1.0f, 100.0f, c.esquinas);
    c.cerca = 1; c.lejos = 100; c.cascadas = 2; c.lambda = 0.5f;
    c.bias_const = 0.0015f; c.bias_slope = 1.0f;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_OK, "luz vertical OK");
    GT_Check(t, base_ok(&r), "base ortonormal con fallback");
    const float* m = r.vista_luz.m;
    GT_CheckEqF64(t, m[2], 0.0f, 1e-6, "f.x = 0 (luz -Y)");
    GT_CheckEqF64(t, m[6], -1.0f, 1e-6, "f.y = -1 (luz -Y)");
    GT_CheckEqF64(t, m[0], 1.0f, 1e-6, "x = (1,0,0) con fallback Z");

    /* luz horizontal pura (dir +X): f = (1,0,0) */
    memset(&c, 0, sizeof c);
    c.dir[0] = 1.0f;
    frustum_lleno(1.0f, 100.0f, c.esquinas);
    c.cerca = 1; c.lejos = 100; c.cascadas = 2; c.lambda = 0.5f;
    c.bias_const = 0.0015f; c.bias_slope = 1.0f;
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_OK, "luz horizontal OK");
    GT_Check(t, base_ok(&r), "base ortonormal (dir +X)");
}

/* ---------------- 4. cascadas: selección (I5) ------------------------ */

static void sección_cascada_de(GTTester* t)
{
    GSH_Config c;
    GSH_Resultado r;
    config_base(&c, 1.0f, 1000.0f);
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_OK, "calcular 3 cascadas OK");

    GT_CheckEqU64(t, GSH_CascadaDe(&r, r.split[0]), 0, "z = split[0] -> 0");
    GT_CheckEqU64(t, GSH_CascadaDe(&r, r.split[1] * 0.5f), 0,
                  "z medio slice 0 -> 0");
    GT_CheckEqU64(t, GSH_CascadaDe(&r, r.split[1]), 1,
                  "borde inferior inclusive: z = split[1] -> 1");
    GT_CheckEqU64(t, GSH_CascadaDe(&r, r.split[2]), 2,
                  "z = split[2] -> 2");
    GT_CheckEqU64(t, GSH_CascadaDe(&r, r.split[3] * 10.0f), 2,
                  "z > lejos = clamp a última (honesto)");
    GT_CheckEqU64(t, GSH_CascadaDe(&r, -5.0f), 0, "z negativo -> 0");
}

/* ---------------- 5. contención y matrices (I3, I4) ------------------ */

static void sección_contencion(GTTester* t)
{
    GSH_Config c;
    GSH_Resultado r;
    config_base(&c, 1.0f, 100.0f);
    GT_CheckEqI64(t, GSH_Calcular(&c, &r), GSH_OK, "calcular contención OK");

    float span = c.lejos - c.cerca;
    for (uint32_t i = 0; i < r.ncascadas; ++i) {
        float d0 = r.split[i], d1 = r.split[i + 1];
        float s0 = (d0 - c.cerca) / span, s1 = (d1 - c.cerca) / span;
        char que[96];
        for (int k = 0; k < 4; ++k) {
            const float* cn = c.esquinas[k];
            const float* cf = c.esquinas[k + 4];
            float a[3], b[3];
            for (int e = 0; e < 3; ++e) {
                a[e] = cn[e] + (cf[e] - cn[e]) * s0;
                b[e] = cn[e] + (cf[e] - cn[e]) * s1;
            }
            float uva[3], uvb[3];
            GT_CheckEqI64(t, GSH_Coord(&r, i, a, uva), GSH_OK, "coord near OK");
            GT_CheckEqI64(t, GSH_Coord(&r, i, b, uvb), GSH_OK, "coord far OK");
            for (int e = 0; e < 2; ++e) {
                snprintf(que, sizeof que,
                         "cascada %u esquina %d near uv[%d] en [0,1]",
                         (unsigned)i, k, e);
                GT_Check(t, uva[e] >= -1e-4f && uva[e] <= 1.0f + 1e-4f, "%s",
                         que);
                snprintf(que, sizeof que,
                         "cascada %u esquina %d far uv[%d] en [0,1]",
                         (unsigned)i, k, e);
                GT_Check(t, uvb[e] >= -1e-4f && uvb[e] <= 1.0f + 1e-4f, "%s",
                         que);
            }
            snprintf(que, sizeof que, "cascada %u esquina %d profundidad [0,1]",
                     (unsigned)i, k);
            GT_Check(t, uva[2] >= -1e-4f && uva[2] <= 1.0f + 1e-4f &&
                        uvb[2] >= -1e-4f && uvb[2] <= 1.0f + 1e-4f, "%s", que);
        }
        GT_Check(t, r.texel[i] > 0.0f, "texel %u positivo", (unsigned)i);

        /* total = proj*vista contra multiplicación manual de un punto */
        const GSH_Mat* P = &r.proj[i];
        const GSH_Mat* V = &r.vista_luz;
        float p[3] = { 3.25f, -7.5f, -42.0f };
        float v[4];
        for (int e = 0; e < 3; ++e)
            v[e] = V->m[e] * p[0] + V->m[4 + e] * p[1] +
                   V->m[8 + e] * p[2] + V->m[12 + e];
        float uvt[3];
        GT_CheckEqI64(t, GSH_Coord(&r, i, p, uvt), GSH_OK, "coord punto OK");
        for (int e = 0; e < 3; ++e) {
            float pe = P->m[e] * v[0] + P->m[4 + e] * v[1] +
                       P->m[8 + e] * v[2] + P->m[12 + e];
            pe = pe * 0.5f + 0.5f;
            snprintf(que, sizeof que, "total[%u] canal %d = proj*vista",
                     (unsigned)i, e);
            GT_CheckEqF64(t, uvt[e], pe, 1e-5, que);
        }
    }
}

/* ---------------- 6. EnSombra (I6) ------------------------------------ */

static void sección_ensombra(GTTester* t)
{
    GSH_Config c;
    config_base(&c, 1.0f, 100.0f);

    GT_CheckEqI64(t, GSH_EnSombra(&c, 0.5f, 0.5f, 0.0f), 0,
                  "coplanar = iluminado (I6)");
    GT_CheckEqI64(t, GSH_EnSombra(&c, 0.5f, 0.5f, 0.9f), 0,
                  "coplanar con pendiente = iluminado");
    GT_CheckEqI64(t, GSH_EnSombra(&c, 0.5f, 0.4f, 0.0f), 0,
                  "recibido más cerca = iluminado");
    GT_CheckEqI64(t, GSH_EnSombra(&c, 0.5f, 0.6f, 0.0f), 1,
                  "recibido más lejos = en sombra");
    /* frontera exacta: z_mapa + bias: bias = 0.0015 + 1*pendiente */
    GT_CheckEqI64(t, GSH_EnSombra(&c, 0.5f, 0.5f + 0.0015f + 0.2f, 0.2f), 0,
                  "exactamente en la frontera del bias = iluminado");
    GT_CheckEqI64(t, GSH_EnSombra(&c, 0.5f, 0.5f + 0.0015f + 0.2f + 1e-4f,
                                  0.2f), 1, "un pelín más allá = en sombra");
    /* bias_slope escala la pendiente */
    c.bias_slope = 2.0f;
    GT_CheckEqI64(t, GSH_EnSombra(&c, 0.5f, 0.5f + 0.0015f + 0.4f, 0.2f), 0,
                  "slope x2: frontera desplazada = iluminado");
}

/* ---------------- 7. traza golden ------------------------------------- */

static void traza_escena(char* s, size_t n)
{
    GSH_Config c;
    GSH_Resultado r;
    config_base(&c, 0.5f, 200.0f);
    c.dir[0] = 0.3f; c.dir[1] = -0.8f; c.dir[2] = 0.5f;
    c.lambda = 0.6f;
    GSH_Calcular(&c, &r);

    size_t o = 0;
    o += snprintf(s + o, n - o, "splits");
    for (uint32_t i = 0; i <= r.ncascadas; ++i)
        o += snprintf(s + o, n - o, " %.9g", r.split[i]);
    o += snprintf(s + o, n - o, "\nvista");
    for (int i = 0; i < 16; ++i)
        o += snprintf(s + o, n - o, " %.9g", r.vista_luz.m[i]);
    for (uint32_t i = 0; i < r.ncascadas; ++i) {
        o += snprintf(s + o, n - o, "\ntexel[%u] %.9g\nproj[%u]",
                      (unsigned)i, r.texel[i], (unsigned)i);
        for (int e = 0; e < 16; ++e)
            o += snprintf(s + o, n - o, " %.9g", r.proj[i].m[e]);
        o += snprintf(s + o, n - o, "\ntotal[%u]", (unsigned)i);
        for (int e = 0; e < 16; ++e)
            o += snprintf(s + o, n - o, " %.9g", r.total[i].m[e]);
    }
    static const float pts[4][3] = {
        { 1.5f, -2.5f, -10.0f }, { -30.0f, 12.0f, -75.0f },
        { 8.0f, 0.25f, -150.0f }, { 0.0f, 0.0f, -199.0f },
    };
    for (uint32_t i = 0; i < r.ncascadas; ++i)
        for (int k = 0; k < 4; ++k) {
            float uvz[3];
            GSH_Coord(&r, i, pts[k], uvz);
            o += snprintf(s + o, n - o, "\ncoord[%u][%d] %.9g %.9g %.9g",
                          (unsigned)i, k, uvz[0], uvz[1], uvz[2]);
        }
    o += snprintf(s + o, n - o, "\nensombra");
    static const float casos[5][3] = {
        { 0.5f, 0.5f, 0.0f }, { 0.5f, 0.6f, 0.0f }, { 0.25f, 0.9f, 0.4f },
        { 0.75f, 0.75f, 0.9f }, { 0.1f, 0.05f, 0.2f },
    };
    for (int k = 0; k < 5; ++k)
        o += snprintf(s + o, n - o, " %d",
                      GSH_EnSombra(&c, casos[k][0], casos[k][1], casos[k][2]));
    snprintf(s + o, n - o, "\n");
}

static void sección_golden(GTTester* t)
{
    char a[16384], b[16384];
    traza_escena(a, sizeof a);
    traza_escena(b, sizeof b);
    GT_CheckEqU64(t, GT_Hash(a, strlen(a)), GT_Hash(b, strlen(b)),
                  "traza idéntica en 2 corridas");
    GT_Golden(t, "tests/golden/gshadows_f0_trace.golden", a, strlen(a));
}

/* ---------------- 8. presupuestos (catálogo §5) ----------------------- */

static void sección_presupuestos(GTTester* t)
{
    GSH_Config c;
    GSH_Resultado r;
    config_base(&c, 1.0f, 1000.0f);

    double t0 = GT_NowMs();
    for (int i = 0; i < 100; ++i) {
        c.lambda = 0.5f + 0.001f * (float)(i & 255);
        if (c.lambda > 1.0f) c.lambda = 1.0f;
        GSH_Calcular(&c, &r);
    }
    double dt = GT_NowMs() - t0;
    GT_Budget(t, "GSH_Calcular x100 (0.05 ms c/u, catálogo)",
              dt, 5.0 * ASAN_X);

    float p[3] = { 3.0f, -4.0f, -50.0f }, uvz[3];
    t0 = GT_NowMs();
    for (int i = 0; i < 20000; ++i) {
        GSH_CascadaDe(&r, 10.0f + (float)i);
        GSH_Coord(&r, (uint32_t)(i % r.ncascadas), p, uvz);
    }
    dt = GT_NowMs() - t0;
    GT_Budget(t, "CascadaDe+Coord x20000 (0.002 ms c/u, catálogo)",
              dt, 40.0 * ASAN_X);
}

/* ---------------- 9. fuzz 20k modelo espejo --------------------------- */

static int fz_fn(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)caso; (void)ud;
    GSH_Config c;
    GSH_Resultado r;

    memset(&c, 0, sizeof c);
    float z0 = 0.5f + (float)(a & 0xFF) * 0.75f;
    float z1 = z0 * 2.0f + (float)(b & 0xFF) * 3.0f;
    c.cerca = z0;
    c.lejos = z1;
    c.cascadas = 2 + ((a >> 8) & 1);
    c.lambda = (float)((b >> 8) & 0xFF) / 255.0f;
    float dx = (float)((a >> 16) & 0xFF) - 127.5f;
    float dy = (float)((b >> 16) & 0xFF) - 127.5f;
    float dz = (float)((a >> 24) & 0xFF) - 127.5f + 0.25f;
    float dl = sqrtf(dx * dx + dy * dy + dz * dz);
    if (dl < 1e-3f) { dx = 0.3f; dy = -0.8f; dz = 0.5f; dl = 1.0f; }
    c.dir[0] = dx / dl; c.dir[1] = dy / dl; c.dir[2] = dz / dl;
    c.mapa = 1024;
    c.bias_const = 0.0015f;
    c.bias_slope = 1.0f;
    frustum_lleno(z0, z1, c.esquinas);

    if (GSH_Calcular(&c, &r) != GSH_OK) return 1;

    /* I1: splits contra espejo + monotonicidad */
    float esp[GSH_MAX_CASCADAS + 1];
    splits_espejo(z0, z1, c.cascadas, c.lambda, esp);
    for (uint32_t i = 0; i <= c.cascadas; ++i)
        if (fabsf(r.split[i] - esp[i]) > 1e-3f * esp[i]) return 2;
    for (uint32_t i = 0; i < c.cascadas; ++i)
        if (!(r.split[i] < r.split[i + 1])) return 3;

    /* I2: base ortonormal */
    if (!base_ok(&r)) return 4;

    /* I3/I4: esquinas de cada slice contenidas en su mapa */
    float span = z1 - z0;
    for (uint32_t i = 0; i < r.ncascadas; ++i) {
        float s0 = (r.split[i] - z0) / span;
        float s1 = (r.split[i + 1] - z0) / span;
        for (int k = 0; k < 4; ++k) {
            const float* cn = c.esquinas[k];
            const float* cf = c.esquinas[k + 4];
            float p[3], uvz[3];
            for (int e = 0; e < 3; ++e)
                p[e] = cn[e] + (cf[e] - cn[e]) *
                       ((k & 4) ? s1 : s0);
            if (GSH_Coord(&r, i, p, uvz) != GSH_OK) return 5;
            if (uvz[0] < -1e-3f || uvz[0] > 1.0f + 1e-3f) return 6;
            if (uvz[1] < -1e-3f || uvz[1] > 1.0f + 1e-3f) return 7;
            if (uvz[2] < -1e-3f || uvz[2] > 1.0f + 1e-3f) return 8;
        }
    }

    /* I5: selección monótona en z */
    uint32_t prev = 0;
    for (int k = 0; k < 8; ++k) {
        float z = z0 + (z1 - z0) * (float)k / 7.0f * 1.25f;
        uint32_t idx = GSH_CascadaDe(&r, z);
        if (idx >= r.ncascadas) return 9;
        if (idx < prev) return 10;
        prev = idx;
    }

    /* I6: coplanar siempre iluminado */
    if (GSH_EnSombra(&c, 0.37f, 0.37f, 0.9f) != 0) return 11;
    return 0;
}

static void sección_fuzz(GTTester* t)
{
    GT_Fuzz(t, "fuzz 20k modelo espejo (splits+base+contención+cascada)",
            0x47534831u, 20000, fz_fn, 0);
}

/* ---------------- main ------------------------------------------------- */

int main(void)
{
    GTTester* t = GT_New("gshadows F3#11");

    sección_args(t);
    sección_splits(t);
    sección_base(t);
    sección_cascada_de(t);
    sección_contencion(t);
    sección_ensombra(t);
    sección_golden(t);
    sección_presupuestos(t);
    sección_fuzz(t);

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
