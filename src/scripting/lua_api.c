#include "scripting/lua_api.h"

#include <lauxlib.h>

/* lumbr.version() -> string */
static int api_version(lua_State *L)
{
    lua_pushliteral(L, LUMBR_VERSION);
    return 1;
}

static const luaL_Reg api_functions[] = {
    {"version", api_version},
    {NULL, NULL},
};

int lua_api_open(lua_State *L)
{
    luaL_newlib(L, api_functions);
    return 1;
}
