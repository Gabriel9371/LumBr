#ifndef LUMBR_PLATFORM_X11_BACKEND_H
#define LUMBR_PLATFORM_X11_BACKEND_H

#include <stdint.h>

/* Uma conexão com o servidor X11 e a janela criada nela. */
typedef struct X11Backend X11Backend;

typedef enum {
    X11_EVENT_HANDLED, /* evento tratado; continue esperando */
    X11_EVENT_CLOSE,   /* a janela foi fechada, ou o fechamento foi pedido */
    X11_EVENT_ERROR    /* falha já descrita em stderr; pare de esperar */
} X11EventResult;

/*
 * Conecta ao servidor indicado por DISPLAY e exibe uma janela na tela padrão.
 * O título deve estar em UTF-8 e não pode ser vazio; largura e altura devem ser
 * maiores que zero. Entradas inválidas são recusadas antes de conectar.
 *
 * Quem chama é dono do backend e deve liberá-lo com x11_backend_destroy(). Em
 * caso de falha, descreve o erro em stderr, libera o que foi alocado e retorna
 * NULL.
 */
X11Backend *x11_backend_create(const char *title, uint16_t width,
                               uint16_t height);

/* Bloqueia até chegar um evento e o processa. */
X11EventResult x11_backend_wait_event(X11Backend *backend);

/* Destrói a janela, desconecta do servidor e libera a memória. Aceita NULL. */
void x11_backend_destroy(X11Backend *backend);

#endif
