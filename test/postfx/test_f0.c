/* test_f0.c — oraculo F0 (gtest) de postfx v0.5.0: orden de cadena en
 * datos (RLP_Reorder/RLP_GetAt), ACES Q16 entera (tabla congelada de 256
 * valores), transiciones RLPX (maquina de estados entera) y presupuesto.
 * Sale 0 solo si TODO paso. */
#include "../../modules/postfx/src/rlp.h"
#include "../../modules/postfx/src/rlpf.h"
#include "gtest.h"

#include <stdio.h>
#include <string.h>

/* tabla ACES congelada (oraculo externo: misma formula Q16, generada y
 * verificada monotona) — el modulo la reproduce byte a byte */
static const unsigned char ACES_ESPERADA[256] = {
      0,   0,   0,   1,   1,   2,   3,   4,   5,   6,   7,   8,  10,  11,  13,  14,
     16,  17,  19,  20,  22,  24,  25,  27,  29,  31,  32,  34,  36,  38,  40,  41,
     43,  45,  47,  49,  50,  52,  54,  56,  57,  59,  61,  63,  64,  66,  68,  69,
     71,  73,  74,  76,  77,  79,  81,  82,  84,  85,  87,  88,  90,  91,  92,  94,
     95,  97,  98,  99, 101, 102, 103, 105, 106, 107, 108, 110, 111, 112, 113, 114,
    115, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131,
    132, 133, 134, 135, 136, 137, 138, 138, 139, 140, 141, 142, 143, 143, 144, 145,
    146, 147, 147, 148, 149, 150, 150, 151, 152, 152, 153, 154, 155, 155, 156, 157,
    157, 158, 158, 159, 160, 160, 161, 162, 162, 163, 163, 164, 165, 165, 166, 166,
    167, 167, 168, 168, 169, 169, 170, 170, 171, 171, 172, 172, 173, 173, 174, 174,
    175, 175, 176, 176, 177, 177, 178, 178, 178, 179, 179, 180, 180, 181, 181, 181,
    182, 182, 183, 183, 183, 184, 184, 185, 185, 185, 186, 186, 186, 187, 187, 187,
    188, 188, 188, 189, 189, 189, 190, 190, 190, 191, 191, 191, 192, 192, 192, 193,
    193, 193, 194, 194, 194, 194, 195, 195, 195, 196, 196, 196, 196, 197, 197, 197,
    198, 198, 198, 198, 199, 199, 199, 199, 200, 200, 200, 200, 201, 201, 201, 201,
    202, 202, 202, 202, 203, 203, 203, 203, 203, 204, 204, 204, 204, 205, 205, 205,};

static void tests_aces(GTTester* t)
{
    RLPF_ToneCfg cfg = { RLPF_TM_ACES, 256 };
    RLPF_SetTonemap(&cfg);
    GT_Check(t, RLPF_TonemapCfg()->curve == RLPF_TM_ACES, "aces: cfg aceptada");
    for (int v = 0; v < 256; v++) {
        unsigned char got = RLPF_ToneLuma((unsigned char)v, RLPF_TM_ACES, 256);
        if (got != ACES_ESPERADA[v]) {
            GT_Check(t, 0, "ACES[%d] = %d, esperada %d", v, got,
                     ACES_ESPERADA[v]);
            return;
        }
    }
    GT_Check(t, 1, "ACES: 256/256 bytes de la tabla congelada");
    /* f(0)=0 y techo razonable del fitted (0.804 → ~205) */
    GT_CheckEqI64(t, RLPF_ToneLuma(0, RLPF_TM_ACES, 256), 0, "ACES f(0)=0");
    GT_CheckEqI64(t, RLPF_ToneLuma(255, RLPF_TM_ACES, 256), 205,
                  "ACES f(255)=205");
    /* exposure 128 (mitad) escala la entrada */
    GT_Check(t, RLPF_ToneLuma(255, RLPF_TM_ACES, 128)
                 < RLPF_ToneLuma(255, RLPF_TM_ACES, 256),
             "ACES: exposure menor → salida menor");
    /* cfg invalida rechazada */
    RLPF_ToneCfg bad = { 9, 256 };
    RLPF_SetTonemap(&bad);
    GT_Check(t, RLPF_TonemapCfg()->curve == RLPF_TM_ACES,
             "ACES: curve fuera de enum rechazada");
}

static void tests_orden(GTTester* t)
{
    RLP_Init();
    RLP_Add(RLP_QUANTIZE, 0.8f, RLP_PRI_HIGH);
    RLP_Add(RLP_DITHER, 0.5f, RLP_PRI_HIGH);
    RLP_Add(RLP_SCANLINE, 0.6f, RLP_PRI_MID);
    RLP_Add(RLP_VIGNETTE, 0.4f, RLP_PRI_MID);
    RLP_Add(RLP_BLOOM, 0.7f, RLP_PRI_MID);
    /* default canonico: el orden del enum entre los presentes */
    int want[] = { RLP_QUANTIZE, RLP_DITHER, RLP_SCANLINE, RLP_VIGNETTE, RLP_BLOOM };
    for (int i = 0; i < 5; i++) {
        RLP_Eff e;
        GT_CheckEqI64(t, RLP_GetAt(i, &e), 1, "GetAt en rango");
        GT_CheckEqI64(t, e.type, want[i], "orden canonico por defecto");
    }
    GT_CheckEqI64(t, RLP_GetAt(5, 0), 0, "GetAt fuera de rango");
    /* mover bloom al frente: la cadena es permutacion de presentes */
    GT_CheckEqI64(t, RLP_Reorder(RLP_BLOOM, 0), 0, "Reorder OK");
    RLP_Eff e;
    RLP_GetAt(0, &e);
    GT_CheckEqI64(t, e.type, RLP_BLOOM, "bloom ahora primero");
    RLP_GetAt(4, &e);
    GT_CheckEqI64(t, e.type, RLP_VIGNETTE, "vignette al final");
    /* Get (ranura de tipo) intacto: el tipo mantiene SUS propiedades */
    RLP_Get(RLP_BLOOM, &e);
    GT_CheckEqI64(t, e.type, RLP_BLOOM, "Get por tipo intacto");
    GT_CheckEqF64(t, e.intensity, 0.7, 1e-6, "intensidad intacta tras Reorder");
    GT_CheckEqI64(t, RLP_Reorder(RLP_PALETTE, 0), -1, "Reorder tipo ausente");
    /* volver al canonico: mover bloom al final */
    RLP_Reorder(RLP_BLOOM, 4);
    RLP_GetAt(0, &e);
    GT_CheckEqI64(t, e.type, RLP_QUANTIZE, "canonico restaurado");
}

static void tests_transiciones(GTTester* t)
{
    RLPX_Cancel();
    GT_CheckEqI64(t, RLPX_AlphaQ8(), 0, "sin transicion: alpha 0");
    GT_CheckEqI64(t, RLPX_Start(RLPX_FADE_OUT, 0), -1, "duracion 0 invalida");
    GT_CheckEqI64(t, RLPX_Start(9, 10), -1, "tipo invalido");
    /* FADE_OUT: alpha = 255*e/d, hold en negro */
    GT_CheckEqI64(t, RLPX_Start(RLPX_FADE_OUT, 10), 0, "fade_out arranca");
    for (int i = 0; i < 3; i++) RLPX_Tick();
    GT_CheckEqI64(t, RLPX_AlphaQ8(), 76, "fade_out: alpha 76 a 3/10");
    for (int i = 0; i < 7; i++) RLPX_Tick();
    GT_CheckEqI64(t, RLPX_AlphaQ8(), 255, "fade_out: negro a 10/10");
    GT_CheckEqI64(t, RLPX_Active(), 1, "fade_out DONE queda activo (negro)");
    RLPX_Tick(); RLPX_Tick();
    GT_CheckEqI64(t, RLPX_AlphaQ8(), 255, "fade_out: hold negro");
    /* FADE_IN parte de negro y libera */
    GT_CheckEqI64(t, RLPX_Start(RLPX_FADE_IN, 10), 0, "fade_in arranca");
    GT_CheckEqI64(t, RLPX_AlphaQ8(), 255, "fade_in empieza en negro");
    for (int i = 0; i < 5; i++) RLPX_Tick();
    GT_CheckEqI64(t, RLPX_AlphaQ8(), 128, "fade_in: alpha 128 a 5/10 (255-127 entera)");
    for (int i = 0; i < 5; i++) RLPX_Tick();
    GT_CheckEqI64(t, RLPX_Active(), 0, "fade_in libera al terminar");
    GT_CheckEqI64(t, RLPX_AlphaQ8(), 0, "fade_in: alpha 0 al liberar");
    /* FLASH: pico en d/4 */
    GT_CheckEqI64(t, RLPX_Start(RLPX_FLASH, 8), 0, "flash arranca");
    RLPX_Tick(); RLPX_Tick();
    GT_CheckEqI64(t, RLPX_AlphaQ8(), 255, "flash: pico en el cuarto");
    for (int i = 0; i < 6; i++) RLPX_Tick();
    GT_CheckEqI64(t, RLPX_Active(), 0, "flash libera");
    /* Cancel */
    RLPX_Start(RLPX_FADE_OUT, 100);
    RLPX_Tick();
    RLPX_Cancel();
    GT_CheckEqI64(t, RLPX_AlphaQ8(), 0, "cancel: alpha 0");
    /* reinicio sobre activa: reinicia la misma */
    RLPX_Start(RLPX_FADE_OUT, 10);
    RLPX_Tick(); RLPX_Tick();
    RLPX_Start(RLPX_FADE_OUT, 10);
    GT_CheckEqI64(t, RLPX_AlphaQ8(), 0, "start sobre activa reinicia");
    RLPX_Cancel();
}

static void tests_presupuesto(GTTester* t)
{
    RLP_Init();
    for (int ty = 0; ty < 6; ty++)
        RLP_Add(ty, 0.5f, RLP_PRI_LOW);
    double best = 1e9;
    for (int r = 0; r < 1000; r++) {
        double t0 = GT_NowMs();
        for (int k = 0; k < 100; k++) RLP_Tick();
        double per = (GT_NowMs() - t0) / 100.0;
        if (per < best) best = per;
    }
    GT_Budget(t, "RLP_Tick decision", best, 0.01);

    best = 1e9;
    RLPX_Start(RLPX_FADE_OUT, 3600);
    for (int r = 0; r < 1000; r++) {
        double t0 = GT_NowMs();
        for (int k = 0; k < 100; k++) { RLPX_Tick(); RLPX_AlphaQ8(); }
        double per = (GT_NowMs() - t0) / 100.0;
        if (per < best) best = per;
    }
    RLPX_Cancel();
    GT_Budget(t, "RLPX_Tick+AlphaQ8", best, 0.001);
}

/* --------------------------------------------------------------- golden */
/* traza determinista: cadena con Reorder + degradacion de presupuesto +
 * tonemap ACES sobre un gradiente fijo + transicion scriptada            */
static void golden_run(GTTester* t)
{
    RLP_Init();
    RLP_Add(RLP_QUANTIZE, 0.8f, RLP_PRI_HIGH);
    RLP_Add(RLP_DITHER, 0.5f, RLP_PRI_HIGH);
    RLP_Add(RLP_SCANLINE, 0.6f, RLP_PRI_MID);
    RLP_Add(RLP_VIGNETTE, 0.4f, RLP_PRI_MID);
    RLP_Add(RLP_BLOOM, 0.7f, RLP_PRI_LOW);
    RLP_SetBudget(0.09f);                 /* bloom (0.15) no cabe: se sacrificia */
    RLP_Tick();
    GT_CheckEqI64(t, RLP_ActiveN(), 4, "degradacion: bloom fuera del budget");

    /* gradiente fijo 64x4 RGBA */
    unsigned char px[64 * 4 * 4];
    for (int x = 0; x < 64; x++)
        for (int y = 0; y < 4; y++) {
            unsigned char* p = px + (y * 64 + x) * 4;
            p[0] = (unsigned char)(x * 4);
            p[1] = (unsigned char)(x * 2);
            p[2] = (unsigned char)(255 - x * 4);
            p[3] = 255;
        }
    RLPF_ToneCfg cfg = { RLPF_TM_ACES, 256 };
    RLPF_SetTonemap(&cfg);
    RLPF_BeginFrame();
    RLPF_RunHook(RLPF_POST_TRANSPARENT);
    RLPF_EndFrame(px, 64, 4);

    /* transicion scriptada: 6 frames de fade_out desde la mitad */
    RLPX_Start(RLPX_FADE_OUT, 10);
    for (int i = 0; i < 5; i++) RLPX_Tick();

    char trace[2048];
    int n = 0;
    for (int i = 0; i < RLP_N(); i++) {
        RLP_Eff e;
        RLP_GetAt(i, &e);
        n += sprintf(trace + n, "%d:%d:%.2f:%d ", e.type, e.active,
                     (double)e.intensity, (int)(e.intensity * 100));
    }
    n += sprintf(trace + n, "| aces ");
    for (int i = 0; i < 64; i += 8)
        n += sprintf(trace + n, "%02x%02x%02x ", px[i * 4], px[i * 4 + 1],
                     px[i * 4 + 2]);
    n += sprintf(trace + n, "| x a=%d act=%d", RLPX_AlphaQ8(), RLPX_Active());
    RLPX_Cancel();
    GT_GoldenText(t, "../../test/postfx/golden/postfx_f0_trace.golden", trace);
}

/* ----------------------------------------------------------------- fuzz */
static int fuzz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud)
{
    (void)caso; (void)ud;
    static int orden[6];
    switch (a % 7) {
    case 0: RLP_Add((int)(b % 6), (float)(b % 128) / 128.0f, (int)(a % 3)); break;
    case 1: RLP_SetIntensity((int)(b % 6), (float)(a % 256) / 256.0f); break;
    case 2: RLP_SetActive((int)(b % 6), (int)(a & 1)); break;
    case 3: RLP_SetBudget((float)(b % 32) / 16.0f); break;
    case 4: RLP_Tick(); {
            /* invariante: usados <= presupuesto (0 = sin limite) */
            float u = RLP_BudgetUsed(), lim = RLP_BudgetSum();
            if (lim > 0.0f && u > lim + 0.0001f) return 50;
            break;
        }
    case 5: { /* Reorder y verificar permutacion de presentes */
            int ty = (int)(b % 6);
            if (RLP_Reorder(ty, (int)(a % 6)) == 0) {
                int n = 0;
                for (int i = 0; i < RLP_N(); i++) {
                    RLP_Eff e;
                    if (!RLP_GetAt(i, &e)) return 51;
                    orden[n++] = e.type;
                    for (int j = 0; j < n - 1; j++)
                        if (orden[j] == e.type) return 52;   /* duplicado */
                }
            }
            break;
        }
    default: { /* transiciones */
            if (b & 1u) RLPX_Start((int)((b >> 4) % 3) + 1, (int)(a % 360) + 1);
            else RLPX_Tick();
            int al = RLPX_AlphaQ8();
            if (al < 0 || al > 255) return 53;
            break;
        }
    }
    return 0;
}

static void fuzz_run(GTTester* t)
{
    RLP_Init();
    RLPX_Cancel();
    GT_Fuzz(t, "postfx F0", 0xB100B7u, 20000u, fuzz_op, 0);
    RLPX_Cancel();
}

static void tests_grid(GTTester* t)
{
    GT_CheckEqF64(t, RLPF_GridLineWidth(10.0f, 0.01f), 0.1, 1e-6,
                  "grid: ancho = distancia * pixelScale");
    GT_CheckEqF64(t, RLPF_GridLineWidth(0.0f, 0.01f), 1e-6, 1e-9,
                  "grid: ancho mínimo");
    GT_CheckEqF64(t, RLPF_GridLineWidth(-1.0f, 0.01f), 0.0, 1e-9,
                  "grid: distancia negativa = 0");
    GT_CheckEqF64(t, RLPF_GridMask(0.0f, 0.1f, 1.0f), 1.0, 1e-6,
                  "grid: centro de línea = 1");
    GT_CheckEqF64(t, RLPF_GridMask(1.0f, 0.1f, 1.0f), 1.0, 1e-6,
                  "grid: siguiente línea = 1");
    GT_CheckEqF64(t, RLPF_GridMask(0.5f, 0.1f, 1.0f), 0.0, 1e-6,
                  "grid: entre líneas = 0");
    GT_CheckEqF64(t, RLPF_GridMask(0.025f, 0.1f, 1.0f), 0.5, 1e-6,
                  "grid: smoothstep en medio ancho = 0.5");
    GT_CheckEqF64(t, RLPF_GridMask2(0.0f, 0.0f, 0.1f, 1.0f), 1.0, 1e-6,
                  "grid2D: intersección = 1");
    GT_CheckEqF64(t, RLPF_GridMask2(0.5f, 0.0f, 0.1f, 1.0f), 1.0, 1e-6,
                  "grid2D: línea Z = 1");
    GT_CheckEqF64(t, RLPF_GridMask2(0.5f, 0.5f, 0.1f, 1.0f), 0.0, 1e-6,
                  "grid2D: entre líneas = 0");
    GT_CheckEqF64(t, RLPF_GridMask(0.0f, 0.0f, 1.0f), 0.0, 1e-9,
                  "grid: lineWidth 0 = 0");
    GT_CheckEqF64(t, RLPF_GridMask(0.0f, 0.1f, 0.0f), 0.0, 1e-9,
                  "grid: gridSize 0 = 0");
    GT_Check(t, RLPF_GridMask(0.025f, 0.1f, 1.0f) ==
                RLPF_GridMask(0.025f, 0.1f, 1.0f),
             "grid: determinismo exacto");
}

int main(void)
{
    int rc = 0;
    struct { const char* nombre; void (*fn)(GTTester*); } bates[] = {
        { "postfx F0 aces", tests_aces },
        { "postfx F0 orden", tests_orden },
        { "postfx F0 transiciones", tests_transiciones },
        { "postfx F0 grid", tests_grid },
        { "postfx F0 presupuesto", tests_presupuesto },
        { "postfx F0 golden", golden_run },
        { "postfx F0 fuzz", fuzz_run },
    };
    for (unsigned i = 0; i < sizeof bates / sizeof bates[0]; i++) {
        GTTester* t = GT_New(bates[i].nombre);
        bates[i].fn(t);
        GT_Summary(t);
        rc |= GT_ExitCode(t);
        GT_Free(t);
    }
    return rc;
}
