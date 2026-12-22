/* demo_gscript_world.c — demo v0.2: comportamient del juego EN SCRIPT
 * sobre el mundo ECS (gworld) vía el binding gscript_world.h.
 *
 * 5 enemigos (entidades gworld con slot script) piensan en Lua cada
 * tick: caminan hacia el jugador y al llegar se autodestruyen
 * (gw.destroy). Verificación numérica: capturas antes/después con
 * hash determinista, traza de 240 ticks ×2 IDÉNTICA (memcmp), y
 * A/B: el mundo SIN script no se mueve (los handles siguen vivos y
 * en su posición inicial).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gscript.h"
#include "gscript_world.h"

#define ENEMIES 5
#define TICKS 240

typedef struct {
    char traza[8192];
    int captures;
    int alive_final;
    uint64_t hash_final;
} Corrida;

static const char* SCRIPT =
    "-- IA de los enemigos: caminar hacia el jugador (100,100) y\n"
    "-- autodestruirse al llegar (comportamiento TODO en script).\n"
    "function pensar()\n"
    "  for e in gw.each() do\n"
    "    local x, y, vx, vy, hp, fl = gw.get(e)\n"
    "    local dx = 100 - x\n"
    "    local dy = 100 - y\n"
    "    if dx < 0 then dx = -dx end\n"
    "    if dy < 0 then dy = -dy end\n"
    "    if dx <= 2 and dy <= 2 then\n"
    "      gw.destroy(e)\n"
    "    else\n"
    "      local mx, my = 0, 0\n"
    "      if 100 - x >= 2 then mx = 1 elseif 100 - x <= -2 then mx = -1 end\n"
    "      if 100 - y >= 2 then my = 1 elseif 100 - y <= -2 then my = -1 end\n"
    "      gw.set(e, x + mx * 2, y + my * 2, mx, my, hp, fl)\n"
    "    end\n"
    "  end\n"
    "end\n";

static uint64_t hash_world(void)
{
    uint64_t h = 1469598103934665603ULL;
    for (GWEntity e = GW_QueryFirst(gscrw_type_id); e;
         e = GW_QueryNext(gscrw_type_id, e)) {
        GSCRW_Slot* s = (GSCRW_Slot*)GW_Get(e, gscrw_type_id);
        if (!s) continue;
        h = (h ^ (uint64_t)(uint32_t)s->x) * 1099511628211ULL;
        h = (h ^ (uint64_t)(uint32_t)s->y) * 1099511628211ULL;
        h = (h ^ (uint64_t)(uint32_t)s->hp) * 1099511628211ULL;
    }
    return h;
}

static void corre(Corrida* c, int with_script)
{
    memset(c, 0, sizeof *c);
    GSCR* s = GSCR_New(NULL, NULL);
    char err[1024] = "";

    int tid = GSCRW_RegisterAndOpen(s, NULL);
    if (tid < 0) { fprintf(stderr, "no se registra el slot script\n"); exit(1); }

    /* el script (si con_script) se carga UNA vez; los ticks solo llaman */
    if (with_script) {
        if (GSCR_DoString(s, SCRIPT, err, sizeof err) != 0) {
            fprintf(stderr, "script: %s\n", err);
            exit(1);
        }
    }

    GWEntity is[ENEMIES];
    for (int i = 0; i < ENEMIES; i++) {
        is[i] = GW_Spawn();          /* el binding adjunta el slot */
        GSCRW_Slot init = { 10 * i, 200 - 30 * i, 0, 0, 3, i };
        GW_Attach(is[i], tid, &init);
    }

    for (int t = 1; t <= TICKS; t++) {
        if (with_script) {
            if (GSCR_Call(s, "pensar", NULL, 0, NULL, 0, NULL,
                          err, sizeof err) != 0) {
                fprintf(stderr, "pensar: %s\n", err);
                exit(1);
            }
        }
        if (t % 30 == 0) {
            int alive = 0, capturados = 0;
            for (int i = 0; i < ENEMIES; i++)
                if (GW_Alive(is[i])) alive++;
                else capturados++;
            char line[96];
            snprintf(line, sizeof line, "t=%d vivos=%d capturas=%d\n",
                     t, alive, capturados);
            size_t n = strlen(c->traza);
            if (n + strlen(line) < sizeof c->traza)
                strcpy(c->traza + n, line);
        }
    }
    c->captures = ENEMIES;
    c->alive_final = 0;
    for (int i = 0; i < ENEMIES; i++)
        if (GW_Alive(is[i])) c->alive_final++;
    c->captures -= c->alive_final;
    c->hash_final = hash_world();

    GSCR_Free(s);
    GW_Shutdown();
}

int main(void)
{
    Corrida a, b, without_script;
    corre(&a, 1);
    corre(&b, 1);
    corre(&without_script, 0);

    int identica = memcmp(a.traza, b.traza, sizeof a.traza) == 0;
    int hash_equal = a.hash_final == b.hash_final;
    int ab_different = a.hash_final != without_script.hash_final;

    printf("traza: %s", a.traza);
    printf("capturas (script): %d, sin script: %d\n",
           a.captures, without_script.captures);
    printf("hash mundo: script=%llu sin_script=%llu\n",
           (unsigned long long)a.hash_final,
           (unsigned long long)without_script.hash_final);
    printf("determinismo ×2: %s (hash %s)\n",
           identica ? "IDENTICO" : "DIFIERE",
           hash_equal ? "IGUAL" : "DIFERENTE");
    printf("A/B (el script es la causa): %s\n",
           ab_different ? "DISTINTO" : "IGUAL");
    int ok = a.captures == ENEMIES && without_script.captures == 0 &&
             identica && hash_equal && ab_different;
    printf("GSCRIPT_WORLD: %s\n", ok ? "OK" : "FALLO");
    return ok ? 0 : 1;
}
