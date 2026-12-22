/* demo_gscript_hotfix.c — demo S3: BUG CORREGIDO SIN RECOMPILAR.
 *
 * Torreta headless vs objetivo determinista. El comportamiento de apuntado
 * vive en behavior.lua. El script v1 tiene un bug (eje Y invertido): la
 * torreta NO acierta NUNCA (síntoma medible: aciertos = 0). El HOST edita
 * el fichero EN VIVO (escribe v2 con el signo corregido) y re-ejecuta
 * GSCR_DoFile sobre el MISMO estado y el MISMO binario: hot-reload sin
 * recompilar. La misma torreta pasa a acertar (aciertos >= 8).
 * Verificación: traza completa ×2 byte a byte idéntica (memcmp) y A/B:
 * la traza SIN hotfix difiere de la CON hotfix.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "gscript.h"

#define TICKS 240
#define SHOT_EVERY 8

typedef struct {
    double aim_x, aim_y;      /* punto de apuntado fijado por el script */
    double hits;              /* acumulador para la traza A/B           */
} Torreta;

static Torreta g_t;

static int api_set_aim(lua_State* L)
{
    g_t.aim_x = luaL_checknumber(L, 1);
    g_t.aim_y = luaL_checknumber(L, 2);
    return 0;
}

static const luaL_Reg TORRETA_API[] = {
    { "set_aim", api_set_aim },
    { NULL, NULL }
};

static const char* SCRIPT_V1 =   /* BUG: eje Y invertido */
    "-- behavior.lua v1 (BUG): apunta con Y al revés\n"
    "function apuntar(tx, ty)\n"
    "  return tx, -ty\n"
    "end\n";

static const char* SCRIPT_V2 =   /* corregido */
    "-- behavior.lua v2 (corregido por el editor en vivo)\n"
    "function apuntar(tx, ty)\n"
    "  return tx, ty\n"
    "end\n";

typedef struct {
    char traza[16384];
    int aciertos_phase1;
    int aciertos_phase2;
    int shots_phase2;
} Corrida;

static double obj_x(int t) { return 6.0 + 5.0 * cos(6.283185307 * t / 120.0); }
static double obj_y(int t) { return 6.0 + 5.0 * sin(6.283185307 * t / 120.0); }

static void escribe_script(const char* texto)
{
    FILE* f = fopen("build/behavior.lua", "w");
    if (!f) { fprintf(stderr, "no puedo escribir build/behavior.lua\n"); exit(1); }
    fputs(texto, f);
    fclose(f);
}

/* Una corrida completa: v1 (bug) -> hotfix EN VIVO -> v2 (corregido). */
static void corre(Corrida* c)
{
    GSCR* s = GSCR_New(NULL, NULL);
    char err[1024] = "";

    escribe_script(SCRIPT_V1);
    memset(&g_t, 0, sizeof g_t);
    g_t.aim_x = g_t.aim_y = -999;
    c->traza[0] = '\0';
    c->aciertos_phase1 = c->aciertos_phase2 = c->shots_phase2 = 0;

    GSCR_Table(s, "torreta", TORRETA_API);
    if (GSCR_DoFile(s, "build/behavior.lua", err, sizeof err) != 0) {
        fprintf(stderr, "script v1 no carga: %s\n", err);
        exit(1);
    }

    for (int t = 1; t <= TICKS; t++) {
        double tx = obj_x(t), ty = obj_y(t);
        if (t % SHOT_EVERY == 0) {
            double args[2] = { tx, ty }, rets[2];
            int nret = 0;
            if (GSCR_Call(s, "apuntar", args, 2, rets, 2, &nret,
                          err, sizeof err) != 0) {
                fprintf(stderr, "apuntar fallo: %s\n", err);
                exit(1);
            }
            if (nret == 2) { g_t.aim_x = rets[0]; g_t.aim_y = rets[1]; }

            double dx = g_t.aim_x - tx, dy = g_t.aim_y - ty;
            int hit = (dx * dx + dy * dy) < 0.25;
            if (t <= TICKS / 2) {
                if (hit) c->aciertos_phase1++;
            } else {
                c->shots_phase2++;
                if (hit) c->aciertos_phase2++;
            }
            if (hit) g_t.hits += 1.0;

            char line[128];
            snprintf(line, sizeof line,
                     "t=%d aim=(%.2f,%.2f) obj=(%.2f,%.2f) hit=%d\n",
                     t, g_t.aim_x, g_t.aim_y, tx, ty, hit);
            size_t n = strlen(c->traza);
            if (n + strlen(line) < sizeof c->traza) strcpy(c->traza + n, line);
        }
        if (t == TICKS / 2) {
            /* HOTFIX EN VIVO: el editor escribe v2 y el host re-ejecuta el
             * fichero sobre el MISMO estado — mismo binario, sin recompilar */
            escribe_script(SCRIPT_V2);
            if (GSCR_DoFile(s, "build/behavior.lua", err, sizeof err) != 0) {
                fprintf(stderr, "hotfix no carga: %s\n", err);
                exit(1);
            }
        }
    }
    GSCR_Free(s);
}

int main(void)
{
    Corrida a, b;
    corre(&a);
    corre(&b);   /* ×2: mismo estado inicial, misma traza */

    int identica = memcmp(a.traza, b.traza, sizeof a.traza) == 0;

    Corrida without_fix;              /* A/B: el hotfix es la causa */
    escribe_script(SCRIPT_V1);
    GSCR* s = GSCR_New(NULL, NULL);
    char err[1024];
    memset(&without_fix, 0, sizeof without_fix);
    memset(&g_t, 0, sizeof g_t);
    g_t.aim_x = g_t.aim_y = -999;
    GSCR_Table(s, "torreta", TORRETA_API);
    GSCR_DoFile(s, "build/behavior.lua", err, sizeof err);
    for (int t = 1; t <= TICKS; t++) {
        double tx = obj_x(t), ty = obj_y(t);
        if (t % SHOT_EVERY == 0) {
            double args[2] = { tx, ty }, rets[2];
            int nret = 0;
            GSCR_Call(s, "apuntar", args, 2, rets, 2, &nret, err, sizeof err);
            if (nret == 2) { g_t.aim_x = rets[0]; g_t.aim_y = rets[1]; }
            double dx = g_t.aim_x - tx, dy = g_t.aim_y - ty;
            if (dx * dx + dy * dy < 0.25) without_fix.aciertos_phase2++;
        }
    }
    GSCR_Free(s);
    int ab_distinta = (a.aciertos_phase2 != without_fix.aciertos_phase2);

    printf("fase 1 (bug): aciertos=%d (esperado 0)\n", a.aciertos_phase1);
    printf("fase 2 (tras hotfix en vivo): aciertos=%d/%d\n",
           a.aciertos_phase2, a.shots_phase2);
    printf("A/B sin hotfix: aciertos=%d (distinto=%d)\n",
           without_fix.aciertos_phase2, ab_distinta);
    printf("determinismo x2: %s\n",
           identica ? "IDENTICO (memcmp)" : "DIFIERE");
    int ok = a.aciertos_phase1 == 0 && a.aciertos_phase2 >= 8 &&
             ab_distinta && identica;
    printf("HOTFIX_SIN_RECOMPILAR: %s\n", ok ? "OK" : "FALLO");
    remove("build/behavior.lua");
    return ok ? 0 : 1;
}
