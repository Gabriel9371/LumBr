#include <stdio.h>
#include <stdlib.h>

#include "core/config_path.h"
#include "scripting/lua_runtime.h"

static bool run(const char *script_path)
{
    lua_State *L = lua_runtime_create();
    if (L == NULL) {
        return false;
    }

    bool ok = lua_runtime_run_file(L, script_path);
    lua_runtime_destroy(L);

    return ok;
}

int main(int argc, char **argv)
{
    if (argc > 2) {
        fprintf(stderr, "uso: lumbr [script.lua]\n");
        return EXIT_FAILURE;
    }

    if (argc == 2) {
        return run(argv[1]) ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    char *config_path = config_path_default();
    if (config_path == NULL) {
        return EXIT_FAILURE;
    }

    bool ok = run(config_path);
    free(config_path);

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
