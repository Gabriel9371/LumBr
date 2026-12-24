#include <stdio.h>
#include <stdlib.h>

#include "scripting/lua_runtime.h"

#define DEFAULT_SCRIPT "init.lua"

int main(int argc, char **argv)
{
    if (argc > 2) {
        fprintf(stderr, "uso: lumbr [script.lua]\n");
        return EXIT_FAILURE;
    }

    const char *script_path = argc == 2 ? argv[1] : DEFAULT_SCRIPT;

    lua_State *L = lua_runtime_create();
    if (L == NULL) {
        return EXIT_FAILURE;
    }

    bool ok = lua_runtime_run_file(L, script_path);
    lua_runtime_destroy(L);

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
