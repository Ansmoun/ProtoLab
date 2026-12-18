/* demo_gconsole.c — demo headless de gconsole (F2 #9): fases EXIT 0.
 * Sesión típica de desarrollo: cvars de gconf vivas, comandos del host
 * (tp/spawn), ayuda, autocompletado, historial y stats.
 */
#include "../src/gconsole.h"
#include "gconf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fases_ok = 0, fases_total = 0;
#define FASE(cond, nombre) do { \
    ++fases_total; \
    if (cond) { ++fases_ok; printf("fase %d %-46s OK\n", fases_total, nombre); } \
    else      printf("fase %d %-46s FALLO\n", fases_total, nombre); \
} while (0)

static float g_tp[3];
static uint32_t g_spawns;

static void cmd_tp(int argc, char* argv[], void* ud)
{
    (void)ud;
    if (argc >= 4) {
        g_tp[0] = (float)atof(argv[1]);
        g_tp[1] = (float)atof(argv[2]);
        g_tp[2] = (float)atof(argv[3]);
    }
}

static void cmd_spawn(int argc, char* argv[], void* ud)
{
    (void)argc; (void)argv; (void)ud;
    ++g_spawns;
}

static int salida_tiene(const char* e)
{
    for (uint32_t i = 0; i < GCN_SalidaCount(); ++i)
        if (strcmp(GCN_SalidaAt(i), e) == 0) return 1;
    return 0;
}

int main(void)
{
    FASE(GCN_ResultStr(GCN_OK)[0] == 'O', "result str");

    GC_Init(0);
    GC_Define("gravedad", GC_FLOAT, 9.8, 0, 0, 100);
    GC_Define("vidas", GC_INT, 3, 0, 0, 99);
    GCN_Init();

    FASE(GCN_Registrar("tp", cmd_tp, 0) == GCN_OK, "host registra tp");
    FASE(GCN_Registrar("spawn", cmd_spawn, 0) == GCN_OK, "host registra spawn");
    FASE(GCN_Registrar("help", cmd_tp, 0) == GCN_ERR_LLENO,
         "host NO sombrea integrados");

    GCN_Enviar("help");
    GCN_Enviar("set gravedad 20.5");
    GCN_Enviar("vidas 5");
    GCN_Enviar("tp 1.5 2 3");
    GCN_Enviar("spawn");
    GCN_Enviar("gravedad");
    GCN_Enviar("reset vidas");
    GCN_Enviar("patata");
    FASE(GCN_Ejecutar() == GCN_OK, "ejecutar sesión");
    FASE(salida_tiene("gravedad = 20.5000"), "cvar float set+print");
    FASE(salida_tiene("vidas = 3"), "reset al default (print)");
    FASE(GC_GetInt(GC_Id("vidas"), 0) == 3, "gconf: reset aplicado");
    FASE(g_tp[0] == 1.5f && g_tp[2] == 3.0f, "tp: host recibió argv");
    FASE(g_spawns == 1, "spawn contado por el host");
    FASE(salida_tiene("desconocido: patata"), "desconocido honesto");
    FASE(GCN_Cambios() == 2, "2 sets exitosos (cambios)");

    const char* out[GCN_MAX_COMPLETAR];
    uint32_t total = GCN_Autocompletar("s", out);
    FASE(total == 3 && strcmp(out[0], "set") == 0 &&
         strcmp(out[1], "spawn") == 0 && strcmp(out[2], "stats") == 0,
         "autocompletar 's': set/spawn/stats asc");

    FASE(GCN_HistorialCount() == 8, "historial: 8 líneas ejecutadas");
    FASE(strcmp(GCN_HistorialAt(0), "help") == 0, "historial[0] = help");

    GCN_Enviar("stats");
    GCN_Ejecutar();
    FASE(GCN_SalidaCount() > 0, "stats: métricas de la sesión");
    for (uint32_t i = 0; i < GCN_SalidaCount(); ++i)
        printf("  consola| %s\n", GCN_SalidaAt(i));

    GCN_Shutdown();
    GC_Shutdown();
    printf("demo_gconsole: %d/%d fases OK -> EXIT %d\n",
           fases_ok, fases_total, fases_ok == fases_total ? 0 : 1);
    return fases_ok == fases_total ? 0 : 1;
}
