/* rlpf — núcleo C99 de la capa frame. Ver rlpf.h y docs/FRAME.md. */
#include "rlpf.h"

#include <string.h>
#include <math.h>

#ifndef RLP_DISABLED
#include "rlp.h"
#endif

/* tablas por tipo de efecto RLP (16 tipos max, igual que RLP_MAX) */
#define RLPF_MAX_TYPES 16

static RLPF_Hook s_hook_of[RLPF_MAX_TYPES];
static unsigned char s_hook_set[RLPF_MAX_TYPES];
static unsigned  s_needs_of[RLPF_MAX_TYPES];
static RLPF_ToneCfg s_tone = { RLPF_TM_LINEAR, 256 };

static RLPF_Stats s_stats;

static bool type_ok(int t) { return t >= 0 && t < RLPF_MAX_TYPES; }

void RLPF_Assign(int rlp_type, RLPF_Hook hook) {
    if (!type_ok(rlp_type) || (unsigned)hook >= RLPF_HOOK_COUNT) return;
    s_hook_of[rlp_type] = hook;
    s_hook_set[rlp_type] = 1;
}

RLPF_Hook RLPF_HookOf(int rlp_type) {
    if (!type_ok(rlp_type)) return RLPF_FINAL;
    return s_hook_set[rlp_type] ? s_hook_of[rlp_type] : RLPF_FINAL;
}

void RLPF_SetNeeds(int rlp_type, unsigned res_mask) {
    if (type_ok(rlp_type)) s_needs_of[rlp_type] = res_mask & 7u;
}

unsigned RLPF_NeedsOf(int rlp_type) {
    return type_ok(rlp_type) ? s_needs_of[rlp_type] : 0u;
}

void RLPF_SetTonemap(const RLPF_ToneCfg* cfg) {
    if (!cfg || cfg->curve > RLPF_TM_ACES || cfg->exposure_q8 == 0) return;
    s_tone = *cfg;
}

const RLPF_ToneCfg* RLPF_TonemapCfg(void) { return &s_tone; }

void RLPF_BeginFrame(void) {
    memset(&s_stats, 0, sizeof s_stats);
}

void RLPF_RunHook(RLPF_Hook hook) {
    if ((unsigned)hook >= RLPF_HOOK_COUNT) return;
    s_stats.runs[hook]++;

#ifndef RLP_DISABLED
    /* RLP_Get indexa por ranura de TIPO (no por posición en la cadena):
       recorrer todas las ranuras es el orden canónico de los presentes. */
    for (int i = 0; i < RLPF_MAX_TYPES; i++) {
        RLP_Eff eff;
        if (!RLP_Get(i, &eff) || !eff.active) continue;
        if (RLPF_HookOf(eff.type) != hook) continue;

        unsigned needs = RLPF_NeedsOf(eff.type);
        if (needs & RLPF_RES_SCREEN) s_stats.res_materialized[0]++;
        if (needs & RLPF_RES_DEPTH) s_stats.res_materialized[1]++;
        if (needs & RLPF_RES_HISTORY) s_stats.res_materialized[2]++;

        s_stats.blits++; /* pasada a framebuffer propio + blit (S2 §3.2) */
    }
#else
    (void)hook;
#endif
}

/* curva Q8: v en [0,255], e = exposición Q8 */
static unsigned qmul(unsigned v, unsigned e) {
    unsigned r = v * e + 128; /* redondeo */
    return r >> 8;
}

unsigned char RLPF_ToneLuma(unsigned char luma, RLPF_ToneCurve c,
                            unsigned exposure_q8) {
    unsigned v = qmul(luma, exposure_q8);
    if (v > 255) v = 255;

    switch (c) {
    case RLPF_TM_LINEAR:
        return (unsigned char)v;

    case RLPF_TM_REINHARDT: {
        /* v*255/(255+v) en entero: R(v) = 255*v / (255+v) */
        unsigned r = (255u * v) / (255u + v);
        return (unsigned char)r;
    }

    case RLPF_TM_FILMIC: {
        /* aproximación por tramos de la curva filmic (determinista):
           sombras lineales, medio con rodilla, altas comprimidas */
        if (v < 64) return (unsigned char)v;
        if (v < 160) {
            /* rodilla: 64 + (v-64)*2/3 */
            return (unsigned char)(64u + ((v - 64u) * 2u) / 3u);
        }
        /* hombro: 128 + (v-160)/4 → máx 128+23=151… acotado */
        return (unsigned char)(128u + (v - 160u) / 4u);
    }

    case RLPF_TM_ACES: {
        /* ACES fitted Q16 entera (G4-ext: operador del enum cerrado):
           f(x) = x(2.51x + 0.03) / (x(2.43x + 0.59) + 0.14)
           constantes Q16 redondeadas al vecino; u64 interno, sin floats */
        unsigned long long x = (unsigned long long)v << 8;          /* Q16 */
        unsigned long long a = (164417ull * x >> 16) + 1966ull;
        unsigned long long num = x * a;                             /* Q32 */
        unsigned long long b = (159252ull * x >> 16) + 38666ull;
        unsigned long long den = (x * b >> 16) + 9175ull;           /* Q16 */
        unsigned long long outq = num / den;                        /* Q16 */
        outq >>= 8;
        if (outq > 255ull) outq = 255ull;
        return (unsigned char)outq;
    }
    }
    return (unsigned char)v;
}

void RLPF_ApplyTonemap(unsigned char* rgba, int w, int h) {
    if (!rgba || w <= 0 || h <= 0) return;
    s_stats.tonemaps++;
    size_t px = (size_t)w * (size_t)h;
    for (size_t i = 0; i < px; i++) {
        unsigned char* p = rgba + i * 4;
        for (int c = 0; c < 3; c++) {
            p[c] = RLPF_ToneLuma(p[c], s_tone.curve, s_tone.exposure_q8);
        } /* alpha intacto */
    }
}

void RLPF_EndFrame(unsigned char* screen_rgba, int w, int h) {
    RLPF_RunHook(RLPF_PRE_OPAQUE);
    RLPF_RunHook(RLPF_POST_OPAQUE);
    RLPF_RunHook(RLPF_PRE_TRANSPARENT);
    RLPF_RunHook(RLPF_POST_TRANSPARENT);
    RLPF_RunHook(RLPF_FINAL);
    RLPF_ApplyTonemap(screen_rgba, w, h); /* etapa FINAL fija (S2 §3.4) */
}

float RLPF_GridLineWidth(float distToCamera, float pixelScale) {
    if (!isfinite(distToCamera) || !isfinite(pixelScale) ||
        distToCamera < 0.0f || pixelScale <= 0.0f)
        return 0.0f;
    float w = distToCamera * pixelScale;
    return w < 1e-6f ? 1e-6f : w;
}

float RLPF_GridMask(float worldCoord, float lineWidth, float gridSize) {
    if (!isfinite(worldCoord) || !isfinite(lineWidth) || !isfinite(gridSize) ||
        lineWidth <= 0.0f || gridSize <= 0.0f)
        return 0.0f;
    float g = worldCoord / gridSize;
    float nearest = roundf(g) * gridSize;
    float d = fabsf(worldCoord - nearest);
    float halfWidth = lineWidth * 0.5f;
    if (d >= halfWidth) return 0.0f;
    if (d <= 0.0f) return 1.0f;
    float t = d / halfWidth;
    return 1.0f - t * t * (3.0f - 2.0f * t);
}

float RLPF_GridMask2(float x, float z, float lineWidth, float gridSize) {
    float mx = RLPF_GridMask(x, lineWidth, gridSize);
    float mz = RLPF_GridMask(z, lineWidth, gridSize);
    return mx > mz ? mx : mz;
}

const RLPF_Stats* RLPF_GetStats(void) { return &s_stats; }
