/* demo_lua — validación de la base de scripting adoptada para gscript (P-04).
 *
 * REGLA DE ADOPCIÓN (admin 2026-12-15): base externa madura + capa fina amigable.
 * Lenguaje elegido por el admin: Lua. Base adoptada: LuaJIT 2.1 (MIT, vendored
 * en ../vendor/luajit) — JIT con bytecode compatible Lua 5.1.
 *
 * Oráculos:
 *   1. estado + script con retorno numérico         -> cálculo correcto
 *   2. función C expuesta a Lua (API amable)        -> Lua llama a nuestro API
 *   3. rendimiento JIT: 10M iteraciones en Lua      -> < 1 s (JIT activo)
 *   4. determinismo: mismo script x2                -> resultado idéntico
 *   5. sandbox: entorno vacío sin librería estándar -> sin IO del sandbox
 *   6. error de script controlado                   -> estado recuperable
 */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <lualib.h>
#include <lauxlib.h>
#include <lua.h>

static int fallos = 0;
#define CHECK(cond, msg) do { int _ok = !!(cond); printf("  %s: %s\n", _ok ? "PASS " : "FALLO", msg); if (!_ok) fallos++; } while (0)

/* API amable de ejemplo del motor: mover una entidad */
typedef struct { float x, y; } Ent;
static Ent g_ent;
static int api_mover(lua_State *L) {
    double dx = luaL_checknumber(L, 1);
    double dy = luaL_checknumber(L, 2);
    g_ent.x += (float)dx; g_ent.y += (float)dy;
    return 0;
}
static int api_pos(lua_State *L) {
    lua_pushnumber(L, g_ent.x); lua_pushnumber(L, g_ent.y);
    return 2;
}
static const luaL_Reg motor_api[] = {
    { "mover", api_mover },
    { "pos",   api_pos },
    { NULL, NULL }
};

int main(void) {
    printf("== demo LuaJIT — base de scripting de gscript (headless) ==\n");
    lua_State *L = luaL_newstate();

    /* 1. script con retorno numérico */
    if (luaL_dostring(L, "return 6 * 7") == 0) {
        CHECK(lua_tonumber(L, -1) == 42, "1. script con retorno: 6*7 = 42");
    } else CHECK(0, "1. script con retorno");
    lua_pop(L, 1);

    /* 2. API del motor expuesta a Lua */
    g_ent.x = 10; g_ent.y = 20;
    lua_newtable(L);
    luaL_setfuncs(L, motor_api, 0);
    lua_setglobal(L, "motor");
    const char *script =
        "local px, py = motor.pos()\n"
        "motor.mover(5, -2)\n"
        "return px + py";   /* 30 al inicio */
    if (luaL_dostring(L, script) == 0) {
        CHECK(lua_tonumber(L, -1) == 30 && g_ent.x == 15 && g_ent.y == 18, "2. Lua llama a la API del motor (pos 10,20 -> 15,18)");
    } else CHECK(0, "2. API del motor expuesta");
    lua_pop(L, 1);

    /* 3. rendimiento JIT */
    const char *bench =
        "local s = 0\n"
        "for i = 1, 10000000 do s = s + i * 2 end\n"
        "return s";
    clock_t t0 = clock();
    int ok3 = (luaL_dostring(L, bench) == 0);
    double r3 = ok3 ? lua_tonumber(L, -1) : -1;
    double dt3 = (double)(clock() - t0) / CLOCKS_PER_SEC;
    printf("  (JIT: 10M iteraciones en %.3f s)\n", dt3);
    CHECK(ok3 && r3 == 100000010000000.0 && dt3 < 1.0, "3. rendimiento JIT: 10M iteraciones < 1 s");
    lua_pop(L, 1);

    /* 4. determinismo: mismo script dos veces */
    const char *det = "local t = {}\n"
        "for i = 1, 1000 do t[i] = (i * 2654435761) % 1000 end\n"
        "local s = 0\n"
        "for i = 1, 1000 do s = s + t[i] end\n"
        "return s";
    double d1 = -1, d2 = -2;
    if (luaL_dostring(L, det) == 0) d1 = lua_tonumber(L, -1);
    lua_pop(L, 1);
    if (luaL_dostring(L, det) == 0) d2 = lua_tonumber(L, -1);
    lua_pop(L, 1);
    CHECK(d1 == d2 && d1 >= 0, "4. determinismo: hash de tabla idéntico en 2 corridas");

    /* 5. sandbox: sin librería estándar no hay IO */
    lua_State *S = luaL_newstate();   /* sin luaL_openlibs */
    int sin_io = (luaL_dostring(S, "return io ~= nil or os ~= nil") == LUA_ERRRUN ||
                  (luaL_dostring(S, "return io") == 0 && lua_isnil(S, -1)));
    CHECK(sin_io, "5. sandbox: estado sin openlibs no expone io/os");
    lua_close(S);

    /* 6. error de script controlado */
    int rc = luaL_dostring(L, "error('boom')");
    CHECK(rc != 0 && lua_tostring(L, -1) != NULL, "6. error de script capturado con mensaje");
    lua_pop(L, 1);
    int sigue = (luaL_dostring(L, "return 1+1") == 0) && lua_tonumber(L, -1) == 2;
    CHECK(sigue, "6b. estado sigue usable tras el error");
    lua_pop(L, 1);

    lua_close(L);
    printf("== resultados: %d fallos ==\n", fallos);
    return fallos ? 1 : 0;
}
