#ifndef LUMBR_SCRIPTING_LUA_API_H
#define LUMBR_SCRIPTING_LUA_API_H

#include <lua.h>

/* Abre o módulo "lumbr": deixa na pilha a tabela com a API pública. */
int lua_api_open(lua_State *L);

#endif
