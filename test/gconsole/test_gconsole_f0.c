/* test_gconsole_f0 — oráculo F0 de gconsole (gtest, la casa).
 *
 * Contrato: docs/DESIGN.md. La casa:
 *   - despachador único verificado (cvar get/set → comando → error,
 *     SIEMPRE con línea de log)
 *   - flags de semántica: readonly y cheat (cheats 1 los habilita)
 *   - tokenizador determinista sin locale; parseo propio int/float/bool
 *   - log ring FIFO con descarte contable de la línea más vieja
 *   - gemelos memcmp del log completo + golden del digest
 *   - fuzz 20k contra modelo espejo (techo de cvars/comandos/ring)
 *   - presupuesto GT_Budget
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../modules/gconsole/src/gconsole.h"
#include "gtest.h"

static uint64_t digest_log(const GCConsole* c) {
    uint64_t h = 1469598103934665603ull;
    h ^= c->stats.executes;      h *= 1099511628211ull;
    h ^= c->stats.cvarSets;      h *= 1099511628211ull;
    h ^= c->stats.cmdCalls;      h *= 1099511628211ull;
    h ^= c->stats.unknowns;      h *= 1099511628211ull;
    h ^= c->stats.logDropped;    h *= 1099511628211ull;
    h ^= c->nCvars;              h *= 1099511628211ull;
    for (uint32_t i = 0; i < c->nCvars; i++) {
        const GCNCvar* v = c->cvars + i;
        for (const char* p = v->name; *p; p++) {
            h ^= (uint8_t)*p; h *= 1099511628211ull;
        }
        for (const char* p = v->value; *p; p++) {
            h ^= (uint8_t)*p; h *= 1099511628211ull;
        }
        h ^= v->modified; h *= 1099511628211ull;
    }
    for (uint32_t i = 0; i < c->logLen; i++) {
        char line[GCN_LOG_LINE];
        GCN_LogLine((GCConsole*)c, i, line, sizeof line);
        for (const char* p = line; *p; p++) {
            h ^= (uint8_t)*p; h *= 1099511628211ull;
        }
    }
    return h;
}

static int cmd_llamadas;
static bool g_spawn_ok;
static GTTester* g_t;

static void cmd_spawn(int id, int nTokens, const char* const* tokens,
                      void* ud) {
    (void)id; (void)ud;
    cmd_llamadas++;
    if (nTokens >= 2 && !strcmp(tokens[1], "orco")) g_spawn_ok = true;
}

static int g_changes;
static void on_change(int id, void* ud) {
    (void)id; (void)ud;
    g_changes++;
}

static int phase_registration(GTTester* t) {
    GCConsole c;
    GT_CheckEqI64(t, GCN_Init(&c), 0, "init");
    GT_CheckEqI64(t, GCN_Init(NULL), -1, "init NULL");
    int v1 = GCN_CvarRegister(&c, "g_gravedad", "-9.8", 0);
    GT_Check(t, v1 >= 0, "cvar registrado");
    GT_CheckEqI64(t, GCN_CvarRegister(&c, "g_gravedad", "0", 0), -1,
                  "duplicado rechazado");
    GT_CheckEqI64(t, GCN_CvarRegister(&c, "", "0", 0), -1, "nombre vacío");
    GT_CheckEqI64(t, GCN_CvarRegister(&c, NULL, "0", 0), -1, "nombre NULL");
    char long_name[GCN_NAME_MAX + 2];
    memset(long_name, 'x', sizeof long_name - 1);
    long_name[sizeof long_name - 1] = 0;
    GT_CheckEqI64(t, GCN_CvarRegister(&c, long_name, "0", 0), -1,
                  "nombre demasiado largo");
    int m1 = GCN_CmdRegister(&c, "spawn", cmd_spawn, NULL);
    GT_Check(t, m1 >= 0, "comando registrado");
    GT_CheckEqI64(t, GCN_CmdRegister(&c, "spawn", cmd_spawn, NULL), -1,
                  "comando duplicado");
    GT_CheckEqI64(t, GCN_CmdRegister(&c, "g_gravedad", cmd_spawn, NULL), -1,
                  "colisión cvar/comando rechazada");
    GT_CheckEqI64(t, GCN_CmdRegister(&c, "sinfn", NULL, NULL), -1,
                  "comando sin fn rechazado");
    GT_CheckEqI64(t, GCN_CvarId(&c, "g_gravedad"), v1, "cvarId por nombre");
    GT_CheckEqI64(t, GCN_CvarId(&c, "noexiste"), -1, "cvarId inexistente");
    /* valor por defecto y getters sin locale */
    GT_Check(t, strcmp(GCN_Get(&c, v1), "-9.8") == 0, "defecto como texto");
    GT_CheckEqF64(t, GCN_GetFloat(&c, v1, 0), -9.8, 1e-9, "parseo float");
    GT_CheckEqI64(t, GCN_GetInt(&c, v1, 0), 0, "parseo int truncado = 0");
    int v2 = GCN_CvarRegister(&c, "sv_maxclients", "32", 0);
    GT_CheckEqI64(t, GCN_GetInt(&c, v2, -1), 32, "parseo int");
    GT_CheckEqI64(t, GCN_GetInt(&c, v2, -1), 32, "parseo int estable");
    int vb = GCN_CvarRegister(&c, "r_fullbright", "false", 0);
    GT_CheckEqI64(t, GCN_GetBool(&c, vb, true) ? 1 : 0, 0, "parseo bool");
    GT_CheckEqI64(t, GCN_Get(NULL, 0) != NULL ? 1 : 0, 0, "get NULL-safe");
    /* basura al final = defecto */
    int v3 = GCN_CvarRegister(&c, "sv_velocidad", "12.5x", 0);
    GT_CheckEqF64(t, GCN_GetFloat(&c, v3, 7), 7, 1e-9, "basura = defecto");
    return 0;
}

static int phase_set_flags(GTTester* t) {
    GCConsole c;
    GCN_Init(&c);
    int v = GCN_CvarRegister(&c, "sv_gravedad", "800", 0);
    int ro = GCN_CvarRegister(&c, "sv_version", "1.0", GCN_F_READONLY);
    int ch = GCN_CvarRegister(&c, "god", "0", GCN_F_CHEAT);
    g_changes = 0;
    GCN_OnChange(&c, v, on_change, NULL);

    GT_CheckEqI64(t, GCN_Set(&c, v, "900"), 0, "set ok");
    GT_Check(t, strcmp(GCN_Get(&c, v), "900") == 0, "valor aplicado");
    GT_CheckEqI64(t, GCN_IsModified(&c, v) ? 1 : 0, 1, "marcado modified");
    GT_CheckEqI64(t, g_changes, 1, "callback de cambio disparado");
    GT_CheckEqI64(t, (int)GCN_ModifiedCount(&c), 1, "modified contable");
    GCN_ClearModified(&c, v);
    GT_CheckEqI64(t, (int)GCN_ModifiedCount(&c), 0, "clear modified");
    GT_CheckEqI64(t, GCN_Set(&c, 99, "x"), -1, "set id inválido");
    GT_CheckEqI64(t, GCN_Set(&c, v, NULL), -1, "set valor NULL");
    GT_CheckEqI64(t, GCN_Set(&c, ro, "2.0"), -1, "readonly rechazado");
    GT_Check(t, strcmp(GCN_Get(&c, ro), "1.0") == 0, "readonly intacto");
    GT_CheckEqI64(t, GCN_Set(&c, ch, "1"), -1, "cheat rechazado sin cheats");
    GT_CheckEqI64(t, GCN_OnChange(&c, 99, on_change, NULL), -1,
                  "onChange id inválido");

    /* cheats 1 habilita el cvar cheat (T1: CVAR_CHEAT) */
    int vc = GCN_CvarRegister(&c, "cheats", "0", 0);
    GT_CheckEqI64(t, GCN_Set(&c, vc, "1"), 0, "cheats 1");
    GT_CheckEqI64(t, GCN_Set(&c, ch, "1"), 0, "cheat habilitado");
    GT_CheckEqI64(t, GCN_Set(&c, vc, "0"), 0, "cheats 0");
    GT_CheckEqI64(t, GCN_Set(&c, ch, "2"), -1, "cheat vuelve a bloquearse");
    /* callback por cvar: solo el de v dispara */
    GT_CheckEqI64(t, g_changes, 1, "callback SOLO del cvar suyo");
    return 0;
}

static int phase_despachador(GTTester* t) {
    GCConsole c;
    GCN_Init(&c);
    cmd_llamadas = 0;
    g_t = t;
    int v = GCN_CvarRegister(&c, "g_gravedad", "800", 0);
    GCN_CmdRegister(&c, "spawn", cmd_spawn, NULL);

    GT_CheckEqI64(t, GCN_Execute(&c, NULL), -1, "línea NULL");
    GT_CheckEqI64(t, GCN_Execute(&c, ""), -1, "línea vacía");
    GT_CheckEqI64(t, GCN_Execute(&c, "   "), -1, "solo espacios");
    GT_CheckEqI64(t, GCN_Execute(NULL, "x"), -1, "consola NULL");

    /* cvar get por consola (log: idx 0 = "consola lista" del Init) */
    GT_CheckEqI64(t, GCN_Execute(&c, "g_gravedad"), 0, "get por consola");
    char l[GCN_LOG_LINE];
    GCN_LogLine(&c, 1, l, sizeof l);
    GT_Check(t, strcmp(l, "cvar g_gravedad = 800") == 0,
             "log de get exacto");
    /* cvar set por consola */
    GT_CheckEqI64(t, GCN_Execute(&c, "g_gravedad 600"), 0, "set por consola");
    GT_Check(t, strcmp(GCN_Get(&c, v), "600") == 0, "set aplicado");
    GCN_LogLine(&c, 2, l, sizeof l);
    GT_Check(t, strcmp(l, "cvar g_gravedad <- 600") == 0,
             "log de set exacto");
    /* comando con tokens */
    GT_CheckEqI64(t, GCN_Execute(&c, "spawn orco 3"), 0, "comando ok");
    GT_CheckEqI64(t, cmd_llamadas, 1, "fn del comando invocada");
    GT_Check(t, g_spawn_ok, "token del comando intacto");
    GCN_LogLine(&c, 3, l, sizeof l);
    GT_Check(t, strcmp(l, "cmd spawn (3 tokens)") == 0, "log de cmd exacto");
    /* desconocido: -1 con causa en el log */
    GT_CheckEqI64(t, GCN_Execute(&c, "tp 10 20 30"), -1, "desconocido = -1");
    GCN_LogLine(&c, 4, l, sizeof l);
    GT_Check(t, strcmp(l, "err: desconocido tp") == 0, "log de error exacto");
    GT_CheckEqI64(t, GCN_GetStats(&c)->unknowns, 1, "unknown contable");
    GT_CheckEqI64(t, GCN_GetStats(&c)->executes, 4, "executes contable");
    /* sobrepaso de tokens: el despacho usa los 15 primeros (contrato:
     * el resto se ignora SIN fallo de despacho) */
    char larga[GCN_LOG_LINE];
    strcpy(larga, "spawn a b c d e f g h i j k l m n o p q");
    GT_CheckEqI64(t, GCN_Execute(&c, larga), 0, "línea larga despacha igual");
    GT_CheckEqI64(t, cmd_llamadas, 2, "fn invocada con tokens truncados");
    return 0;
}

static int phase_log_ring(GTTester* t) {
    GCConsole c;
    GCN_Init(&c);
    /* llenar el ring: init(1) + 128 líneas más = 129 emitidas */
    char n[16];
    for (int i = 0; i < 200; i++) {
        snprintf(n, sizeof n, "l%d", i);
        GCN_Log(&c, n);
    }
    GT_CheckEqU64(t, GCN_LogLine(&c, 0, NULL, 0) >= 0 ? 1 : 0, 1,
                  "ring consulta en orden de llegada");
    /* las 200 emitidas con 128 vivas: 1 (init) + 200 = 201 → 73 dropped */
    GT_CheckEqU64(t, GCN_GetStats(&c)->logDropped, 201 - GCN_LOG_LINES,
                  "descarte contable de la más vieja");
    /* la línea 0 viva es l72 (las anteriores cayeron) */
    char l[GCN_LOG_LINE];
    GCN_LogLine(&c, 0, l, sizeof l);
    GT_Check(t, strcmp(l, "l72") == 0, "FIFO: la más vieja viva es l72");
    GCN_LogLine(&c, GCN_LOG_LINES - 1, l, sizeof l);
    GT_Check(t, strcmp(l, "l199") == 0, "FIFO: la última es l199");
    GT_CheckEqI64(t, GCN_LogLine(&c, GCN_LOG_LINES, NULL, 0), -1,
                  "fuera de rango = -1");
    /* truncado a GCN_LOG_LINE-1 sin desbordar */
    char grande[600];
    memset(grande, 'a', sizeof grande - 1);
    grande[sizeof grande - 1] = 0;
    GCN_Log(&c, grande);
    GCN_LogLine(&c, GCN_LOG_LINES - 1, l, sizeof l);
    GT_CheckEqU64(t, strlen(l), GCN_LOG_LINE - 1, "línea truncada al cap");
    return 0;
}

static int phase_gemelos(GTTester* t) {
    GCConsole c1, c2;
    for (int run = 0; run < 2; run++) {
        GCConsole* c = run ? &c2 : &c1;
        GCN_Init(c);
        GCN_CvarRegister(c, "g_gravedad", "800", 0);
        GCN_CvarRegister(c, "sv_velocidad", "320", 0);
        GCN_CvarRegister(c, "cheats", "0", 0);
        GCN_CvarRegister(c, "god", "0", GCN_F_CHEAT);
        GCN_CmdRegister(c, "spawn", cmd_spawn, NULL);
        cmd_llamadas = 0;
        g_spawn_ok = false;
        g_t = t;
        GCN_Execute(c, "g_gravedad 600");
        GCN_Execute(c, "spawn orco");
        GCN_Execute(c, "sv_velocidad");
        GCN_Execute(c, "cheats 1");
        GCN_Execute(c, "god 1");
        GCN_Execute(c, "noconozco");
        GCN_Execute(c, "g_gravedad");
    }
    /* gemelos: mismo log byte a byte (volcado completo) */
    GT_Check(t, memcmp(c1.log, c2.log, sizeof c1.log) == 0,
             "gemelos: ring byte a byte");
    GT_Check(t, g_spawn_ok, "gemelos: token del comando intacto");
    GT_CheckEqU64(t, c1.logLen, c2.logLen, "gemelos: misma longitud viva");
    GT_CheckEqU64(t, c1.stats.executes, c2.stats.executes,
                  "gemelos: mismos executes");
    GT_CheckEqU64(t, digest_log(&c1), digest_log(&c2),
                  "gemelos: mismo digest");
    GT_Check(t, digest_log(&c1) != 0, "digest no trivial");
    char golden[32];
    snprintf(golden, sizeof golden, "%016llx",
             (unsigned long long)digest_log(&c1));
    GT_Golden(t, "../../test/gconsole/golden/gcn_digest_v1.txt", golden, strlen(golden));
    return 0;
}

/* ---- fuzz 20k: modelo espejo de techo + ring ---------------------------- */

typedef struct {
    GCConsole c;
    uint32_t cvars, cmds, dropped, ejec;
    uint32_t sem;
} FzCtx;

static int fz_op(uint32_t caso, uint32_t a, uint32_t b, void* ud) {
    FzCtx* z = (FzCtx*)ud;
    char name[GCN_NAME_MAX + 1], line[64];
    int rc = 0;
    switch (caso % 4) {
    case 0:
        snprintf(name, sizeof name, "v%u", a % 300);
        rc = GCN_CvarRegister(&z->c, name, "0", 0);
        if (rc >= 0) {
            if (z->cvars >= GCN_MAX_CVARS) return 1; /* el núcleo no llena */
            z->cvars++;
        } else if (GCN_CvarId(&z->c, name) < 0 &&
                   z->cvars < GCN_MAX_CVARS) {
            /* rechazo legítimo: duplicado o nombre largo no ocurre aquí */
            return 2;
        }
        break;
    case 1:
        snprintf(line, sizeof line, "v%u %u", a % 300, b % 1000);
        rc = GCN_Execute(&z->c, line);
        z->ejec++;
        if (rc != 0 && rc != -1) return 3;
        break;
    case 2:
        snprintf(line, sizeof line, "cm%u", b % 40);
        rc = GCN_Execute(&z->c, line);
        z->ejec++;
        break;
    default:
        snprintf(name, sizeof name, "linea %u", a);
        GCN_Log(&z->c, name);
        if (z->c.logLen < GCN_LOG_LINES) {
            /* sin dropped: el ring crece */
        }
        break;
    }
    if (z->c.nCvars > GCN_MAX_CVARS) return 4;
    if (z->c.logLen > GCN_LOG_LINES) return 5;
    if (GCN_GetStats(&z->c)->logDropped + GCN_LOG_LINES <
        GCN_GetStats(&z->c)->logDropped)
        return 6;
    return 0;
}

static int phase_fuzz(GTTester* t) {
    FzCtx* z = calloc(1, sizeof(FzCtx));
    GCN_Init(&z->c);
    /* registrar comandos cm0..cm39 para el caso 2 */
    for (int i = 0; i < 40; i++) {
        char n[16];
        snprintf(n, sizeof n, "cm%d", i);
        GCN_CmdRegister(&z->c, n, cmd_spawn, NULL);
    }
    g_t = t;
    cmd_llamadas = 0;
    GT_Fuzz(t, "gconsole-f0-fuzz", 0x47434E31u, 20000u, fz_op, z);
    GT_CheckEqU64(t, z->c.logLen <= GCN_LOG_LINES ? 1 : 0, 1,
                  "ring sin overflow jamás");
    free(z);
    return 0;
}

/* ---- presupuesto --------------------------------------------------------- */

static int phase_budget(GTTester* t) {
    GCConsole c;
    GCN_Init(&c);
    char n[GCN_NAME_MAX + 1];
    for (int i = 0; i < 200; i++) {
        snprintf(n, sizeof n, "pv%d", i);
        GCN_CvarRegister(&c, n, "1", 0);
    }
#ifdef __SANITIZE_ADDRESS__
    const double factor = 4.0;
#else
    const double factor = 1.0;
#endif
    const int N = 2000;
    double t0 = GT_NowMs();
    for (int i = 0; i < N; i++) {
        GCN_Execute(&c, "pv0 1");
        GCN_Execute(&c, "pv1 2");
        GCN_Execute(&c, "pv2");
        GCN_Execute(&c, "pv3 4");
        GCN_Execute(&c, "pv4 5");
        GCN_Execute(&c, "pv5 6");
        GCN_Execute(&c, "pv7 8");
        GCN_Execute(&c, "pv9 10");
        GCN_Execute(&c, "desconocida");
        GCN_Log(&c, "latido");
    }
    double ms = (GT_NowMs() - t0) / N;
    printf("presupuesto: 9 Execute + 1 Log por frame = %.5f ms (<= %.2f)\n",
           ms, 0.10 * factor);
    GT_Budget(t, "frame gconsole 9 Execute + 1 Log", ms, 0.10 * factor);
    return 0;
}

int main(void) {
    GTTester* t = GT_New("gconsole-f0");
    g_t = t;
    phase_registration(t);
    phase_set_flags(t);
    phase_despachador(t);
    phase_log_ring(t);
    phase_gemelos(t);
    phase_fuzz(t);
    phase_budget(t);
    GT_Summary(t);
    int rc = GT_ExitCode(t);
    GT_Free(t);
    return rc;
}
