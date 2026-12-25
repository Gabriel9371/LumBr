/* Cria o backend X11 com a entrada inválida do caso indicado em argv[1]. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform/x11/x11_backend.h"

static const struct {
    const char *name;
    const char *title;
    uint16_t width;
    uint16_t height;
} cases[] = {
    {"null_title", NULL, 800, 500},
    {"empty_title", "", 800, 500},
    {"truncated_utf8", "teste\xc3", 800, 500},
    {"overlong_utf8", "\xc0\xaf", 800, 500},
    {"surrogate_utf8", "\xed\xa0\x80", 800, 500},
    {"zero_width", "teste", 0, 500},
    {"zero_height", "teste", 800, 0},
};

int main(int argc, char **argv)
{
    for (size_t i = 0; argc == 2 && i < sizeof(cases) / sizeof(cases[0]); i++) {
        if (strcmp(argv[1], cases[i].name) == 0) {
            X11Backend *backend = x11_backend_create(
                cases[i].title, cases[i].width, cases[i].height);
            int exit_code = backend != NULL ? EXIT_SUCCESS : EXIT_FAILURE;

            x11_backend_destroy(backend);
            return exit_code;
        }
    }

    fprintf(stderr, "uso: x11-input-test <caso>\n");
    return EXIT_FAILURE;
}
