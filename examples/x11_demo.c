/* Demonstra o backend X11: exibe uma janela até que ela seja fechada. */

#include <stdlib.h>

#include "platform/x11/x11_backend.h"

int main(void)
{
    X11Backend *backend = x11_backend_create("LumBr — X11 Backend", 800, 500);
    if (backend == NULL) {
        return EXIT_FAILURE;
    }

    X11EventResult result;
    do {
        result = x11_backend_wait_event(backend);
    } while (result == X11_EVENT_HANDLED);

    x11_backend_destroy(backend);

    return result == X11_EVENT_CLOSE ? EXIT_SUCCESS : EXIT_FAILURE;
}
