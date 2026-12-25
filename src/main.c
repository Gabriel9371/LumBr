#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/config_path.h"
#include "scripting/lua_runtime.h"

#define USAGE                       \
    "uso: lumbr [script.lua]\n"     \
    "     lumbr --version\n"        \
    "     lumbr --help\n"

static int print_version(void)
{
    puts("LumBr " LUMBR_VERSION);
    return EXIT_SUCCESS;
}

static int print_help(void)
{
    fputs(USAGE
          "\n"
          "Sem argumentos, carrega a configuração padrão:\n"
          "  $XDG_CONFIG_HOME/lumbr/init.lua ou ~/.config/lumbr/init.lua\n"
          "\n"
          "  script.lua  executa o script informado\n"
          "  --version   mostra a versão e sai\n"
          "  --help      mostra esta ajuda e sai\n",
          stdout);
    return EXIT_SUCCESS;
}

static int usage_error(const char *reason, const char *argument)
{
    fprintf(stderr, "lumbr: %s: %s\n" USAGE, reason, argument);
    return EXIT_FAILURE;
}

static int run_script(const char *path)
{
    lua_State *L = lua_runtime_create();
    if (L == NULL) {
        return EXIT_FAILURE;
    }

    bool ok = lua_runtime_run_file(L, path);
    lua_runtime_destroy(L);

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

static int run_default_config(void)
{
    char *path = config_path_default();
    if (path == NULL) {
        return EXIT_FAILURE;
    }

    int exit_code = run_script(path);
    free(path);

    return exit_code;
}

int main(int argc, char **argv)
{
    if (argc > 2) {
        return usage_error("argumento inesperado", argv[2]);
    }

    if (argc < 2) {
        return run_default_config();
    }

    const char *argument = argv[1];

    if (strcmp(argument, "--version") == 0) {
        return print_version();
    }

    if (strcmp(argument, "--help") == 0) {
        return print_help();
    }

    if (argument[0] == '-') {
        return usage_error("opção desconhecida", argument);
    }

    return run_script(argument);
}
