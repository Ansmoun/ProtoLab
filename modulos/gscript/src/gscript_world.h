/* gscript_world.h — binding gworld×gscript (header-only, patrón
 * gmotor_time.h: la composición de dos módulos vive en el módulo
 * consumidor, con dependencias declaradas a gscript.h y gworld.h).
 *
 * Expone el mundo ECS a Lua como tabla `gw` (sandbox respetado: nada
 * de io/os). Slot de componente OPCIONAL: el host registra en gworld
 * el tipo con slotSize = sizeof(GSCRW_Slot) y le pasa el typeId a
 * GSCRW_Open; si no registra slot, solo las funciones sin datos están
 * disponibles (spawn/destroy/alive/count/each).
 *
 * API Lua (todas deterministas, sin rand/reloj):
 *   gw.spawn()            -> e (0 si mundo lleno)
 *   gw.destroy(e)         -> true/false
 *   gw.alive(e)           -> true/false
 *   gw.count()            -> nº de entidades con slot script
 *   gw.each()             -> iterador de handles con slot script
 *   gw.get(e)             -> x,y,vx,vy,hp,flags  (requiere slot)
 *   gw.set(e,x,y,vx,vy,hp,flags)             (requiere slot)
 */
#ifndef GSCRIPT_WORLD_H
#define GSCRIPT_WORLD_H

#include "gscript.h"
#include "gworld.h"

#define GSCRW_VERSION "gscript_world v0.2.0"

typedef struct {
    int32_t x, y;        /* posición                        */
    int32_t vx, vy;      /* velocidad fijada por el script  */
    int32_t hp;
    int32_t flags;
} GSCRW_Slot;

static int gscrw_type_id = -1;   /* typeId del slot; <0 = sin datos */

static int gscrw_spawn(lua_State* L)
{
    GWEntity e = GW_Spawn();
    if (e == 0) return luaL_error(L, "mundo lleno");
    if (gscrw_type_id >= 0) {
        GSCRW_Slot cero = { 0, 0, 0, 0, 0, 0 };
        if (GW_Attach(e, gscrw_type_id, &cero) != GW_OK) {
            GW_Destroy(e);
            return luaL_error(L, "sin slot para el componente script");
        }
    }
    lua_pushinteger(L, (lua_Integer)e);
    return 1;
}

static int gscrw_destroy(lua_State* L)
{
    GWEntity e = (GWEntity)luaL_checkinteger(L, 1);
    lua_pushboolean(L, GW_Destroy(e) == GW_OK);
    return 1;
}

static int gscrw_alive(lua_State* L)
{
    GWEntity e = (GWEntity)luaL_checkinteger(L, 1);
    lua_pushboolean(L, GW_Alive(e) == 1);
    return 1;
}

static int gscrw_count(lua_State* L)
{
    if (gscrw_type_id < 0) { lua_pushinteger(L, 0); return 1; }
    int n = 0;
    for (GWEntity e = GW_QueryFirst(gscrw_type_id); e;
         e = GW_QueryNext(gscrw_type_id, e)) n++;
    lua_pushinteger(L, n);
    return 1;
}

/* iterador con upvalue = handle actual (0 = fin) */
static int gscrw_each_step(lua_State* L)
{
    GWEntity e = (GWEntity)lua_tointeger(L, lua_upvalueindex(1));
    if (e == 0) return 0;                       /* fin */
    GWEntity next = GW_QueryNext(gscrw_type_id, e);
    lua_pushinteger(L, (lua_Integer)next);
    lua_replace(L, lua_upvalueindex(1));
    lua_pushinteger(L, (lua_Integer)e);
    return 1;
}

static int gscrw_each(lua_State* L)
{
    if (gscrw_type_id < 0) return luaL_error(L, "sin slot script");
    GWEntity first = GW_QueryFirst(gscrw_type_id);
    lua_pushinteger(L, (lua_Integer)first);
    lua_pushcclosure(L, gscrw_each_step, 1);
    return 1;
}

static int gscrw_get(lua_State* L)
{
    if (gscrw_type_id < 0) return luaL_error(L, "sin slot script");
    GWEntity e = (GWEntity)luaL_checkinteger(L, 1);
    GSCRW_Slot* s = (GSCRW_Slot*)GW_Get(e, gscrw_type_id);
    if (!s) return luaL_error(L, "entidad muerta o sin slot");
    lua_pushinteger(L, s->x);
    lua_pushinteger(L, s->y);
    lua_pushinteger(L, s->vx);
    lua_pushinteger(L, s->vy);
    lua_pushinteger(L, s->hp);
    lua_pushinteger(L, s->flags);
    return 6;
}

static int gscrw_set(lua_State* L)
{
    if (gscrw_type_id < 0) return luaL_error(L, "sin slot script");
    GWEntity e = (GWEntity)luaL_checkinteger(L, 1);
    GSCRW_Slot* s = (GSCRW_Slot*)GW_Get(e, gscrw_type_id);
    if (!s) return luaL_error(L, "entidad muerta o sin slot");
    s->x     = (int32_t)luaL_checkinteger(L, 2);
    s->y     = (int32_t)luaL_checkinteger(L, 3);
    s->vx    = (int32_t)luaL_checkinteger(L, 4);
    s->vy    = (int32_t)luaL_checkinteger(L, 5);
    s->hp    = (int32_t)luaL_checkinteger(L, 6);
    s->flags = (int32_t)luaL_checkinteger(L, 7);
    return 0;
}

static const luaL_Reg GSCRW_API[] = {
    { "spawn",   gscrw_spawn },
    { "destroy", gscrw_destroy },
    { "alive",   gscrw_alive },
    { "count",   gscrw_count },
    { "each",    gscrw_each },
    { "get",     gscrw_get },
    { "set",     gscrw_set },
    { NULL, NULL }
};

/* Registra la tabla `gw` en el estado sandbox. type_id <0 = sin slot
 * de datos (solo spawn/destroy/alive/count/each). 0 = OK. */
static int GSCRW_Open(GSCR* s, int type_id)
{
    gscrw_type_id = type_id;
    return GSCR_Table(s, "gw", GSCRW_API);
}

/* Registra el tipo de componente script en gworld y abre el binding.
 * cfg opcional (NULL = defaults de gworld). Devuelve el typeId o <0. */
static int GSCRW_RegisterAndOpen(GSCR* s, const GWConfig* cfg)
{
    GWCompType t = { sizeof(GSCRW_Slot), 0, "script" };
    if (!GW_Stats()) {                  /* mundo no iniciado: inícialo */
        GWConfig def = { 0, 0 };
        if (GW_Init(cfg ? cfg : &def) != GW_OK) return -1;
    }
    int type_id = GW_RegisterType(&t);
    if (type_id < 0) return type_id;
    if (GSCRW_Open(s, type_id) != 0) return -2;
    return type_id;
}

#endif /* GSCRIPT_WORLD_H */
