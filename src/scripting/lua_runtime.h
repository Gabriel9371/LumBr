#ifndef LUMBR_SCRIPTING_LUA_RUNTIME_H
#define LUMBR_SCRIPTING_LUA_RUNTIME_H

#include <stdbool.h>

/* Declarado aqui para que quem usa o runtime não precise incluir lua.h. */
typedef struct lua_State lua_State;

/*
 * Cria a VM com as bibliotecas padrão e o módulo "lumbr" disponíveis.
 *
 * Quem chama é dono da VM e deve liberá-la com lua_runtime_destroy(). Em caso
 * de falha, descreve o erro em stderr, libera o que foi alocado e retorna NULL.
 */
lua_State *lua_runtime_create(void);

/*
 * Carrega e executa um script. Em caso de falha, descreve o erro em stderr e
 * retorna false; a VM continua válida e ainda precisa ser destruída.
 */
bool lua_runtime_run_file(lua_State *L, const char *path);

/* Encerra a VM e libera toda a memória dela. Aceita NULL. */
void lua_runtime_destroy(lua_State *L);

#endif
