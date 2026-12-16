/* gscript — capa fina de scripting Lua sobre LuaJIT 2.1 (P-04, S3).
 *
 * Un estado = un sandbox: SOLO librerías seguras (base, string, table,
 * math); io/os/package/jit/debug NO existen; dofile/loadfile/require/load
 * son nil (el script no carga código por su cuenta); math.random nil (el
 * RNG lo inyecta el motor, determinismo). print se redirige al host.
 * Toda ejecución va con pcall + traceback: el error se captura con
 * mensaje y el estado queda RECUPERABLE.
 */
#ifndef GSCRIPT_H
#define GSCRIPT_H

#include <stddef.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#define GSCRIPT_VERSION "gscript v0.1.0"

typedef struct GSCR GSCR;

/* Hook de print del script (línea ya formateada, sin \n final). */
typedef void (*GSCR_PrintFn)(const char* line, void* user);

/* Crea el estado sandbox. NULL print_fn = print descartado. */
GSCR* GSCR_New(GSCR_PrintFn print_fn, void* user);
void  GSCR_Free(GSCR* s);

/* Registra una función C GLOBAL (nombre simple, p.ej. "motor.mover" no:
 * para tablas usa GSCR_Table). 0 = OK. */
int GSCR_RegisterFn(GSCR* s, const char* name, lua_CFunction fn);

/* Crea una tabla global con funciones C (patrón luaL_Reg, NULL-terminal). */
int GSCR_Table(GSCR* s, const char* name, const luaL_Reg* fns);

/* Ejecuta un chunk (string o fichero). 0 = OK; -1 = error de sintaxis o
 * de ejecución: err lleva mensaje + traceback; el estado queda usable. */
int GSCR_DoString(GSCR* s, const char* chunk, char* err, size_t err_cap);
int GSCR_DoFile(GSCR* s, const char* path, char* err, size_t err_cap);

/* Llama la función global fn(args...). Los resultados double van a rets
 * (hasta ret_cap; *ret_n = cuántos hubo). 0 = OK, -1 = error de
 * ejecución (err con traceback), -2 = fn no existe o no es función. */
int GSCR_Call(GSCR* s, const char* fn, const double* args, int nargs,
              double* rets, int ret_cap, int* ret_n,
              char* err, size_t err_cap);

/* Lee un global numérico: 0 = OK, -1 = ausente o no numérico. */
int GSCR_GetNumber(GSCR* s, const char* name, double* out);

/* Escape hatch documentado: el host puede usar la API de Lua directamente
 * (respetando el sandbox: nada de abrir io/os). */
lua_State* GSCR_Lua(GSCR* s);

#endif
