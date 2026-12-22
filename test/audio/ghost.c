// ghost.c — con -DRLA_DISABLED el modulo NO EXISTE: mismo consumidor, coste 0.

#define RLA_DISABLED
#include "../../modules/audio/src/rla.h"
#include <stdio.h>

int main(void)
{
    RLA_Init(32);
    RLA_SetBusVolume(RLA_BUS_MUSIC, 0.5f);
    RLA_SetListener(0, 0, 0, RLA_DIM_3D);
    RLA_SetListenerRight(1.0f, 0.0f);
    RLA_SetSpatial(40.0f, RLA_ROLL_LINEAR_CLAMPED, 0.05f);
    RLA_SetQuantize(16);
    RLA_SetBusRoute(RLA_BUS_SFX, RLA_BUS_MASTER);
    int v = RLA_PlayAt(RLA_BUS_SFX, 5, 1, 1.0f, 1, 2, 3);
    RLA_Stop(v);
    RLA_StopBus(RLA_BUS_SFX);
    RLA_Duck(RLA_BUS_SFX, RLA_BUS_MUSIC, 0.8f, 0.5f, 1.0f);
    RLA_Tick(0.016f);
    RLA_Eff e;
    int fails = 0;
    if (RLA_VoiceAlive(v)) fails++;
    if (RLA_GetBusRoute(RLA_BUS_SFX) != -1) fails++;
    if (RLA_GetEffective(v, &e) != 0) fails++;
    const char *t[2] = { "a", "b" };
    RLA_SetPlaylist(t, 2);
    if (RLA_NextTrack() != -1 || RLA_CurrentTrack() != -1) fails++;
    RLA_Shutdown();
    printf("modo fantasma: %s\n", fails ? "FALLO" : "ok (sin estado, sin coste)");
    return fails ? 1 : 0;
}
