// test_bus_route.c — oráculo A1: rutas de bus (grafo de grupos).
//
// Números EXACTOS: el gain efectivo de una voz multiplica su cadena
// completa de buses (voz × cadena de volúmenes × duck × espacial) y un
// mute en cualquier eslabón silencia. Criterio del manifiesto A1: buses
// con volumen por grupo y mute independiente. Determinismo: el guion
// completo, corrido dos veces desde estado fresco, es bit a bit igual.

#include "../../modulos/audio/src/rla.h"
#include <stdio.h>
#include <string.h>

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

// voz 2D nueva, un tick, gain efectivo (o -2 si la voz murió)
static float eff_of(int bus, float gain)
{
    int v = RLA_Play(bus, 5, 1, gain);
    if (v < 0) return -2.0f;
    RLA_Tick(0.016f);
    RLA_Eff e;
    float out = RLA_GetEffective(v, &e) ? e.gain : -3.0f;
    RLA_Stop(v);
    return out;
}

int main(void)
{
    printf("== audio A1: rutas de bus (grafo de grupos) ==\n");

    RLA_Init(32);

    // rutas por defecto: MASTER cima, todo lo demás -> MASTER
    CHECK(RLA_GetBusRoute(RLA_BUS_MASTER) == -1, "MASTER sin padre");
    CHECK(RLA_GetBusRoute(RLA_BUS_MUSIC) == RLA_BUS_MASTER, "MUSIC -> MASTER");
    CHECK(RLA_GetBusRoute(RLA_BUS_SFX) == RLA_BUS_MASTER, "SFX -> MASTER");
    CHECK(RLA_GetBusRoute(RLA_BUS_VOICE) == RLA_BUS_MASTER, "VOICE -> MASTER");
    CHECK(RLA_GetBusRoute(-1) == -1, "bus inválido: -1");
    CHECK(RLA_GetBusRoute(RLA_MAX_BUSES) == -1, "bus fuera de rango: -1");

    // cadena completa: voz × SFX × MASTER
    CHECK(eff_of(RLA_BUS_SFX, 1.0f) == 1.0f, "por defecto la cadena vale 1");
    RLA_SetBusVolume(RLA_BUS_MASTER, 0.5f);
    CHECK(eff_of(RLA_BUS_SFX, 1.0f) == 0.5f, "MASTER 0.5 baja al grupo entero");
    RLA_SetBusVolume(RLA_BUS_SFX, 0.25f);
    CHECK(eff_of(RLA_BUS_SFX, 1.0f) == 0.125f, "cadena SFX 0.25 × MASTER 0.5 = 0.125");
    CHECK(eff_of(RLA_BUS_MUSIC, 1.0f) == 0.5f, "MUSIC solo hereda MASTER (0.5)");

    // mute independiente (criterio A1 del manifiesto): 2 buses
    RLA_BusMute(RLA_BUS_MASTER, 1);
    CHECK(eff_of(RLA_BUS_SFX, 1.0f) == 0.0f, "mute MASTER silencia la ruta");
    RLA_BusMute(RLA_BUS_MASTER, 0);
    CHECK(eff_of(RLA_BUS_SFX, 1.0f) == 0.125f, "unmute MASTER recupera EXACTO");
    RLA_BusMute(RLA_BUS_SFX, 1);
    CHECK(eff_of(RLA_BUS_SFX, 1.0f) == 0.0f, "mute SFX silencia SFX");
    CHECK(eff_of(RLA_BUS_MUSIC, 1.0f) == 0.5f, "mute SFX NO toca MUSIC");
    RLA_BusMute(RLA_BUS_SFX, 0);
    CHECK(eff_of(RLA_BUS_SFX, 1.0f) == 0.125f, "unmute SFX recupera EXACTO");

    // ruta propia: AMBIENT cuelga de MUSIC (sub-grupo)
    RLA_SetBusRoute(RLA_BUS_AMBIENT, RLA_BUS_MUSIC);
    CHECK(RLA_GetBusRoute(RLA_BUS_AMBIENT) == RLA_BUS_MUSIC, "AMBIENT -> MUSIC");
    CHECK(eff_of(RLA_BUS_AMBIENT, 1.0f) == 0.5f, "AMBIENT hereda MUSIC × MASTER");
    RLA_SetBusVolume(RLA_BUS_MUSIC, 0.25f);
    CHECK(eff_of(RLA_BUS_AMBIENT, 1.0f) == 0.125f, "grupo MUSIC 0.25 baja a AMBIENT");
    CHECK(eff_of(RLA_BUS_MUSIC, 1.0f) == 0.125f, "y a MUSIC misma");
    RLA_BusMute(RLA_BUS_MUSIC, 1);
    CHECK(eff_of(RLA_BUS_AMBIENT, 1.0f) == 0.0f, "mute MUSIC silencia AMBIENT");
    RLA_BusMute(RLA_BUS_MUSIC, 0);
    RLA_SetBusVolume(RLA_BUS_MUSIC, 1.0f);   // restaurar para los casos siguientes

    // desconectar de la cima: VOICE sin MASTER
    RLA_SetBusRoute(RLA_BUS_VOICE, -1);
    CHECK(eff_of(RLA_BUS_VOICE, 1.0f) == 1.0f, "VOICE de cima ignora MASTER 0.5");
    RLA_SetBusRoute(RLA_BUS_VOICE, RLA_BUS_MASTER);
    CHECK(eff_of(RLA_BUS_VOICE, 1.0f) == 0.5f, "re-enganche: vuelve a heredar");

    // rechazos: MASTER sin padre, auto-ruta, ciclos, fuera de rango
    RLA_SetBusRoute(RLA_BUS_MASTER, RLA_BUS_SFX);
    CHECK(RLA_GetBusRoute(RLA_BUS_MASTER) == -1, "MASTER rechaza padre");
    RLA_SetBusRoute(RLA_BUS_SFX, RLA_BUS_SFX);
    CHECK(RLA_GetBusRoute(RLA_BUS_SFX) == RLA_BUS_MASTER, "auto-ruta rechazada");
    RLA_SetBusRoute(RLA_BUS_SFX, RLA_MAX_BUSES);
    CHECK(RLA_GetBusRoute(RLA_BUS_SFX) == RLA_BUS_MASTER, "padre fuera de rango rechazado");
    RLA_SetBusRoute(RLA_BUS_MUSIC, RLA_BUS_AMBIENT);   // AMBIENT -> MUSIC: cerraría ciclo
    CHECK(RLA_GetBusRoute(RLA_BUS_MUSIC) == RLA_BUS_MASTER, "ciclo rechazado, ruta intacta");
    RLA_SetBusRoute(RLA_BUS_MUSIC, -1);                // detach legítimo sí funciona
    CHECK(RLA_GetBusRoute(RLA_BUS_MUSIC) == -1, "detach a cima permitido");
    CHECK(eff_of(RLA_BUS_MUSIC, 1.0f) == 1.0f, "MUSIC de cima vale 1");

    RLA_Shutdown();

    // determinismo: mismo guion desde estado fresco -> mismos bytes
    {
        static float a[64], b[64];
        for (int g = 0; g < 2; g++) {
            RLA_Init(32);
            RLA_SetBusVolume(RLA_BUS_MASTER, 0.5f);
            RLA_SetBusVolume(RLA_BUS_SFX, 0.25f);
            RLA_SetBusRoute(RLA_BUS_AMBIENT, RLA_BUS_MUSIC);
            float *out = g ? b : a;
            int n = 0;
            out[n++] = eff_of(RLA_BUS_SFX, 1.0f);      // 0.125
            RLA_BusMute(RLA_BUS_MASTER, 1);
            out[n++] = eff_of(RLA_BUS_SFX, 1.0f);      // 0
            RLA_BusMute(RLA_BUS_MASTER, 0);
            out[n++] = eff_of(RLA_BUS_AMBIENT, 1.0f);  // 0.125
            RLA_BusMute(RLA_BUS_MUSIC, 1);
            out[n++] = eff_of(RLA_BUS_AMBIENT, 1.0f);  // 0
            RLA_BusMute(RLA_BUS_MUSIC, 0);
            out[n++] = eff_of(RLA_BUS_MUSIC, 1.0f);    // 0.5 (hereda MASTER)
            RLA_Shutdown();
        }
        int ig = memcmp(a, b, sizeof a) == 0;
        CHECK(ig, "gemelos: guion completo bit a bit (memcmp)");
        if (!ig)
            printf("  A={%.9g,%.9g,%.9g,%.9g,%.9g} B={%.9g,%.9g,%.9g,%.9g,%.9g}\n",
                   a[0], a[1], a[2], a[3], a[4], b[0], b[1], b[2], b[3], b[4]);
    }

    printf("checks=%d fallos=%d\n", g_checks, g_fail);
    if (g_fail == 0) printf("ORACULO_OK\n");
    return g_fail ? 1 : 0;
}
