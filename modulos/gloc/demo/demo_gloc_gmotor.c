/* demo_gloc_gmotor.c — S6: gloc × gmotor, cambio de idioma EN VIVO.
 * Un bucle gmotor determinista (dt del host, 120 frames) cuyo HUD se
 * compone CADA frame con GLC_FormatById (ids internados); a mitad de
 * partida el idioma activo cambia dentro del update y la tabla "en" se
 * RECARGA con texto editado: el mismo id sirve el texto nuevo sin que
 * nadie re-registerce nada. Compuesta SOLO por APIs públicas de ambos
 * módulos. Sale 0 solo si todas las expectativas se cumplen. */
#include "gloc.h"
#include "gmotor.h"

#include <stdio.h>
#include <string.h>

#define FRAMES 120

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, msg) do { g_checks++; \
    if (!(cond)) { printf("  FAIL %s (línea %d)\n", msg, __LINE__); g_fail++; } \
} while (0)

typedef struct {
    GLCWorld* loc;
    int       frame;
    char      hud[FRAMES][64];   /* lo renderizado en cada frame */
    uint32_t  id_score, id_lives, id_menu;
} Mundo;

static const char *TABLA_ES =
    "# español\n"
    "hud.score = PUNTOS: {0}\n"
    "hud.lives = VIDAS: {0}\n"
    "menu.title = Aventura Épica\n";

static const char *TABLA_EN =
    "# english\n"
    "hud.score = SCORE: {0}\n"
    "hud.lives = LIVES: {0}\n"
    "menu.title = Epic Adventure\n";

static const char *TABLA_EN_EDITADA =
    "# english (rebalanceo de textos en vivo)\n"
    "hud.score = SCORE: {0} pts\n"
    "hud.lives = LIVES LEFT: {0}\n"
    "menu.title = Epic Adventure II\n";

static void update(GMotor* m, double dt, void* ud)
{
    (void)m; (void)dt;
    Mundo* w = (Mundo*)ud;
    w->frame++;
    if (w->frame == 60)  GLC_SetLanguage(w->loc, "en");       /* cambio EN VIVO */
    if (w->frame == 90)  GLC_LoadLanguage(w->loc, "en", TABLA_EN_EDITADA);
}

static void render(GMotor* m, double alpha, void* ud)
{
    (void)m; (void)alpha;
    Mundo* w = (Mundo*)ud;
    if (w->frame == 0 || w->frame > FRAMES) return;
    char linea[48];
    const char* args[1] = { "1234" };
    GLC_FormatById(w->loc, w->id_score, linea, sizeof linea, args, 1);
    snprintf(w->hud[w->frame - 1], sizeof w->hud[0], "f%03d|%s", w->frame, linea);
}

int main(void)
{
    printf("== gloc × gmotor: cambio de idioma en vivo ==\n");

    GLCConfig lc = { 0, 0 };
    Mundo w;
    memset(&w, 0, sizeof w);
    w.loc = GLC_New(&lc);
    if (!w.loc) return 1;
    CHECK(GLC_LoadLanguage(w.loc, "es", TABLA_ES) == 3, "carga es (3 entradas)");
    CHECK(GLC_LoadLanguage(w.loc, "en", TABLA_EN) == 3, "carga en (3 entradas)");
    CHECK(GLC_SetLanguage(w.loc, "es"), "idioma activo es");

    /* ids internados ANTES del vuelo: no cambian ni con idioma ni con recarga */
    w.id_score = GLC_Intern(w.loc, "hud.score");
    w.id_lives = GLC_Intern(w.loc, "hud.lives");
    w.id_menu  = GLC_Intern(w.loc, "menu.title");
    CHECK(w.id_score == GLC_Intern(w.loc, "hud.score"), "id estable");

    GMCfg cfg = GM_DefaultCfg();
    GMCbs cbs;
    memset(&cbs, 0, sizeof cbs);
    cbs.update = update;
    cbs.render = render;
    GMotor m;
    CHECK(GM_Init(&m, &cfg, &cbs, &w) == GM_OK, "GM_Init");

    /* bucle del host: dt fijo 1/60, sin reloj del sistema */
    const double dt = 1.0 / 60.0;
    for (int i = 0; i < FRAMES; i++) {
        GM_Tick(&m, dt);
        GM_Draw(&m);
    }

    CHECK(m.stats.ticks == FRAMES, "ticks = 120");
    CHECK(m.stats.updates == FRAMES - 1, "updates = 119 (primer dt anulado)");
    CHECK(m.stats.draws == FRAMES, "draws = 120");

    /* frames 1..59: español; 60..89: inglés EN VIVO; 90..120: inglés editado */
    CHECK(strstr(w.hud[0],   "PUNTOS: 1234") != NULL, "f001 en español");
    CHECK(strstr(w.hud[58],  "PUNTOS: 1234") != NULL, "f059 aún español");
    CHECK(strstr(w.hud[59],  "SCORE: 1234")  != NULL, "f060 YA inglés (cambio dentro del update)");
    CHECK(strstr(w.hud[88],  "SCORE: 1234")  != NULL, "f089 inglés original");
    CHECK(strstr(w.hud[89],  "SCORE: 1234 pts") != NULL, "f090 tabla RECARGADA en vivo");
    CHECK(strstr(w.hud[FRAMES - 2], "SCORE: 1234 pts") != NULL,
          "f119 persiste el texto nuevo (119 updates: primer dt anulado)");

    /* el resto del manifiesto sigue servible por id tras la recarga parcial */
    char buf[48];
    const char* args2[1] = { "3" };
    GLC_FormatById(w.loc, w.id_lives, buf, sizeof buf, args2, 1);
    CHECK(strstr(buf, "LIVES LEFT: 3") != NULL, "otra clave de la tabla editada");
    GLC_FormatById(w.loc, w.id_menu, buf, sizeof buf, NULL, 0);
    CHECK(strcmp(buf, "Epic Adventure II") == 0, "tercera clave de la tabla editada");

    /* fallback: la clave que la tabla editada ya no trae cae a... está, es la misma */
    CHECK(strcmp(GLC_Language(w.loc), "en") == 0, "idioma activo en");

    /* gemelos: el guion completo es reproducible byte a byte */
    {
        static char ca[16384], cb[16384];
        memset(ca, 0, sizeof ca); memset(cb, 0, sizeof cb);
        for (int g = 0; g < 2; g++) {
            Mundo t;
            memset(&t, 0, sizeof t);
            GLCWorld* loc = GLC_New(&lc);
            if (!loc) return 1;
            GLC_LoadLanguage(loc, "es", TABLA_ES);
            GLC_LoadLanguage(loc, "en", TABLA_EN);
            GLC_SetLanguage(loc, "es");
            t.id_score = GLC_Intern(loc, "hud.score");
            t.loc = loc;
            GMotor mm;
            GMCbs c2;
            memset(&c2, 0, sizeof c2);
            c2.update = update;
            c2.render = render;
            GM_Init(&mm, &cfg, &c2, &t);
            char (*dest)[64] = (g ? (char (*)[64])cb : (char (*)[64])ca);
            size_t off = 0;
            for (int i = 0; i < FRAMES; i++) {
                GM_Tick(&mm, dt);
                GM_Draw(&mm);
            }
            for (int i = 0; i < FRAMES; i++)
                off += (size_t)snprintf(dest[0] + off, 70, "%s\n", t.hud[i]);
            GLC_Free(loc);
        }
        int ig = memcmp(ca, cb, sizeof ca) == 0;
        CHECK(ig, "mundos gemelos idénticos (memcmp)");
        if (!ig) printf("A=|%.200s|\nB=|%.200s|\n", ca, cb);
    }

    GLC_Free(w.loc);
    printf("checks=%d fallos=%d\n", g_checks, g_fail);
    if (g_fail == 0) printf("DEMO_OK\n");
    return g_fail ? 1 : 0;
}
