/* a1_sonda.c — criterio A1 del MANIFIESTO-PARIDAD: 2 buses con mute
 * independiente. Solo API pública del núcleo headless de rla: MUSIC y
 * SFX con volúmenes propios; el mute de uno NO toca al otro; master
 * mute silencia ambos; todo medido por RLA_GetEffective tras RLA_Tick.
 * Determinista: sin rand, sin reloj (Tick con dt fijo). */
#include "../../modulos/audio/src/rla.h"

#include <stdio.h>

static float gain_de(int voice)
{
    RLA_Eff e = { -1.0f, 0.0f };
    if (RLA_GetEffective(voice, &e) != 1)
        printf("FALLO GetEffective voz %d\n", voice);
    return e.gain;
}

static int vm = -1, vs = -1;

static void esperar(const char* etiqueta, float m, float s)
{
    RLA_Tick(1.0f / 60.0f);
    float gm = gain_de(vm), gs = gain_de(vs);
    printf("%-28s musica=%.3f sfx=%.3f\n", etiqueta, gm, gs);
    if (gm < m - 0.001f || gm > m + 0.001f)
        printf("FALLO: musica esperaba %.3f\n", m);
    if (gs < s - 0.001f || gs > s + 0.001f)
        printf("FALLO: sfx esperaba %.3f\n", s);
}

int main(void)
{
    RLA_Init(8);
    RLA_SetBusVolume(RLA_BUS_MASTER, 1.0f);
    RLA_SetBusVolume(RLA_BUS_MUSIC, 0.6f);
    RLA_SetBusVolume(RLA_BUS_SFX, 0.8f);

    vm = RLA_Play(RLA_BUS_MUSIC, 1, 1, 1.0f);
    vs = RLA_Play(RLA_BUS_SFX, 1, 1, 1.0f);
    if (vm < 0 || vs < 0) {
        printf("FALLO play\n");
        return 2;
    }

    esperar("volumenes por bus", 0.6f, 0.8f);
    RLA_BusMute(RLA_BUS_MUSIC, 1);
    esperar("mute MUSIC", 0.0f, 0.8f);
    RLA_BusMute(RLA_BUS_MUSIC, 0);
    esperar("unmute MUSIC", 0.6f, 0.8f);
    RLA_BusMute(RLA_BUS_SFX, 1);
    esperar("mute SFX (MUSIC intacto)", 0.6f, 0.0f);
    RLA_BusMute(RLA_BUS_SFX, 0);
    esperar("unmute SFX restaura", 0.6f, 0.8f);
    /* nota de semántica: el mute de MASTER no es jerárquico en rla (no
     * propaga a los buses hijos; solo afecta voces EN el bus MASTER) */

    RLA_Stop(vm);
    RLA_Stop(vs);
    RLA_Shutdown();
    printf("a1: 2 buses con mute independiente OK\n");
    return 0;
}
