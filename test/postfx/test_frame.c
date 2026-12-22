/* rlpf — oráculo de la capa frame (contrato S2). Sin ventana.
 *
 * Cubre: asignación de hooks y defaults, recursos on-demand (marcados
 * UNA vez por frame y solo si alguien los declara), orden de hooks en
 * EndFrame, integración con la cadena RLP (activos por presupuesto),
 * tonemap final fijo (tabla exacta de valores Q8) y GOLDEN ESPEJO de
 * una secuencia de frames determinista.
 */
#define _POSIX_C_SOURCE 199309L

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "rlpf.h"
#include "rlp.h"

static int g_pass;
static int g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) {                                                        \
            g_pass++;                                                      \
        } else {                                                           \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

#define TRACE_MAX 4096
static char g_trace[TRACE_MAX];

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

static void test_hooks_defaults(void) {
    CHECK(RLPF_HookOf(RLP_QUANTIZE) == RLPF_FINAL); /* default */
    RLPF_Assign(RLP_QUANTIZE, RLPF_POST_OPAQUE);
    CHECK(RLPF_HookOf(RLP_QUANTIZE) == RLPF_POST_OPAQUE);
    RLPF_Assign(99, RLPF_PRE_OPAQUE); /* tipo inválido: ignorado */
    CHECK(RLPF_HookOf(99) == RLPF_FINAL);
    CHECK(RLPF_NeedsOf(RLP_QUANTIZE) == 0);
    RLPF_SetNeeds(RLP_QUANTIZE, RLPF_RES_SCREEN | RLPF_RES_DEPTH);
    CHECK(RLPF_NeedsOf(RLP_QUANTIZE) == (RLPF_RES_SCREEN | RLPF_RES_DEPTH));
    RLPF_SetNeeds(RLP_QUANTIZE, 0);
}

static void test_tonemap_tabla(void) {
    RLPF_ToneCfg cfg = { RLPF_TM_LINEAR, 256 };
    RLPF_SetTonemap(&cfg);
    CHECK(RLPF_ToneLuma(100, RLPF_TM_LINEAR, 256) == 100);

    cfg.curve = RLPF_TM_REINHARDT;
    RLPF_SetTonemap(&cfg);
    /* R(0)=0, R(255)=127 (mitad en Q8), R(127)=~85 */
    CHECK(RLPF_ToneLuma(0, RLPF_TM_REINHARDT, 256) == 0);
    CHECK(RLPF_ToneLuma(255, RLPF_TM_REINHARDT, 256) == 127);
    CHECK(RLPF_ToneLuma(127, RLPF_TM_REINHARDT, 256) == 84);
    /* exposición x2: R(255*2 acotado) = 127 */
    CHECK(RLPF_ToneLuma(200, RLPF_TM_REINHARDT, 512) == 127);

    cfg.curve = RLPF_TM_FILMIC;
    RLPF_SetTonemap(&cfg);
    CHECK(RLPF_ToneLuma(63, RLPF_TM_FILMIC, 256) == 63);  /* sombras */
    CHECK(RLPF_ToneLuma(64, RLPF_TM_FILMIC, 256) == 64);
    CHECK(RLPF_ToneLuma(160, RLPF_TM_FILMIC, 256) == 128); /* rodilla */
    CHECK(RLPF_ToneLuma(255, RLPF_TM_FILMIC, 256) == 151); /* hombro */

    cfg.curve = (RLPF_ToneCurve)9; /* curva inválida: se ignora */
    RLPF_SetTonemap(&cfg);
    CHECK(RLPF_TonemapCfg()->curve == RLPF_TM_FILMIC);

    cfg.curve = RLPF_TM_LINEAR;
    cfg.exposure_q8 = 0; /* inválida: se ignora */
    RLPF_SetTonemap(&cfg);
    CHECK(RLPF_TonemapCfg()->exposure_q8 == 256);
}

static void test_on_demand_y_orden(void) {
    RLP_Init();
    RLP_Add(RLP_QUANTIZE, 0.8f, RLP_PRI_HIGH);
    RLP_Add(RLP_VIGNETTE, 0.5f, RLP_PRI_HIGH);
    RLPF_Assign(RLP_QUANTIZE, RLPF_POST_OPAQUE);
    RLPF_Assign(RLP_VIGNETTE, RLPF_FINAL);
    RLPF_SetNeeds(RLP_QUANTIZE, RLPF_RES_SCREEN);
    RLPF_SetNeeds(RLP_VIGNETTE, RLPF_RES_HISTORY);

    RLPF_BeginFrame();
    /* frame 1: ambos activos */
    RLP_Tick();

    unsigned char px[4] = { 200, 100, 50, 255 };
    RLPF_EndFrame(px, 1, 1);

    const RLPF_Stats* st = RLPF_GetStats();
    CHECK(st->runs[RLPF_POST_OPAQUE] == 1);
    CHECK(st->runs[RLPF_FINAL] == 1);
    CHECK(st->runs[RLPF_PRE_OPAQUE] == 1);
    CHECK(st->res_materialized[0] == 1); /* screen 1 vez */
    CHECK(st->res_materialized[2] == 1); /* history 1 vez */
    CHECK(st->res_materialized[1] == 0); /* depth nadie lo pidió */
    CHECK(st->blits == 2);
    CHECK(st->tonemaps == 1);

    trace_add("f1 screen=%u depth=%u hist=%u blits=%u",
              st->res_materialized[0], st->res_materialized[1],
              st->res_materialized[2], st->blits);

    /* frame 2: RLPF_BeginFrame limpia los contadores del frame */
    RLPF_BeginFrame();
    st = RLPF_GetStats();
    CHECK(st->res_materialized[0] == 0 && st->blits == 0);

    trace_add("f2 tonemaps=%u", st->tonemaps);
}

/* escenario golden: 3 frames con cadena y presupuesto cambiantes */
static void escenario_golden(void) {
    RLP_Init();
    RLP_Add(RLP_QUANTIZE, 0.9f, RLP_PRI_HIGH);
    RLP_Add(RLP_DITHER, 0.4f, RLP_PRI_HIGH);
    RLP_Add(RLP_VIGNETTE, 0.6f, RLP_PRI_LOW);
    RLPF_Assign(RLP_QUANTIZE, RLPF_POST_OPAQUE);
    RLPF_Assign(RLP_DITHER, RLPF_POST_OPAQUE);
    RLPF_Assign(RLP_VIGNETTE, RLPF_FINAL);
    RLPF_SetNeeds(RLP_QUANTIZE, RLPF_RES_SCREEN);
    RLPF_SetNeeds(RLP_DITHER, RLPF_RES_SCREEN | RLPF_RES_DEPTH);

    RLPF_ToneCfg cfg = { RLPF_TM_REINHARDT, 256 };
    RLPF_SetTonemap(&cfg);

    unsigned char px[4] = { 200, 120, 60, 255 };
    for (int f = 0; f < 3; f++) {
        RLP_Tick();
        RLPF_BeginFrame();
        px[0] = (unsigned char)(200 - f * 20);
        RLPF_EndFrame(px, 1, 1);
        const RLPF_Stats* st = RLPF_GetStats();
        trace_add("frame %d screen=%u depth=%u blits=%u tonemaps=%u px=%u",
                  f, st->res_materialized[0], st->res_materialized[1],
                  st->blits, st->tonemaps, (unsigned)px[0]);
    }
}

int main(void) {
    test_hooks_defaults();
    test_tonemap_tabla();
    test_on_demand_y_orden();

    memset(g_trace, 0, sizeof g_trace);
    escenario_golden();

#ifdef RLPF_GEN_GOLDEN
    FILE* out = fopen("../../test/postfx/golden/postfx_frame_trace.golden", "w");
    if (!out) return 1;
    fputs(g_trace, out);
    fclose(out);
    printf("golden regenerado\n");
    return 0;
#else
    FILE* f = fopen("../../test/postfx/golden/postfx_frame_trace.golden", "r");
    if (!f) {
        printf("FAIL golden: no existe\n");
        g_fail++;
    } else {
        char golden[TRACE_MAX];
        size_t n = fread(golden, 1, sizeof golden - 1, f);
        golden[n] = '\0';
        fclose(f);
        if (strcmp(golden, g_trace) != 0) {
            printf("FAIL golden espejo\n--- esperado ---\n%s\n--- obtenido ---\n%s\n", golden, g_trace);
            g_fail++;
        } else {
            g_pass++;
        }
    }

    printf("rlpf oracle: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
#endif
}
