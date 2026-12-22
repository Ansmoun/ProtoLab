// ghost.c — prueba del modo fantasma: con -DRLT_DISABLED el modulo NO EXISTE.
// Mismo codigo de consumidor, cero estado, cero coste. Debe compilar y correr.

#define RLT_DISABLED
#include "../../modules/telemetry/src/rlt.h"
#include <stdio.h>

int main(void)
{
    RLT_Init(16.6);
    RLT_SetClock(NULL, NULL);
    RLT_SCOPE(z, "fisica");
    RLT_End();
    RLT_ENDZ(z);
    RLT_Count("draws", 42);
    RLT_Gauge("memoria_kb", 1024.0);
    RLT_Budget("ia", 3.0);
    RLT_FrameBegin();
    RLT_FrameEnd();
    RLT_CaptureStart(NULL, 1);
    RLT_CaptureStop();

    int fails = 0;
    if (RLT_N() != 0) fails++;
    if (RLT_Begin("x") != -1) fails++;
    if (RLT_Find("x") != -1) fails++;
    if (RLT_FrameMs() != 0.0) fails++;
    if (RLT_FrameOverBudget() != 0) fails++;
    if (RLT_FrameChecksum() != 0ul) fails++;
    RLT_Shutdown();

    printf("modo fantasma: %s (0 canales, 0 checksum, 0 coste)\n", fails ? "FALLO" : "ok");
    return fails ? 1 : 0;
}
