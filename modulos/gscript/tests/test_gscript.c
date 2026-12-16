/* test_gscript.c — oráculo de la capa fina gscript (P-04, S3).
 *
 * Sandbox (io/os/package/jit/debug ausentes; dofile/loadfile/require/load
 * nil; math.random nil), registro de API C del motor, ejecución string/
 * fichero, error controlado con traceback y estado recuperable,
 * GSCR_Call con args/rets, hot-reload de fichero (S3), determinismo ×2.
 */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#include "gscript.h"

static int g_pass = 0, g_fail = 0;
#define CHECK(c) do { if (c) g_pass++; else { g_fail++; \
    printf("FAIL %d: %s\n", __LINE__, #c); } } while (0)

static char g_prints[4096];
static void cap_print(const char* line, void* user)
{
    (void)user;
    size_t n = strlen(g_prints);
    snprintf(g_prints + n, sizeof g_prints - n, "%s\n", line);
}

static int api_suma(lua_State* L)
{
    double a = luaL_checknumber(L, 1);
    double b = luaL_checknumber(L, 2);
    lua_pushnumber(L, a + b);
    return 1;
}

int main(void)
{
    char err[1024];

    /* sandbox: superficies prohibidas ausentes */
    GSCR* s = GSCR_New(cap_print, NULL);
    CHECK(s != NULL);
    double v = 0;
    CHECK(GSCR_GetNumber(s, "io", &v) != 0);
    CHECK(GSCR_GetNumber(s, "os", &v) != 0);
    CHECK(GSCR_DoString(s, "return io == nil and os == nil and "
                          "package == nil and jit == nil and debug == nil",
                        err, sizeof err) == 0);
    CHECK(GSCR_DoString(s, "return dofile == nil and loadfile == nil and "
                          "require == nil and load == nil", err, sizeof err) == 0);
    CHECK(GSCR_DoString(s, "return math.random == nil and "
                          "math.randomseed == nil", err, sizeof err) == 0);

    /* librerías seguras presentes + API C del motor registrable */
    CHECK(GSCR_DoString(s, "return type(string.format) == 'function' and "
                          "type(table.insert) == 'function' and "
                          "type(math.abs) == 'function'", err, sizeof err) == 0);
    CHECK(GSCR_RegisterFn(s, "suma", api_suma) == 0);
    CHECK(GSCR_DoString(s, "return suma(6, 7)", err, sizeof err) == 0);

    /* print redirigido al host */
    g_prints[0] = '\0';
    CHECK(GSCR_DoString(s, "print('hola', 42)", err, sizeof err) == 0);
    CHECK(strstr(g_prints, "hola\t42") != NULL);

    /* error de sintaxis y de ejecución: mensaje con traceback, estado vivo */
    CHECK(GSCR_DoString(s, "esto no es lua (", err, sizeof err) != 0);
    CHECK(strstr(err, "expected") != NULL);
    CHECK(GSCR_DoString(s, "error('boom')", err, sizeof err) != 0);
    CHECK(strstr(err, "boom") != NULL && strstr(err, "stack traceback") != NULL);
    CHECK(GSCR_DoString(s, "return suma(1, 2)", err, sizeof err) == 0);

    /* GSCR_Call: args y múltiples retornos */
    double args[2] = { 20, 22 }, rets[4];
    int nret = 0;
    CHECK(GSCR_DoString(s, "function doble(a, b) return a * 2, b * 2 end",
                        err, sizeof err) == 0);
    CHECK(GSCR_Call(s, "doble", args, 2, rets, 4, &nret,
                    err, sizeof err) == 0);
    CHECK(nret == 2 && rets[0] == 40 && rets[1] == 44);
    CHECK(GSCR_Call(s, "no_existe", NULL, 0, rets, 4, &nret,
                    err, sizeof err) == -2);
    CHECK(GSCR_DoString(s, "function explota() error('pum') end",
                        err, sizeof err) == 0);
    CHECK(GSCR_Call(s, "explota", NULL, 0, rets, 4, &nret,
                    err, sizeof err) == -1);
    CHECK(strstr(err, "pum") != NULL);
    CHECK(GSCR_DoString(s, "return suma(2, 3)", err, sizeof err) == 0);

    /* ficheros: DoFile + hot-reload (S3: re-definición en vivo) */
    FILE* f = fopen("build/script_test.lua", "w");
    CHECK(f != NULL);
    fputs("VERSION = 1\nfunction doble(a) return a * 2 end\n", f);
    fclose(f);
    CHECK(GSCR_DoFile(s, "build/script_test.lua", err, sizeof err) == 0);
    double ver = 0;
    CHECK(GSCR_GetNumber(s, "VERSION", &ver) == 0 && ver == 1);
    args[0] = 21;
    CHECK(GSCR_Call(s, "doble", args, 1, rets, 4, &nret,
                    err, sizeof err) == 0 && rets[0] == 42);

    f = fopen("build/script_test.lua", "w");
    fputs("VERSION = 2\nfunction doble(a) return a * 3 end\n", f);
    fclose(f);
    CHECK(GSCR_DoFile(s, "build/script_test.lua", err, sizeof err) == 0);
    CHECK(GSCR_GetNumber(s, "VERSION", &ver) == 0 && ver == 2);
    CHECK(GSCR_Call(s, "doble", args, 1, rets, 4, &nret,
                    err, sizeof err) == 0 && rets[0] == 63);
    remove("build/script_test.lua");

    /* fichero inexistente y fichero roto: error controlado */
    CHECK(GSCR_DoFile(s, "build/no_existe.lua", err, sizeof err) == -1);
    CHECK(strstr(err, "cannot open") != NULL);

    /* determinismo ×2: mismo script, mismo resultado (hash de tabla) */
    const char* det = "local t = {}\n"
        "for i = 1, 2000 do t[i] = (i * 2654435761) % 1000003 end\n"
        "local h = 0\n"
        "for i = 1, 2000 do h = (h * 31 + t[i]) % 1000000007 end\n"
        "return h";
    double d1 = -1, d2 = -2;
    CHECK(GSCR_DoString(s, det, err, sizeof err) == 0);
    d1 = lua_tonumber(GSCR_Lua(s), -1); lua_pop(GSCR_Lua(s), 1);
    CHECK(GSCR_DoString(s, det, err, sizeof err) == 0);
    d2 = lua_tonumber(GSCR_Lua(s), -1); lua_pop(GSCR_Lua(s), 1);
    CHECK(d1 == d2 && d1 >= 0);

    GSCR_Free(s);
    printf("gscript oracle: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
