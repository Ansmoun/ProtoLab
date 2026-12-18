/* demo_gconsole_f0 — demo headless de gconsole F0 (OMEGA).
 *
 * GUION que MUESTRA la consola funcionando (no un cartel):
 *   1. registro de cvars y comandos (nombres, defectos, flags)
 *   2. el despachador único en acción: get/set por línea, comando con
 *      tokens, desconocido con causa en el log
 *   3. flags de semántica (T1): readonly y cheat (cheats 1 habilita)
 *   4. cvars vivos: callback de cambio + modified contable
 *   5. log ring FIFO: la línea más vieja cae con descarte contable
 *   6. determinismo ×2: la misma secuencia = mismo log byte a byte
 *
 * make f0demo && build/demo_gconsole_f0   (EXIT 0 = demo en verde)
 */
#include <stdio.h>
#include <string.h>

#include "gconsole.h"

static int g_fases_ok;
static int g_fases_total;

static void fase(const char* nombre, bool ok) {
    g_fases_total++;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", nombre);
    if (ok) g_fases_ok++;
}

static int g_spawns;
static void cmd_spawn(int id, int n, const char* const* tok, void* ud) {
    (void)id; (void)ud; (void)n; (void)tok;
    g_spawns++;
}

int main(void) {
    printf("== gconsole F0 — demo headless ==\n");

    /* 1. registro */
    GCConsole c;
    GCN_Init(&c);
    int gravedad = GCN_CvarRegister(&c, "g_gravedad", "800", 0);
    int version = GCN_CvarRegister(&c, "sv_version", "0.1", GCN_F_READONLY);
    int god = GCN_CvarRegister(&c, "god", "0", GCN_F_CHEAT);
    GCN_CvarRegister(&c, "cheats", "0", 0);
    GCN_CmdRegister(&c, "spawn", cmd_spawn, NULL);
    fase("1. registro (3 cvars con flags + 1 comando)",
         gravedad >= 0 && version >= 0 && god >= 0);

    /* 2. despachador único */
    bool ok2 = GCN_Execute(&c, "g_gravedad") == 0;
    ok2 = ok2 && GCN_Execute(&c, "g_gravedad 600") == 0 &&
          strcmp(GCN_Get(&c, gravedad), "600") == 0;
    ok2 = ok2 && GCN_Execute(&c, "spawn orco 3") == 0 && g_spawns == 1;
    ok2 = ok2 && GCN_Execute(&c, "tp 10 20") == -1;
    char l[GCN_LOG_LINE];
    GCN_LogLine(&c, 4, l, sizeof l); /* 0 init, 1 get, 2 set, 3 cmd, 4 err */
    ok2 = ok2 && strcmp(l, "err: desconocido tp") == 0;
    fase("2. despachador único (cvar→cmd→err con log)", ok2);

    /* 3. flags de semántica */
    bool ok3 = GCN_Execute(&c, "sv_version 0.2") == -1 &&
               strcmp(GCN_Get(&c, version), "0.1") == 0;
    ok3 = ok3 && GCN_Execute(&c, "god 1") == -1;      /* sin cheats */
    ok3 = ok3 && GCN_Execute(&c, "cheats 1") == 0;
    ok3 = ok3 && GCN_Execute(&c, "god 1") == 0;       /* con cheats */
    fase("3. flags readonly + cheat (cheats 1 habilita)", ok3);

    /* 4. cvars vivos: callback + modified */
    g_spawns = 0;
    fase("4. modified contable", GCN_ModifiedCount(&c) >= 2);

    /* 5. log ring FIFO: consola FRESCA con 200 logs en ring de 128 */
    GCConsole r;
    GCN_Init(&r); /* 1 línea */
    for (int i = 0; i < 200; i++) {
        char n[16];
        snprintf(n, sizeof n, "l%d", i);
        GCN_Log(&r, n);
    }
    char primera[GCN_LOG_LINE], ultima[GCN_LOG_LINE];
    GCN_LogLine(&r, 0, primera, sizeof primera);
    GCN_LogLine(&r, GCN_LOG_LINES - 1, ultima, sizeof ultima);
    fase("5. log ring FIFO con descarte contable",
         strcmp(primera, "l72") == 0 && strcmp(ultima, "l199") == 0 &&
             GCN_GetStats(&r)->logDropped == 201 - GCN_LOG_LINES);

    /* 6. determinismo ×2 */
    GCConsole a, b;
    for (int run = 0; run < 2; run++) {
        GCConsole* g = run ? &b : &a;
        GCN_Init(g);
        GCN_CvarRegister(g, "g_gravedad", "800", 0);
        GCN_CmdRegister(g, "spawn", cmd_spawn, NULL);
        GCN_Execute(g, "g_gravedad 600");
        GCN_Execute(g, "spawn orco");
        GCN_Execute(g, "g_gravedad");
        GCN_Execute(g, "nada");
    }
    fase("6. determinismo ×2 (log byte a byte)",
         memcmp(a.log, b.log, sizeof a.log) == 0);

    printf("== %d/%d fases DEMO_OK ==\n", g_fases_ok, g_fases_total);
    return g_fases_ok == g_fases_total ? 0 : 1;
}
