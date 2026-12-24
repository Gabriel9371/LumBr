#include "scripting/lua_runtime.h"

#include <stdio.h>

#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>

#include "scripting/lua_api.h"

#if LUA_VERSION_NUM != 504
#error "O LumBr exige Lua 5.4"
#endif

/*
 * Quase toda a API C do Lua pode lançar um erro (por falta de memória, por
 * exemplo). Fora de uma chamada protegida, isso aborta o processo. Por isso, o
 * trabalho fica em funções executadas com lua_pcall: setup_state e run_script.
 */

static void report_error(lua_State *L, const char *context)
{
    /* Só lê strings: converter outro tipo poderia lançar um novo erro. */
    const char *message = lua_type(L, -1) == LUA_TSTRING
                              ? lua_tostring(L, -1)
                              : "objeto de erro sem mensagem";

    fprintf(stderr, "lumbr: %s: %s\n", context, message);
    lua_pop(L, 1);
}

static int setup_state(lua_State *L)
{
    luaL_openlibs(L);

    /* Registra em package.loaded, sem criar uma variável global. */
    luaL_requiref(L, "lumbr", lua_api_open, 0);
    lua_pop(L, 1);

    return 0;
}

/* Roda antes de a pilha ser desfeita, para o traceback mostrar onde quebrou. */
static int add_traceback(lua_State *L)
{
    const char *message = lua_tostring(L, 1);

    if (message == NULL) {
        if (luaL_callmeta(L, 1, "__tostring") &&
            lua_type(L, -1) == LUA_TSTRING) {
            message = lua_tostring(L, -1);
        } else {
            message = lua_pushfstring(L, "(objeto de erro do tipo %s)",
                                      luaL_typename(L, 1));
        }
    }

    luaL_traceback(L, L, message, 1);
    return 1;
}

static const char *describe_status(int status)
{
    switch (status) {
    case LUA_ERRFILE:
        return "não foi possível ler o script";
    case LUA_ERRSYNTAX:
        return "erro de sintaxe";
    case LUA_ERRRUN:
        return "erro de execução";
    case LUA_ERRMEM:
        return "memória insuficiente";
    case LUA_ERRERR:
        return "erro ao tratar outro erro";
    default:
        return "erro desconhecido";
    }
}

/* Recebe o caminho como light userdata. Em caso de falha, lança a mensagem. */
static int run_script(lua_State *L)
{
    const char *path = lua_touserdata(L, 1);

    lua_pushcfunction(L, add_traceback);
    int handler = lua_gettop(L);

    /* "t": só código-fonte. Bytecode malformado pode derrubar a VM. */
    int status = luaL_loadfilex(L, path, "t");
    if (status == LUA_OK) {
        status = lua_pcall(L, 0, 0, handler);
    }

    if (status != LUA_OK) {
        const char *message = luaL_tolstring(L, -1, NULL);
        lua_pushfstring(L, "%s: %s", describe_status(status), message);
        return lua_error(L);
    }

    return 0;
}

lua_State *lua_runtime_create(void)
{
    lua_State *L = luaL_newstate();
    if (L == NULL) {
        fprintf(stderr,
                "lumbr: falha ao criar a VM Lua: memória insuficiente\n");
        return NULL;
    }

    lua_pushcfunction(L, setup_state);
    if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
        report_error(L, "falha ao inicializar a VM Lua");
        lua_close(L);
        return NULL;
    }

    return L;
}

bool lua_runtime_run_file(lua_State *L, const char *path)
{
    lua_pushcfunction(L, run_script);
    lua_pushlightuserdata(L, (void *)path);

    if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
        report_error(L, path);
        return false;
    }

    return true;
}

void lua_runtime_destroy(lua_State *L)
{
    if (L != NULL) {
        lua_close(L);
    }
}
