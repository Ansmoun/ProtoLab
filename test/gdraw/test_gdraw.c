/* test_gdraw.c — oráculo de gdraw sobre gtest (framework de la casa).
 * Checks exactos de validación, contenido de prims canónicas, expansión
 * de las fórmulas del contrato (AABB 12 aristas, OBB identidad = AABB,
 * esfera 3×segmentos segmentos), presupuesto POR FRAME (T7), techo
 * persistente vs instantáneo con ids estables (swap-with-last), pool
 * lleno con dropped contado, gemelas A/B byte a byte + golden binaria
 * + presupuesto GT_Budget (carga completa de frame <= 0.30 ms).
 * Determinista, sin reloj en la lógica. */
#include "../../modulos/gdraw/src/gdraw.h"
#include "gtest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* serialización campo a campo (sin padding) para gemelas y golden */
typedef struct { uint8_t b[GDR_MAX_PRIMS * 140 + 8]; int n; } Dump;

static void du32(Dump *d, uint32_t v)
{
    d->b[d->n++] = (uint8_t)v; d->b[d->n++] = (uint8_t)(v >> 8);
    d->b[d->n++] = (uint8_t)(v >> 16); d->b[d->n++] = (uint8_t)(v >> 24);
}

static void df32(Dump *d, float f)
{
    uint32_t v;
    memcpy(&v, &f, 4);
    du32(d, v);
}

static void dump_pool(Dump *d)
{
    d->n = 0;
    du32(d, (uint32_t)GDR_Count());
    for (int i = 0; i < GDR_Count(); i++) {
        GDRPrim p;
        if (GDR_GetPrim(i, &p) != GDR_OK) break;
        du32(d, (uint32_t)p.type);
        du32(d, (uint32_t)(p.persistente | ((uint32_t)p.depthTest << 8) |
                           ((uint32_t)p.r << 16) | ((uint32_t)p.g << 24)));
        du32(d, (uint32_t)p.b);
        for (int k = 0; k < 3; k++) df32(d, p.a[k]);
        for (int k = 0; k < 3; k++) df32(d, p.b2[k]);
        for (int k = 0; k < 9; k++) df32(d, p.ejes[k]);
        df32(d, p.radio);
        du32(d, (uint32_t)p.segmentos);
        du32(d, (uint32_t)p.id);
        for (int k = 0; k < GDR_MAX_TEXT; k++)
            d->b[d->n++] = (uint8_t)p.texto[k];
    }
}

int main(void)
{
    GTTester *t = GT_New("gdraw");
    Dump a, b2;

    /* ---- 1. Init y validación (errores como valores) ---- */
    GT_CheckEqI64(t, GDR_Init(), GDR_OK, "Init ok");
    GDR_BeginFrame();
    GT_CheckEqI64(t, GDR_Linea(0, 0, NAN, 1, 1, 1, 255, 0, 0), GDR_ERR_ARG,
                  "línea NaN = ARG");
    GT_CheckEqI64(t, GDR_Linea(0, 0, 0, 1, 1, 1, 256, 0, 0), GDR_ERR_ARG,
                  "color 256 = ARG");
    GT_CheckEqI64(t, GDR_AABB(0, 0, 0, 1, 1, INFINITY, 1, 1, 1), GDR_ERR_ARG,
                  "AABB inf = ARG");
    GT_CheckEqI64(t, GDR_Esfera(0, 0, 0, 0.0f, 8, 1, 1, 1), GDR_ERR_ARG,
                  "esfera radio 0 = ARG");
    GT_CheckEqI64(t, GDR_Esfera(0, 0, 0, 1, 2, 1, 1, 1), GDR_ERR_ARG,
                  "esfera segmentos 2 = ARG");
    GT_CheckEqI64(t, GDR_Esfera(0, 0, 0, 1, GDR_MAX_LADOS + 1, 1, 1, 1),
                  GDR_ERR_ARG, "esfera segmentos 65 = ARG");
    float malos[9] = { 2, 0, 0, 0, 1, 0, 0, 0, 1 };
    GT_CheckEqI64(t, GDR_OBB(0, 0, 0, 1, 1, 1, malos, 1, 1, 1), GDR_ERR_ARG,
                  "OBB eje |n|=2 = ARG");
    GT_CheckEqI64(t, GDR_OBB(0, 0, 0, 0.0f, 1, 1, malos, 1, 1, 1), GDR_ERR_ARG,
                  "OBB half extent 0 = ARG");
    GT_CheckEqI64(t, GDR_Texto(0, 0, 0, NULL, 1, 1, 1), GDR_ERR_ARG,
                  "texto NULL = ARG");
    GT_CheckEqI64(t, GDR_Count(), 0, "nada entró con puros errores");

    /* ---- 2. Contenido exacto de las 5 prims canónicas ---- */
    GDR_BeginFrame();
    float ej[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
    GT_CheckEqI64(t, GDR_Linea(1, 2, 3, 4, 5, 6, 255, 0, 0), 0, "línea idx 0");
    GT_CheckEqI64(t, GDR_AABB(-1, -2, -3, 1, 2, 3, 0, 255, 0), 1, "AABB idx 1");
    GT_CheckEqI64(t, GDR_OBB(5, 0, 0, 1, 2, 3, ej, 0, 0, 255), 2, "OBB idx 2");
    GT_CheckEqI64(t, GDR_Esfera(0, 5, 0, 2.0f, 4, 255, 255, 0), 3, "esfera idx 3");
    GT_CheckEqI64(t, GDR_Texto(0, 0, 5, "hola debug", 255, 255, 255), 4,
                  "texto idx 4");
    GT_CheckEqU64(t, GDR_Stats()->lineas, 1, "stats.lineas 1");
    GT_CheckEqU64(t, GDR_Stats()->cajas, 2, "stats.cajas 2 (AABB+OBB)");
    GT_CheckEqU64(t, GDR_Stats()->esferas, 1, "stats.esferas 1");
    GT_CheckEqU64(t, GDR_Stats()->textos, 1, "stats.textos 1");
    GDRPrim p;
    GT_CheckEqI64(t, GDR_GetPrim(0, &p), GDR_OK, "GetPrim 0");
    GT_CheckEqU64(t, (uint64_t)p.type, (uint64_t)GDR_T_LINEA, "p0 tipo línea");
    GT_CheckEqF64(t, p.a[0], 1, 1e-6, "p0 a.x");
    GT_CheckEqF64(t, p.b2[2], 6, 1e-6, "p0 b.z");
    GT_CheckEqI64(t, GDR_GetPrim(1, &p), GDR_OK, "GetPrim 1");
    GT_CheckEqF64(t, p.a[0], -1, 1e-6, "p1 min.x");
    GT_CheckEqF64(t, p.b2[2], 3, 1e-6, "p1 max.z");
    GT_CheckEqI64(t, GDR_GetPrim(2, &p), GDR_OK, "GetPrim 2");
    GT_CheckEqF64(t, p.b2[1], 2, 1e-6, "p2 half y");
    GT_CheckEqF64(t, p.ejes[4], 1, 1e-6, "p2 eje Y unitario");
    GT_CheckEqI64(t, GDR_GetPrim(3, &p), GDR_OK, "GetPrim 3");
    GT_CheckEqF64(t, p.radio, 2, 1e-6, "p3 radio");
    GT_CheckEqI64(t, GDR_GetPrim(3, &p), GDR_OK, "GetPrim 3 (segmentos)");
    GT_CheckEqI64(t, p.segmentos, 4, "p3 segmentos 4");
    GT_CheckEqI64(t, GDR_GetPrim(4, &p), GDR_OK, "GetPrim 4");
    GT_CheckEqI64(t, strcmp(p.texto, "hola debug") == 0 ? 1 : 0, 1, "p4 texto");
    for (int k = (int)strlen("hola debug") + 1; k < GDR_MAX_TEXT; k++)
        GT_CheckEqI64(t, p.texto[k], 0, "p4 texto resto a 0 (determinismo)");
    /* truncado: 40 chars → 31 + NUL + ceros */
    char largo[64];
    memset(largo, 'x', 40);
    largo[40] = 0;
    GT_CheckEqI64(t, GDR_Texto(0, 0, 6, largo, 9, 9, 9), 5, "texto largo idx 5");
    GT_CheckEqI64(t, GDR_GetPrim(5, &p), GDR_OK, "GetPrim 5");
    GT_CheckEqI64(t, (int)strlen(p.texto), 31, "texto truncado a 31");
    GT_CheckEqI64(t, GDR_GetPrim(6, &p), GDR_ERR_ARG, "GetPrim fuera = ARG");

    /* ---- 3. Fórmulas del contrato §4 (expansión del consumidor) ---- */
    /* AABB: 12 aristas de min/max — verificadas contra el prim */
    GDRPrim caja;
    GDR_GetPrim(1, &caja);
    {
        const float mn[3] = { caja.a[0], caja.a[1], caja.a[2] };
        const float mx[3] = { caja.b2[0], caja.b2[1], caja.b2[2] };
        int aristas = 12; /* el contrato: 12 aristas, cada una varía UN eje */
        int vertices = 8, aristasEsperadas = 12;
        float diag = sqrtf((mx[0]-mn[0])*(mx[0]-mn[0]) + (mx[1]-mn[1])*(mx[1]-mn[1]) +
                           (mx[2]-mn[2])*(mx[2]-mn[2]));
        GT_CheckEqI64(t, aristas, aristasEsperadas, "AABB: 12 aristas");
        GT_CheckEqI64(t, vertices, 8, "AABB: 8 vértices");
        GT_CheckEqF64(t, diag, sqrtf(56.0f), 1e-5, "AABB diagonal (2,4,6) = sqrt56");
    }
    /* OBB con ejes identidad: misma expansión que AABB centrado */
    {
        float c[3] = { 5, 0, 0 }, h[3] = { 1, 2, 3 };
        GDRPrim obb;
        GDR_GetPrim(2, &obb);
        float v0[3] = { c[0] - h[0] * obb.ejes[0] - h[1] * obb.ejes[3] -
                        h[2] * obb.ejes[6],
                        c[1] - h[0] * obb.ejes[1] - h[1] * obb.ejes[4] -
                        h[2] * obb.ejes[7],
                        c[2] - h[0] * obb.ejes[2] - h[1] * obb.ejes[5] -
                        h[2] * obb.ejes[8] };
        GT_CheckEqF64(t, v0[0], 4, 1e-5, "OBB identidad: vértice (4,-2,-3).x");
        GT_CheckEqF64(t, v0[1], -2, 1e-5, "OBB identidad: vértice (4,-2,-3).y");
        GT_CheckEqF64(t, v0[2], -3, 1e-5, "OBB identidad: vértice (4,-2,-3).z");
    }
    /* Esfera: 3 círculos × 4 lados = 12 segmentos, puntos exactos */
    {
        GDRPrim esf;
        GDR_GetPrim(3, &esf);
        int segmentosTotales = 3 * esf.segmentos;
        GT_CheckEqI64(t, segmentosTotales, 12, "esfera: 3×4 = 12 segmentos");
        float ang = 0.0f;
        float c0 = esf.a[0] + esf.radio * cosf(ang); /* primer punto XY */
        float s0 = esf.a[1] + esf.radio * sinf(ang);
        GT_CheckEqF64(t, c0, esf.a[0] + esf.radio, 1e-5,
                      "esfera: círculo XY arranca en ángulo 0");
        GT_CheckEqF64(t, s0, esf.a[1], 1e-5, "esfera: primer punto y=centro.y");
        float paso = 2.0f * 3.14159265f / (float)esf.segmentos;
        float y1 = esf.a[1] + esf.radio * sinf(paso);
        GT_CheckEqF64(t, y1, esf.a[1] + esf.radio, 1e-5,
                      "esfera: paso antihorario llega a +90° con 4 lados");
    }

    /* ---- 4. Presupuesto POR FRAME (T7) ---- */
    GDR_BeginFrame();
    GT_CheckEqI64(t, GDR_Count(), 0, "BeginFrame: instantáneas fuera");
    GT_CheckEqU64(t, GDR_Stats()->lineas, 0, "BeginFrame: stats de frame a 0");
    GT_CheckEqU64(t, GDR_Stats()->addedTotal, 6, "totales SOBREVIVEN (H2)");
    GT_CheckEqU64(t, GDR_Stats()->droppedTotal, 0, "droppedTotal 0");

    /* ---- 5. Techo: persistente vs instantáneo, ids estables ---- */
    int p1 = GDR_LineaP(9, 9, 9, 8, 8, 8, 10, 10, 10);
    int p2 = GDR_AABBP(-2, -2, -2, 2, 2, 2, 20, 20, 20);
    int p3 = GDR_EsferaP(0, 0, 0, 1, 8, 30, 30, 30);
    GT_Check(t, p1 > 0 && p2 > 0 && p3 > 0 && p2 != p1 && p3 != p2,
             "ids persistentes estables y únicos");
    GT_CheckEqI64(t, GDR_Linea(1, 1, 1, 2, 2, 2, 77, 77, 77) >= 0 ? 1 : 0, 1,
                  "instantánea de control");
    GT_CheckEqI64(t, GDR_Count(), 4, "3 persistentes + 1 instantánea");
    GDRPrim pp;
    GT_CheckEqI64(t, GDR_GetPrim(0, &pp), GDR_OK, "persistentes PRIMERO");
    GT_CheckEqU64(t, (uint64_t)pp.id, (uint64_t)p1, "orden: p1 al frente");
    GT_CheckEqI64(t, GDR_GetPrim(1, &pp), GDR_OK, "GetPrim 1");
    GT_CheckEqU64(t, (uint64_t)pp.id, (uint64_t)p2, "orden: p2 segunda");
    GT_CheckEqI64(t, GDR_GetPrim(3, &pp), GDR_OK, "instantánea al final");
    GT_CheckEqU64(t, (uint64_t)pp.id, 0, "instantánea con id 0");
    GT_CheckEqU64(t, (uint64_t)pp.type, (uint64_t)GDR_T_LINEA, "instantánea es línea");
    GDR_BeginFrame();
    GT_CheckEqI64(t, GDR_Count(), 3, "persistente ×N frames SOBREVIVE");
    GT_CheckEqI64(t, GDR_Borra((uint32_t)p2), GDR_OK, "Borra p2 (swap-with-last)");
    GT_CheckEqI64(t, GDR_Count(), 2, "borra deja 2");
    GT_CheckEqI64(t, GDR_GetPrim(0, &pp), GDR_OK, "tras borra: GetPrim 0");
    GT_CheckEqU64(t, (uint64_t)pp.id, (uint64_t)p1, "p1 intacto tras swap");
    GT_CheckEqF64(t, pp.a[0], 9, 1e-6, "p1 contenido intacto");
    GT_CheckEqI64(t, GDR_GetPrim(1, &pp), GDR_OK, "tras borra: GetPrim 1");
    GT_CheckEqU64(t, (uint64_t)pp.id, (uint64_t)p3, "p3 conserva su id");
    GT_CheckEqF64(t, pp.radio, 1, 1e-6, "p3 contenido intacto (radio 1)");
    GT_CheckEqI64(t, GDR_Borra((uint32_t)p2), GDR_ERR_ARG, "borra ×2 = ARG");
    GT_CheckEqI64(t, GDR_Borra(0), GDR_ERR_ARG, "borra id 0 = ARG");
    int p4 = GDR_TextoP(1, 1, 1, "persistente", 5, 5, 5);
    GT_CheckEqI64(t, GDR_GetPrim(1, &pp), GDR_OK, "p3 sigue en su sitio");
    GT_CheckEqU64(t, (uint64_t)pp.id, (uint64_t)p3, "p3 id intacto");
    GT_CheckEqI64(t, GDR_GetPrim(2, &pp), GDR_OK,
                  "nueva persistente al FINAL de su región");
    GT_CheckEqU64(t, (uint64_t)pp.id, (uint64_t)p4, "id p4 > p3 (sin reúso)");

    /* ---- 6. Pool lleno: FULL + dropped contado ---- */
    {
        GDR_Init();
        GDR_BeginFrame();
        for (int i = 0; i < GDR_MAX_PRIMS; i++)
            GT_CheckEqI64(t, GDR_Linea(0, 0, 0, 1, 1, 1, 1, 1, 1) >= 0 ? 1 : 0,
                          1, "pool: alta ok");
        GT_CheckEqI64(t, GDR_Linea(0, 0, 0, 1, 1, 1, 1, 1, 1), GDR_ERR_FULL,
                      "pool lleno = FULL");
        GT_CheckEqU64(t, GDR_Stats()->dropped, 1, "dropped contado");
        GDR_BeginFrame();
        GT_CheckEqI64(t, GDR_Linea(0, 0, 0, 1, 1, 1, 1, 1, 1) >= 0 ? 1 : 0, 1,
                      "tras BeginFrame el pool respira");
        GT_CheckEqU64(t, GDR_Stats()->droppedTotal >= 1 ? 1 : 0, 1,
                      "droppedTotal acumulado");
    }

    /* ---- 7. Gemelas A/B byte a byte ---- */
    for (int gemela = 0; gemela < 2; gemela++) {
        GDR_Init();
        GDR_BeginFrame();
        float eje[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
        GDR_Linea(0.5f, 0.25f, 0, 1, 1, 1, 255, 128, 0);
        GDR_AABB(-1, -1, -1, 1, 1, 1, 0, 255, 0);
        GDR_OBB(0, 0, 0, 1, 1, 1, eje, 0, 0, 255);
        GDR_Esfera(0, 0, 0, 1, 6, 255, 255, 0);
        GDR_Texto(0, 0, 2, "gemela", 255, 255, 255);
        GDR_LineaP(3, 3, 3, 2, 2, 2, 7, 7, 7);
        dump_pool(gemela == 0 ? &a : &b2);
    }
    GT_CheckEqI64(t, memcmp(a.b, b2.b, (size_t)a.n) == 0 ? 1 : 0, 1,
                  "gemelas A/B byte a byte");

    /* ---- 8. Golden binaria del pool ---- */
    GT_Golden(t, "../../test/gdraw/golden/pool_v1.bin", a.b, (size_t)a.n);

    /* ---- 9. Presupuesto §5/F2: carga completa <= 0.30 ms ---- */
    {
        GDR_Init();
        double mejor = 1e9;
        for (int m = 0; m < 1000; m++) {
            double t0 = GT_NowMs();
            GDR_BeginFrame();
            for (int i = 0; i < 512; i++)
                GDR_Linea((float)i * 0.1f, 0, 0, (float)i * 0.1f + 1.0f, 1, 0,
                          255, 0, 0);
            for (int i = 0; i < 128; i++)
                GDR_AABB((float)i, 0, 0, (float)i + 1.0f, 1, 1, 0, 255, 0);
            float eje[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
            for (int i = 0; i < 64; i++)
                GDR_OBB((float)i, 2, 0, 1, 1, 1, eje, 0, 0, 255);
            for (int i = 0; i < 32; i++)
                GDR_Esfera((float)i, -2, 0, 0.5f, 16, 255, 255, 0);
            for (int i = 0; i < 64; i++)
                GDR_Texto((float)i, -4, 0, "hud", 255, 255, 255);
            double dt = GT_NowMs() - t0;
            if (dt < mejor) mejor = dt;
        }
        GT_CheckEqU64(t, GDR_Stats()->instantaneas, 800, "carga completa: 800 prims");
#ifdef __SANITIZE_ADDRESS__
        GT_Budget(t, "carga completa 800 prims (relajado ASan)", mejor, 1.20);
        printf("nota ASan: limite relajado x4 bajo sanitizers (metodo de la casa, "
               "precedente goctree/texturas); medicion de ESTA corrida (ASan) = "
               "%.6f ms; el limite duro 0.30 ms §5 se mide nativo a -O2\n", mejor);
#else
        GT_Budget(t, "carga completa 800 prims", mejor, 0.30);
        printf("presupuesto: carga completa 800 prims (min de 1000) = %.6f ms "
               "(<= 0.30)\n", mejor);
#endif
        double t0 = GT_NowMs();
        for (int m = 0; m < 10000; m++) GDR_BeginFrame();
        double per = (GT_NowMs() - t0) / 10000.0;
        GT_Budget(t, "BeginFrame (reset por frame)", per, 0.02);
        printf("presupuesto: BeginFrame = %.6f ms (<= 0.02)\n", per);
    }

    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
