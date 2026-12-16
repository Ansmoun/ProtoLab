/* gscript_core.c — implementación de la capa fina (ver docs del módulo). */
#include "gscript.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct GSCR {
    lua_State* L;
    GSCR_PrintFn print_fn;
    void* user;
};

static void err_copy(char* err, size_t cap, const char* msg)
{
    if (!err || cap == 0) return;
    snprintf(err, cap, "%s", msg ? msg : "(error sin mensaje)");
}

/* traceback como handler de pcall: luaL_traceback vive en lauxlib y usa
 * la interfaz de debug del núcleo — funciona SIN abrir la librería debug. */
static int traceback(lua_State* L)
{
    if (!lua_isstring(L, 1)) return 1;   /* mensaje no-string: pasa tal cual */
    const char* msg = lua_tostring(L, 1);
    luaL_traceback(L, L, msg, 0);
    return 1;
}

static int l_print(lua_State* L)
{
    GSCR* s = (GSCR*)lua_touserdata(L, lua_upvalueindex(1));
    if (!s || !s->print_fn) return 0;
    int n = lua_gettop(L);
    char line[512];
    size_t used = 0;
    line[0] = '\0';
    for (int i = 1; i <= n && used < sizeof line - 1; i++) {
        size_t len = 0;
        const char* p = lua_tolstring(L, i, &len);
        if (!p) p = lua_typename(L, lua_type(L, i));
        len = strlen(p);
        if (used + len + 2 >= sizeof line) break;
        if (i > 1) line[used++] = '\t';
        memcpy(line + used, p, len);
        used += len;
        line[used] = '\0';
    }
    s->print_fn(line, s->user);
    return 0;
}

/* Abre una librería estilo requiref (LuaJIT 2.1 la trae, pero esto es
 * explícito y no depende de LUAJIT_ENABLE_LUA52COMPAT). */
static void open_lib(lua_State* L, lua_CFunction libfn)
{
    lua_pushcfunction(L, libfn);
    lua_pushstring(L, "");
    lua_call(L, 1, 0);
}

static void nil_global(lua_State* L, const char* name)
{
    lua_pushnil(L);
    lua_setglobal(L, name);
}

static void nil_field(lua_State* L, const char* table, const char* field)
{
    lua_getglobal(L, table);
    if (lua_istable(L, -1)) {
        lua_pushnil(L);
        lua_setfield(L, -2, field);
    }
    lua_pop(L, 1);
}

GSCR* GSCR_New(GSCR_PrintFn print_fn, void* user)
{
    GSCR* s = (GSCR*)calloc(1, sizeof *s);
    if (!s) return NULL;
    s->L = luaL_newstate();
    if (!s->L) { free(s); return NULL; }
    s->print_fn = print_fn;
    s->user = user;

    open_lib(s->L, luaopen_base);
    open_lib(s->L, luaopen_string);
    open_lib(s->L, luaopen_table);
    open_lib(s->L, luaopen_math);

    /* sandbox: sin IO, sin procesos, sin cargadores de código */
    nil_global(s->L, "io");
    nil_global(s->L, "os");
    nil_global(s->L, "package");
    nil_global(s->L, "jit");
    nil_global(s->L, "debug");
    nil_field(s->L, "_G", "dofile");
    nil_field(s->L, "_G", "loadfile");
    nil_field(s->L, "_G", "require");
    nil_field(s->L, "_G", "load");
    nil_field(s->L, "math", "random");
    nil_field(s->L, "math", "randomseed");

    /* print propio con hook al host (upvalue = GSCR*) */
    lua_pushlightuserdata(s->L, s);
    lua_pushcclosure(s->L, l_print, 1);
    lua_setglobal(s->L, "print");

    return s;
}

void GSCR_Free(GSCR* s)
{
    if (!s) return;
    if (s->L) lua_close(s->L);
    free(s);
}

int GSCR_RegisterFn(GSCR* s, const char* name, lua_CFunction fn)
{
    if (!s || !name || !fn) return -1;
    lua_pushcfunction(s->L, fn);
    lua_setglobal(s->L, name);
    return 0;
}

int GSCR_Table(GSCR* s, const char* name, const luaL_Reg* fns)
{
    if (!s || !name || !fns) return -1;
    lua_newtable(s->L);
    luaL_setfuncs(s->L, fns, 0);
    lua_setglobal(s->L, name);
    return 0;
}

static int dochunk(GSCR* s, const char* what, int (*loader)(lua_State*,
                   const char*), const char* src,
                   char* err, size_t err_cap)
{
    if (!s || !src) { err_copy(err, err_cap, "argumento nulo"); return -1; }
    lua_settop(s->L, 0);
    lua_pushcfunction(s->L, traceback);          /* [1] handler */
    if (loader(s->L, src) != 0) {                /* error de sintaxis */
        err_copy(err, err_cap, lua_tostring(s->L, -1));
        lua_settop(s->L, 0);
        return -1;
    }
    if (lua_pcall(s->L, 0, 0, 1) != 0) {         /* error de ejecución */
        err_copy(err, err_cap, lua_tostring(s->L, -1));
        lua_settop(s->L, 0);
        return -1;
    }
    (void)what;
    lua_settop(s->L, 0);
    return 0;
}

int GSCR_DoString(GSCR* s, const char* chunk, char* err, size_t err_cap)
{
    return dochunk(s, "string", luaL_loadstring, chunk, err, err_cap);
}

int GSCR_DoFile(GSCR* s, const char* path, char* err, size_t err_cap)
{
    return dochunk(s, "file", luaL_loadfile, path, err, err_cap);
}

int GSCR_Call(GSCR* s, const char* fn, const double* args, int nargs,
              double* rets, int ret_cap, int* ret_n,
              char* err, size_t err_cap)
{
    if (ret_n) *ret_n = 0;
    if (!s || !fn) { err_copy(err, err_cap, "argumento nulo"); return -1; }
    if (nargs > 0 && !args) { err_copy(err, err_cap, "args nulo"); return -1; }
    lua_settop(s->L, 0);
    lua_pushcfunction(s->L, traceback);          /* [1] handler */
    lua_getglobal(s->L, fn);                     /* [2] función */
    if (!lua_isfunction(s->L, -1)) {
        err_copy(err, err_cap, "no existe la función global");
        lua_settop(s->L, 0);
        return -2;
    }
    for (int i = 0; i < nargs; i++) lua_pushnumber(s->L, args[i]);
    if (lua_pcall(s->L, nargs, LUA_MULTRET, 1) != 0) {
        err_copy(err, err_cap, lua_tostring(s->L, -1));
        lua_settop(s->L, 0);
        return -1;
    }
    int nret = lua_gettop(s->L) - 1;             /* menos el handler [1] */
    for (int i = 0; i < nret && i < ret_cap; i++)
        rets[i] = lua_tonumber(s->L, 2 + i);
    if (ret_n) *ret_n = nret;
    lua_settop(s->L, 0);
    return 0;
}

int GSCR_GetNumber(GSCR* s, const char* name, double* out)
{
    if (!s || !name || !out) return -1;
    lua_getglobal(s->L, name);
    if (!lua_isnumber(s->L, -1)) { lua_pop(s->L, 1); return -1; }
    *out = lua_tonumber(s->L, -1);
    lua_pop(s->L, 1);
    return 0;
}

lua_State* GSCR_Lua(GSCR* s) { return s ? s->L : NULL; }
