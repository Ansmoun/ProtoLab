/* test_rld.c — ORÁCULO del debug draw (P-08) sobre gtest (framework de
 * la casa). Migración F0: mismos checks que el oráculo clásico, ahora
 * contabilizados por GTTester; la golden espejo usa el protocolo de la
 * casa (GT_Golden, regen con GT_UPDATE_GOLDEN=1). Números exactos. */
#include "../../modulos/telemetry/src/rld.h"
#include "gtest.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define TRACE_MAX 4096
static char g_trace[TRACE_MAX];
static GTTester* g_t = NULL;

#define CHECK(cond) GT_Check(g_t, !!(cond), #cond)

static void trace_add(const char* fmt, ...) {
    char line[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    size_t n = strlen(g_trace);
    if (n + strlen(line) + 2 < TRACE_MAX) {
        if (n > 0) g_trace[n++] = '\n';
        strcpy(g_trace + n, line);
    }
}

static void test_paleta_y_defensivo(void)
{
    RLD_Init();
    CHECK(RLD_ColorRGB(RLD_C_WHITE) == 0xFFFFFF);
    CHECK(RLD_ColorRGB(RLD_C_RED) == 0xE23B3B);
    CHECK(RLD_ColorRGB(RLD_C_PINK) == 0xFF8CC6);
    CHECK(RLD_ColorRGB(16) == -1 && RLD_ColorRGB(-1) == -1);

    const float p0[3] = {0,0,0}, p1[3] = {1,1,1};
    (void)p0;
    CHECK(!RLD_Line2(0,0,1,1, 99, 0));        /* color inválido */
    CHECK(!RLD_Line2(0,0,1,1, -1, 0));
    CHECK(!RLD_Line2(0,0,1,1, RLD_C_RED, -1)); /* persist negativa */
    CHECK(!RLD_Circle2(0,0,-1.0f, RLD_C_RED, 0)); /* radio negativo */
    CHECK(!RLD_Line3(0, p1, RLD_C_RED, 0));   /* puntero nulo */
    CHECK(!RLD_Get(0, 0));                    /* lectura nula/vacía */
    CHECK(RLD_Count() == 0 && RLD_Added() == 0 && RLD_Dropped() == 0);
    CHECK(RLD_ByType(RLD_LINE2) == 0);
    CHECK(RLD_ByType(-1) == -1 && RLD_ByType(99) == -1);
}

static void test_emision_y_orden(void)
{
    RLD_Init();
    CHECK(RLD_Line2(0,0,10,0, RLD_C_RED, 0));
    CHECK(RLD_Box2(1,1,5,5, RLD_C_GREEN, 0));
    CHECK(RLD_Circle2(3,3,2, RLD_C_BLUE, 0));
    const float a[3] = {0,0,0}, b[3] = {2,2,2};
    CHECK(RLD_Line3(a, b, RLD_C_YELLOW, 0));
    CHECK(RLD_Box3(a, b, RLD_C_CYAN, 0));
    CHECK(RLD_Count() == 5 && RLD_Added() == 5);
    CHECK(RLD_ByType(RLD_LINE2) == 1 && RLD_ByType(RLD_BOX3) == 1);

    /* orden de emisión estable y campos exactos */
    RLD_Prim p;
    CHECK(RLD_Get(0, &p) && p.type == RLD_LINE2 && p.color == RLD_C_RED);
    CHECK(p.alpha_q8 == 255 && p.life == 0);
    CHECK(p.a[0] == 0.0f && p.b[0] == 10.0f);
    CHECK(RLD_Get(2, &p) && p.type == RLD_CIRCLE2 && p.b[0] == 2.0f);
    CHECK(RLD_Get(4, &p) && p.type == RLD_BOX3);
    CHECK(p.a[0] == 0.0f && p.b[2] == 2.0f);

    /* BeginFrame purga las efímeras (persist=0 viven SOLO su frame) */
    RLD_BeginFrame();
    CHECK(RLD_Count() == 0 && RLD_Added() == 5);
    CHECK(RLD_ByType(RLD_LINE2) == 0);
}

static void test_persistencia_alpha(void)
{
    RLD_Init();
    CHECK(RLD_Line2(0,0,1,0, RLD_C_RED, 3));   /* vive 3 frames */
    RLD_Prim p;

    /* frame de emisión: alpha 255, life 3 */
    CHECK(RLD_Get(0, &p) && p.life == 3 && p.alpha_q8 == 255);
    RLD_BeginFrame();
    CHECK(RLD_Count() == 1);
    CHECK(RLD_Get(0, &p) && p.life == 2 && p.alpha_q8 == 170); /* 2*255/3 */
    RLD_BeginFrame();
    CHECK(RLD_Get(0, &p) && p.life == 1 && p.alpha_q8 == 85);  /* 1*255/3 */
    RLD_BeginFrame();
    CHECK(RLD_Count() == 0);                    /* caducó */

    /* persist=1: vive exactamente 1 frame más el de emisión... no: 1 frame */
    RLD_Init();
    CHECK(RLD_Line2(0,0,1,0, RLD_C_RED, 1));
    RLD_BeginFrame();
    CHECK(RLD_Count() == 0);                    /* life 1→0: caducada */
}

static void test_presupuesto(void)
{
    RLD_Init();
    for (int i = 0; i < RLD_MAX_PRIMS; i++)
        CHECK(RLD_Line2(0,0,1,0, RLD_C_RED, 0));
    CHECK(RLD_Count() == RLD_MAX_PRIMS && RLD_Added() == RLD_MAX_PRIMS);
    CHECK(!RLD_Line2(0,0,1,0, RLD_C_RED, 0));  /* llena: se descarta la NUEVA */
    CHECK(RLD_Count() == RLD_MAX_PRIMS);
    CHECK(RLD_Added() == RLD_MAX_PRIMS && RLD_Dropped() == 1);
    /* la lista no se reordena: la primera sigue primera */
    RLD_Prim p;
    CHECK(RLD_Get(0, &p) && p.a[0] == 0.0f);
}

/* escenario golden: 4 frames con persistencias, colores y presupuesto */
static void escenario_golden(void)
{
    RLD_Init();
    const float a[3] = {0,0,0}, b[3] = {4,4,4};

    RLD_Line2(0,0,10,10, RLD_C_RED, 0);
    RLD_Box2(1,1,6,6, RLD_C_GREEN, 3);
    RLD_Circle2(3,3,1.5f, RLD_C_BLUE, 2);
    RLD_Line3(a, b, RLD_C_YELLOW, 0);
    trace_add("f0 n=%d d=%d a=%d", RLD_Count(), RLD_Dropped(), RLD_Added());

    RLD_Prim q;
    RLD_BeginFrame();
    int circ_alpha = 0, box_life = 0;
    if (RLD_Get(1, &q)) circ_alpha = q.alpha_q8;
    if (RLD_Get(0, &q)) box_life = q.life;
    trace_add("f1 n=%d circ_alpha=%d box_life=%d", RLD_Count(), circ_alpha, box_life);

    RLD_BeginFrame();
    circ_alpha = 0;
    if (RLD_Get(0, &q)) circ_alpha = q.alpha_q8;
    trace_add("f2 n=%d circ_alpha=%d", RLD_Count(), circ_alpha);

    RLD_BeginFrame();
    trace_add("f3 n=%d", RLD_Count());

    RLD_BeginFrame();
    trace_add("f4 n=%d added=%d dropped=%d", RLD_Count(), RLD_Added(), RLD_Dropped());
}

#ifdef RLD_GEN_GOLDEN
#include <stdlib.h>
int main(void)
{
    escenario_golden();
    FILE* f = fopen("../../test/telemetry/golden/telemetry_debugdraw_trace.golden", "w");
    if (!f) { printf("golden: no se puede escribir\n"); return 1; }
    fputs(g_trace, f);
    fclose(f);
    printf("golden regenerado\n");
    return 0;
}
#else
int main(void)
{
    g_t = GT_New("telemetry rld");

    test_paleta_y_defensivo();
    test_emision_y_orden();
    test_persistencia_alpha();
    test_presupuesto();
    escenario_golden();

    /* golden espejo byte a byte (protocolo de la casa: regen
     * GT_UPDATE_GOLDEN=1; el texto exacto lo produce RLD_GEN_GOLDEN) */
    GT_Golden(g_t, "../../test/telemetry/golden/telemetry_debugdraw_trace.golden",
              g_trace, strlen(g_trace));

    /* presupuesto: emisión de 1024 primitivas + BeginFrame (límite duro) */
    {
        RLD_Init();
        const float p0[3] = {0,0,0}, p1[3] = {1,1,1};
        for (int i = 0; i < RLD_MAX_PRIMS; i++)
            (void)RLD_Line2(0,0,1,0, RLD_C_RED, 0);
        const int FRAMES = 2000;
        double t0 = GT_NowMs();
        for (int k = 0; k < FRAMES; k++) {
            RLD_Line3(p0, p1, RLD_C_RED, 0);
            RLD_BeginFrame();
        }
        double porFrame = (GT_NowMs() - t0) / FRAMES;
        printf("presupuesto rld: emision+BeginFrame = %.4f ms/frame "
               "(contrato <= 0.10)\n", porFrame);
        GT_Budget(g_t, "rld emision 1024+BeginFrame", porFrame, 0.10);
        RLD_Init();
    }

    GT_Summary(g_t);
    int rc = GT_ExitCode(g_t);
    GT_Free(g_t);
    return rc;
}
#endif
