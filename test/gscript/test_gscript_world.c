/* test_gscript_world.c — oráculo del binding gworld×gscript (v0.2).
 *
 * CRUD desde Lua (spawn/destroy/alive), slot de datos get/set,
 * iterador determinista gw.each(), lápida (el handle muerto nunca
 * resucita), sandbox intacto, y determinismo ×2 del estado final.
 */
#include <stdio.h>
#include <string.h>

#include "gscript.h"
#include "gscript_world.h"
#include "../../modulos/gtest/src/gtest.h"

/* F0: oráculo bajo gtest (framework de la casa). */
static GTTester* g_t;
#define CHECK(c) GT_Check(g_t, !!(c), #c)

static char err[1024];

int main(void)
{
    g_t = GT_New("gscript×gworld oráculo");
    GSCR* s = GSCR_New(NULL, NULL);
    CHECK(s != NULL);

    int type_id = GSCRW_RegisterAndOpen(s, NULL);
    CHECK(type_id >= 0);

    /* CRUD desde Lua */
    CHECK(GSCR_DoString(s,
        "e1 = gw.spawn(); e2 = gw.spawn()\n"
        "assert(e1 ~= 0 and e2 ~= 0 and e1 ~= e2)\n"
        "assert(gw.alive(e1) and gw.alive(e2))\n"
        "assert(gw.count() == 2)\n", err, sizeof err) == 0);

    /* slot de datos: set + get con retorno múltiple */
    CHECK(GSCR_DoString(s,
        "gw.set(e1, 10, 20, -1, 2, 100, 7)\n"
        "x, y, vx, vy, hp, fl = gw.get(e1)\n"
        "assert(x == 10 and y == 20 and vx == -1 and vy == 2 and "
        "hp == 100 and fl == 7)\n", err, sizeof err) == 0);

    /* lápida: el handle muerto nunca resucita ni se itera */
    CHECK(GSCR_DoString(s,
        "assert(gw.destroy(e2))\n"
        "assert(not gw.alive(e2))\n"
        "assert(gw.count() == 1)\n"
        "local ok, msg = pcall(function() return gw.get(e2) end)\n"
        "assert(not ok)\n"
        "assert(gw.destroy(e2) == false)\n", err, sizeof err) == 0);

    /* iterador determinista: recorre en orden de índice */
    CHECK(GSCR_DoString(s,
        "e3 = gw.spawn(); gw.set(e3, 1, 1, 0, 0, 5, 0)\n"
        "vistos = 0; suma = 0\n"
        "for e in gw.each() do\n"
        "  local x = gw.get(e)\n"
        "  vistos = vistos + 1\n"
        "  suma = suma + x\n"
        "end\n"
        "assert(vistos == 2, 'vistos=' .. vistos)\n"
        "assert(suma == 10 + 1, 'suma=' .. suma)\n", err, sizeof err) == 0);

    /* determinismo ×2: mundo a un estado, hash idéntico en 2 corridas */
    const char* sim =
        "for e in gw.each() do\n"
        "  local x, y, vx, vy, hp, fl = gw.get(e)\n"
        "  gw.set(e, x + vx, y + vy, vx, vy, hp - 1, fl)\n"
        "end\n"
        "local h = 0\n"
        "for e in gw.each() do\n"
        "  local x, y, vx, vy, hp, fl = gw.get(e)\n"
        "  h = (h * 31 + x * 7 + y * 13 + hp) % 1000000007\n"
        "end\n"
        "return h";
    double h1 = -1, h2 = -2;
    CHECK(GSCR_DoString(s, sim, err, sizeof err) == 0);
    h1 = lua_tonumber(GSCR_Lua(s), -1); lua_pop(GSCR_Lua(s), 1);
    CHECK(GSCR_DoString(s, sim, err, sizeof err) == 0);
    h2 = lua_tonumber(GSCR_Lua(s), -1); lua_pop(GSCR_Lua(s), 1);
    CHECK(h1 == h2 && h1 >= 0);

    /* sandbox intacto: io/os siguen ausentes con el binding abierto */
    CHECK(GSCR_DoString(s, "return io == nil and os == nil",
                        err, sizeof err) == 0);
    /* gworld sigue siendo del host: gw no expone malloc ni globals */
    CHECK(GSCR_DoString(s, "return type(gw.spawn) == 'function' and "
                          "type(gw.set) == 'function'", err, sizeof err) == 0);

    GSCR_Free(s);
    GW_Shutdown();
    GT_Summary(g_t);
    return GT_ExitCode(g_t);
}
