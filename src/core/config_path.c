#include "core/config_path.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool is_absolute(const char *path)
{
    return path != NULL && path[0] == '/';
}

/* Retorna base + suffix em memória nova, ou NULL se faltar memória. */
static char *concat(const char *base, const char *suffix)
{
    size_t base_length = strlen(base);
    size_t suffix_size = strlen(suffix) + 1; /* inclui o '\0' */

    if (base_length > SIZE_MAX - suffix_size) {
        return NULL;
    }

    char *result = malloc(base_length + suffix_size);
    if (result == NULL) {
        return NULL;
    }

    memcpy(result, base, base_length);
    memcpy(result + base_length, suffix, suffix_size);
    return result;
}

char *config_path_default(void)
{
    const char *xdg_config_home = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    char *path;

    /* A especificação manda ignorar XDG_CONFIG_HOME vazio ou relativo. */
    if (is_absolute(xdg_config_home)) {
        path = concat(xdg_config_home, "/lumbr/init.lua");
    } else if (is_absolute(home)) {
        path = concat(home, "/.config/lumbr/init.lua");
    } else {
        fprintf(stderr,
                "lumbr: não foi possível localizar a configuração: "
                "defina XDG_CONFIG_HOME ou HOME com um caminho absoluto\n");
        return NULL;
    }

    if (path == NULL) {
        fprintf(stderr, "lumbr: não foi possível montar o caminho da "
                        "configuração: memória insuficiente\n");
    }

    return path;
}
