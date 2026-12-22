// ghost_frame.c — capa frame con -DRLP_DISABLED: el nucleo RLP no existe,
// pero la capa frame sigue siendo operativa (hooks, contadores, tonemap).
#ifndef RLP_DISABLED
#define RLP_DISABLED
#endif
#include "../../modulos/postfx/src/rlpf.h"
#include <stdio.h>
#include <string.h>

/* en fantasma los tipos RLP_* no existen: constantes del contrato */
#define QTZ 1 /* RLP_QUANTIZE */

int main(void)
{
    int f = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
            f++;                                                           \
        }                                                                  \
    } while (0)

    /* asignacion y recursos operan aunque RLP este apagado */
    CHECK(RLPF_HookOf(QTZ) == RLPF_FINAL); /* default */
    RLPF_Assign(QTZ, RLPF_POST_OPAQUE);
    CHECK(RLPF_HookOf(QTZ) == RLPF_POST_OPAQUE);
    RLPF_Assign(99, RLPF_PRE_OPAQUE); /* tipo invalido: ignorado */
    CHECK(RLPF_HookOf(99) == RLPF_FINAL);
    CHECK(RLPF_NeedsOf(QTZ) == 0);
    RLPF_SetNeeds(QTZ, RLPF_RES_SCREEN | RLPF_RES_DEPTH);
    CHECK(RLPF_NeedsOf(QTZ) == (RLPF_RES_SCREEN | RLPF_RES_DEPTH));

    /* tonemap determinista, entero Q8 */
    RLPF_ToneCfg cfg = { RLPF_TM_REINHARDT, 256 };
    RLPF_SetTonemap(&cfg);
    CHECK(RLPF_TonemapCfg()->curve == RLPF_TM_REINHARDT);
    CHECK(RLPF_ToneLuma(200, RLPF_TM_LINEAR, 256) == 200);
    CHECK(RLPF_ToneLuma(200, RLPF_TM_REINHARDT, 256) == 112); /* 255*200/455 */
    CHECK(RLPF_ToneLuma(255, RLPF_TM_REINHARDT, 256) == 127);
    RLPF_ToneCfg bad = { RLPF_TM_FILMIC, 0 };
    RLPF_SetTonemap(&bad); /* exposicion 0: invalida, se ignora */
    CHECK(RLPF_TonemapCfg()->curve == RLPF_TM_REINHARDT);

    /* frame fantasma: hooks cuentan, pero no hay efectos que recorrer */
    RLPF_BeginFrame();
    unsigned char px[4] = { 200, 100, 50, 255 };
    RLPF_EndFrame(px, 1, 1);
    const RLPF_Stats* st = RLPF_GetStats();
    CHECK(st->runs[RLPF_PRE_OPAQUE] == 1);
    CHECK(st->runs[RLPF_POST_OPAQUE] == 1);
    CHECK(st->runs[RLPF_PRE_TRANSPARENT] == 1);
    CHECK(st->runs[RLPF_POST_TRANSPARENT] == 1);
    CHECK(st->runs[RLPF_FINAL] == 1);
    CHECK(st->blits == 0);          /* sin cadena: cero blits */
    CHECK(st->res_materialized[0] == 0);
    CHECK(st->res_materialized[1] == 0);
    CHECK(st->res_materialized[2] == 0);
    CHECK(st->tonemaps == 1);
    CHECK(px[0] == 112 && px[1] == 71 && px[2] == 41 && px[3] == 255);

    /* BeginFrame limpia los contadores del frame */
    RLPF_BeginFrame();
    st = RLPF_GetStats();
    CHECK(st->blits == 0 && st->tonemaps == 0 && st->runs[RLPF_FINAL] == 0);

    /* RunHook con hook invalido: ignorado */
    RLPF_RunHook((RLPF_Hook)99);
    CHECK(st->runs[RLPF_PRE_OPAQUE] == 0);

    /* ApplyTonemap defensivo */
    RLPF_ApplyTonemap(NULL, 4, 4);
    RLPF_ApplyTonemap(px, 0, 0);

#undef CHECK
    printf("ghost_frame: %s\n", f ? "FALLO" : "ok");
    return f ? 1 : 0;
}
