/* test_cam2d.c — oráculo de la capa 2D (contrato S3 §2D). Números exactos. */
#include "../../modulos/camera/src/rlc2.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define TRACE_MAX 4096
static char g_trace[TRACE_MAX];
static int g_pass, g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) g_pass++;                                                \
        else { g_fail++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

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

static int near(float v, float want, float eps)
{
    return fabsf(v - want) <= eps;
}

static void test_defaults_y_seco(void)
{
    RLC2_Init(NULL); /* defaults: drag-center, sin límites, sin márgenes, k=0 */
    float w, h;
    RLC2_GetView(&w, &h);
    CHECK(near(w, 640.0f, 1e-4f) && near(h, 360.0f, 1e-4f));

    /* k=0: seguimiento SECO (la vista va al objetivo en un paso) */
    RLC2_Update(1.0f / 60.0f, 100.0f, 50.0f);
    float cx, cy;
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 100.0f, 1e-4f) && near(cy, 50.0f, 1e-4f));

    float ox, oy;
    RLC2_GetOrigin(&ox, &oy);
    CHECK(near(ox, 100.0f - 320.0f, 1e-4f) && near(oy, 50.0f - 180.0f, 1e-4f));

    /* dt <= 0: paso ignorado */
    RLC2_Update(0.0f, 999.0f, 999.0f);
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 100.0f, 1e-4f));
}

static void test_exponencial(void)
{
    /* k = ln 2, dt = 1 → factor EXACTO 1/2 por paso */
    RLC2_Cfg cfg = {0};
    cfg.smooth_k = 0.6931471805599453f;
    cfg.view_w = 640; cfg.view_h = 360;
    RLC2_Init(&cfg);
    RLC2_Update(1.0f, 100.0f, 0.0f);
    float cx, cy;
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 50.0f, 1e-3f));
    RLC2_Update(1.0f, 100.0f, 0.0f);
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 75.0f, 1e-3f));
    RLC2_Update(1.0f, 100.0f, 0.0f);
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 87.5f, 1e-3f));

    /* invariante de dt: dos pasos de 0.5 ≈ un paso de 1 (misma k) */
    RLC2_Init(&cfg);
    RLC2_Update(1.0f, 100.0f, 0.0f);
    float one, cx2;
    RLC2_GetCenter(&one, &cy);
    RLC2_Init(&cfg);
    RLC2_Update(0.5f, 100.0f, 0.0f);
    RLC2_Update(0.5f, 100.0f, 0.0f);
    RLC2_GetCenter(&cx2, &cy);
    CHECK(near(one, cx2, 1e-3f)); /* 50 vs 2 pasos: (0.5 + 0.75)/2... ver abajo */
}

static void test_drag_margins(void)
{
    RLC2_Cfg cfg = {0};
    cfg.smooth_k = 0.6931471805599453f; /* factor 1/2 por paso de 1 s */
    cfg.view_w = 640; cfg.view_h = 360;
    cfg.margins.left = 20; cfg.margins.right = 20;
    cfg.margins.top = 20; cfg.margins.bottom = 20;
    RLC2_Init(&cfg);

    /* objetivo DENTRO del margen (rel 10 < 20): la vista NO se mueve */
    RLC2_Update(1.0f, 10.0f, 0.0f);
    float cx, cy;
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 0.0f, 1e-4f));

    /* objetivo LEJOS: solo el exceso (100) arrastra → 50 tras un paso */
    RLC2_Update(1.0f, 120.0f, 0.0f);
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 50.0f, 1e-3f));
    /* segundo paso: rel 70, exceso 50 → deseado 100 → 75 */
    RLC2_Update(1.0f, 120.0f, 0.0f);
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 75.0f, 1e-3f));

    /* márgenes asimétricos: izquierda 40, derecha 10 */
    RLC2_Cfg m2 = cfg;
    m2.margins.left = 40; m2.margins.right = 10;
    RLC2_Init(&m2);
    RLC2_Update(1.0f, -30.0f, 0.0f); /* rel -30 dentro del margen izq (40) */
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 0.0f, 1e-4f));
    RLC2_Update(1.0f, -60.0f, 0.0f); /* exceso -20 → -10 */
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, -10.0f, 1e-3f));
    RLC2_Update(1.0f, 60.0f, 0.0f); /* rel 70, exceso 60: deseado 50 → 20 */
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 20.0f, 1e-3f));
}

static void test_limites(void)
{
    RLC2_Cfg cfg = {0};
    cfg.view_w = 200; cfg.view_h = 100;
    cfg.limits.left = 0; cfg.limits.top = 0;
    cfg.limits.right = 600; cfg.limits.bottom = 300;
    RLC2_Init(&cfg);

    /* drag-center: centro clamped a [100, 500] x [50, 250] */
    RLC2_Update(1.0f, 1000.0f, -500.0f);
    float cx, cy, ox, oy;
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 500.0f, 1e-4f) && near(cy, 50.0f, 1e-4f));
    RLC2_GetOrigin(&ox, &oy);
    CHECK(near(ox, 400.0f, 1e-4f) && near(oy, 0.0f, 1e-4f));

    /* teleport también clampa */
    RLC2_Teleport(900.0f, 900.0f);
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 500.0f, 1e-4f) && near(cy, 250.0f, 1e-4f));

    /* fixed-top-left: origen clamped a [0, 400] x [0, 200] */
    RLC2_Cfg fx = cfg;
    fx.anchor = RLC2_ANCHOR_FIXED_TOPLEFT;
    RLC2_Init(&fx);
    RLC2_Update(1.0f, 1000.0f, -100.0f);
    RLC2_GetOrigin(&ox, &oy);
    CHECK(near(ox, 400.0f, 1e-4f) && near(oy, 0.0f, 1e-4f));
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 500.0f, 1e-4f) && near(cy, 50.0f, 1e-4f));

    /* vista más grande que los límites: centrado forzado */
    RLC2_Cfg big = cfg;
    big.view_w = 1000; big.view_h = 500;
    RLC2_Init(&big);
    RLC2_Update(1.0f, 100.0f, 100.0f);
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 300.0f, 1e-4f) && near(cy, 150.0f, 1e-4f));
}

static void test_zoom_por_eje(void)
{
    RLC2_Cfg cfg = {0};
    cfg.view_w = 400; cfg.view_h = 200;
    cfg.zoom_x = 2.0f; cfg.zoom_y = 4.0f;
    cfg.limits.left = 0; cfg.limits.top = 0;
    cfg.limits.right = 300; cfg.limits.bottom = 100;
    RLC2_Init(&cfg);

    /* vista efectiva 200x50 → centro clamped a [100,200] x [25,75] */
    float w, h;
    RLC2_GetView(&w, &h);
    CHECK(near(w, 200.0f, 1e-4f) && near(h, 50.0f, 1e-4f));

    RLC2_Update(1.0f, 500.0f, -20.0f);
    float cx, cy;
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 200.0f, 1e-4f) && near(cy, 25.0f, 1e-4f));

    /* zoom inválido NO cambia el zoom actual */
    RLC2_SetZoom(-1.0f, 0.0f);
    RLC2_GetView(&w, &h);
    CHECK(near(w, 200.0f, 1e-4f) && near(h, 50.0f, 1e-4f));
    RLC2_SetZoom(1.0f, 1.0f);
    RLC2_GetView(&w, &h);
    CHECK(near(w, 400.0f, 1e-4f) && near(h, 200.0f, 1e-4f));
}

static void test_teleport_resetea(void)
{
    RLC2_Cfg cfg = {0};
    cfg.smooth_k = 0.6931471805599453f;
    cfg.view_w = 640; cfg.view_h = 360;
    RLC2_Init(&cfg);
    RLC2_Update(1.0f, 100.0f, 0.0f); /* 50 */
    RLC2_Teleport(0.0f, 0.0f);       /* ancla sin suavizado */
    float cx, cy;
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 0.0f, 1e-5f) && near(cy, 0.0f, 1e-5f));
    /* tras teleport, el suavizado parte del punto anclado (sin salto raro) */
    RLC2_Update(1.0f, 100.0f, 0.0f);
    RLC2_GetCenter(&cx, &cy);
    CHECK(near(cx, 50.0f, 1e-3f));
}

/* escenario golden: 6 frames con target, zoom, límites y teleport */
static void escenario_golden(void)
{
    RLC2_Cfg cfg = {0};
    cfg.smooth_k = 0.6931471805599453f;
    cfg.view_w = 640; cfg.view_h = 360;
    cfg.margins.right = 20; cfg.margins.left = 20;
    cfg.margins.top = 20; cfg.margins.bottom = 20;
    cfg.limits.left = 0; cfg.limits.top = 0;
    cfg.limits.right = 1280; cfg.limits.bottom = 720;
    RLC2_Init(&cfg);

    for (int f = 0; f < 6; f++) {
        if (f == 3) RLC2_SetZoom(2.0f, 1.0f);
        if (f == 5) RLC2_Teleport(640.0f, 360.0f);
        RLC2_Update(1.0f, (float)(200 + f * 250), (float)(100 + f * 60));
        float cx, cy, ox, oy;
        RLC2_GetCenter(&cx, &cy);
        RLC2_GetOrigin(&ox, &oy);
        long cx2 = (long)(cx * 100.0f + (cx >= 0 ? 0.5f : -0.5f));
        long cy2 = (long)(cy * 100.0f + (cy >= 0 ? 0.5f : -0.5f));
        long ox2 = (long)(ox * 100.0f + (ox >= 0 ? 0.5f : -0.5f));
        long oy2 = (long)(oy * 100.0f + (oy >= 0 ? 0.5f : -0.5f));
        trace_add("frame %d center=%ld,%ld origin=%ld,%ld", f, cx2, cy2, ox2, oy2);
    }
}

#ifdef RLC2_GEN_GOLDEN
#include <stdlib.h>
int main(void)
{
    escenario_golden();
    FILE* f = fopen("../../test/camera/golden/camera_cam2d_trace.golden", "w");
    if (!f) { printf("golden: no se puede escribir\n"); return 1; }
    fputs(g_trace, f);
    fclose(f);
    printf("golden regenerado\n");
    return 0;
}
#else
int main(void)
{
    test_defaults_y_seco();
    test_exponencial();
    test_drag_margins();
    test_limites();
    test_zoom_por_eje();
    test_teleport_resetea();
    escenario_golden();

    char golden[TRACE_MAX] = {0};
    FILE* f = fopen("../../test/camera/golden/camera_cam2d_trace.golden", "r");
    if (!f) {
        printf("FAIL golden: no existe\n");
        g_fail++;
    } else {
        size_t n = fread(golden, 1, TRACE_MAX - 1, f);
        golden[n] = 0;
        fclose(f);
        if (strcmp(golden, g_trace) != 0) {
            printf("FAIL golden espejo\n--- esperado ---\n%s\n--- obtenido ---\n%s\n", golden, g_trace);
            g_fail++;
        }
    }

    printf("rlc2 oracle: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
#endif
