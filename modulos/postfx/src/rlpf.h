/* rlpf — capa FRAME de postfx (18): contrato S2 (ficha alfa-S2, Central)
 *
 * Encima del núcleo de decisión RLP (qué efectos corren), esta capa
 * decide CUÁNDO y CON QUÉ RECURSOS: hooks por punto del frame
 * (pre-opaque…final), ping-pong contable, recursos on-demand
 * (screen/depth/histórico solo si alguien los declara) y TONEMAP final
 * fijo con curvas de época en matemática entera Q8 (determinista).
 * C99 puro, cero malloc, cero relojes (los timestamps son contadores).
 *
 * Contrato: docs/FRAME.md. Compatible con -DRLP_DISABLED (fantasma).
 */
#ifndef RLPF_H
#define RLPF_H

#include <stdbool.h>
#include <stdint.h>

#define RLPF_VERSION "rlpf v0.1.0 (S2)"

#ifdef __cplusplus
extern "C" {
#endif

/* 5 hooks bastan para la época (S2 §3.1). */
typedef enum {
    RLPF_PRE_OPAQUE = 0,
    RLPF_POST_OPAQUE = 1,
    RLPF_PRE_TRANSPARENT = 2,
    RLPF_POST_TRANSPARENT = 3,
    RLPF_FINAL = 4,
    RLPF_HOOK_COUNT = 5
} RLPF_Hook;

/* Recursos on-demand (S2 §3.3): se materializan SOLO si un efecto los
 * declara. El bit queda marcado y contado una sola vez por frame. */
typedef enum {
    RLPF_RES_SCREEN = 1,
    RLPF_RES_DEPTH = 2,
    RLPF_RES_HISTORY = 4
} RLPF_Res;

/* Curvas de tonemap de época (S2 §3.4, G4). ACES/AGX anotados sin
 * implementar (GPU moderna). */
typedef enum {
    RLPF_TM_LINEAR = 0,
    RLPF_TM_REINHARDT = 1,
    RLPF_TM_FILMIC = 2,
    RLPF_TM_ACES = 3
} RLPF_ToneCurve;

typedef struct {
    RLPF_ToneCurve curve;
    unsigned exposure_q8; /* 256 = 1.0 */
} RLPF_ToneCfg;

/* Asignación: efecto (tipo RLP_*) → hook. Default: RLPF_FINAL. */
void RLPF_Assign(int rlp_type, RLPF_Hook hook);
RLPF_Hook RLPF_HookOf(int rlp_type);

/* Recursos que NECESITA el tipo de efecto (default 0). */
void RLPF_SetNeeds(int rlp_type, unsigned res_mask);
unsigned RLPF_NeedsOf(int rlp_type);

void RLPF_SetTonemap(const RLPF_ToneCfg* cfg);
const RLPF_ToneCfg* RLPF_TonemapCfg(void);

/* Inicio de frame: limpia materializaciones y contadores del frame. */
void RLPF_BeginFrame(void);

/* Ejecuta los efectos ACTIVOS (según RLP) asignados a este hook, en
 * orden de la cadena: marca recursos on-demand, cuenta blits y
 * permuta el ping-pong (lee screen, escribe el otro lado). */
void RLPF_RunHook(RLPF_Hook hook);

/* Etapa FINAL fija: aplica la curva de tonemap al buffer (w*h RGBA8).
 * Determinista: matemática entera Q8, sin floats. */
void RLPF_ApplyTonemap(unsigned char* rgba, int w, int h);

/* Frame completo: BeginFrame → RunHook(PRE_OPAQUE) → RunHook(
 * POST_OPAQUE) → RunHook(PRE_TRANSPARENT) → RunHook(POST_TRANSPARENT)
 * → RunHook(FINAL) + tonemap. El host llama a RLP_Tick() ANTES para
 * que el presupuesto decida la cadena activa. */
void RLPF_EndFrame(unsigned char* screen_rgba, int w, int h);

/* Grid procedural anti-aliased en unidades de mundo (code-first).
 * Sin estado ni reloj: la misma entrada produce la misma salida. */
float RLPF_GridLineWidth(float distToCamera, float pixelScale);
float RLPF_GridMask(float worldCoord, float lineWidth, float gridSize);
float RLPF_GridMask2(float x, float z, float lineWidth, float gridSize);

/* ---- observables (telemetry) ------------------------------------------ */

typedef struct {
    uint32_t runs[RLPF_HOOK_COUNT]; /* pasadas por hook */
    uint32_t blits;                 /* swaps de ping-pong */
    uint32_t res_materialized[3];   /* screen/depth/history */
    uint32_t tonemaps;
} RLPF_Stats;
const RLPF_Stats* RLPF_GetStats(void);

/* utilidad de curva, expuesta para el oráculo: luma Q8 → luma Q8 */
unsigned char RLPF_ToneLuma(unsigned char luma, RLPF_ToneCurve c,
                            unsigned exposure_q8);

#ifdef __cplusplus
}
#endif
#endif /* RLPF_H */
