// ghost_rld.c — con -DRLD_DISABLED la extension NO EXISTE.
#ifndef RLD_DISABLED
#define RLD_DISABLED
#endif
#include "../../modules/telemetry/src/rld.h"
#include <stdio.h>

int main(void)
{
    int f = 0;
    RLD_Init();
    RLD_BeginFrame();
    if (RLD_Line2(0,0,1,1, 0, 0) || RLD_Box2(0,0,1,1, 0, 0)) f++;
    if (RLD_Count() != 0 || RLD_Added() != 0 || RLD_Dropped() != 0) f++;
    if (RLD_ColorRGB(0) != -1 || RLD_ByType(0) != -1) f++;
    printf("ghost_rld: %s\n", f ? "FALLO" : "ok");
    return f ? 1 : 0;
}
