// ghost.c — con -DRLP_DISABLED el modulo NO EXISTE.
#define RLP_DISABLED
#include "../../modules/postfx/src/rlp.h"
#include <stdio.h>
int main(void)
{
    RLP_Init();
    int f = 0;
    if (RLP_Add(RLP_DITHER, 0.5f, RLP_PRI_HIGH) != -1) f++;
    RLP_SetIntensity(RLP_DITHER, 0.7f);
    RLP_SetBudget(0.05f);
    RLP_SetQuality(3);
    RLP_Tick();
    RLP_Eff e;
    if (RLP_Get(0, &e)) f++;
    if (RLP_N() != 0 || RLP_ActiveN() != 0) f++;
    if (RLP_BudgetUsed() != 0.0f) f++;
    RLP_Shutdown();
    printf("modo fantasma: %s\n", f ? "FALLO" : "ok");
    return f ? 1 : 0;
}
