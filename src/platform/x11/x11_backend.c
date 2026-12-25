#include "platform/x11/x11_backend.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <xcb/xcb.h>

/* O bit mais alto do tipo só indica que o evento veio de outro cliente. */
#define EVENT_TYPE_MASK 0x7f

/* Instância e classe, cada uma com seu '\0'; o último é o do próprio literal. */
static const char WM_CLASS_VALUE[] = "lumbr-x11-demo\0LumBr";

struct X11Backend {
    xcb_connection_t *connection;
    xcb_window_t window; /* XCB_WINDOW_NONE se não houver janela */
    xcb_atom_t wm_protocols;
    xcb_atom_t wm_delete_window;
};

static const char *describe_connection_error(int error)
{
    switch (error) {
    case XCB_CONN_ERROR:
        return "falha de comunicação com o servidor";
    case XCB_CONN_CLOSED_EXT_NOTSUPPORTED:
        return "extensão não suportada";
    case XCB_CONN_CLOSED_MEM_INSUFFICIENT:
        return "memória insuficiente";
    case XCB_CONN_CLOSED_REQ_LEN_EXCEED:
        return "requisição grande demais";
    case XCB_CONN_CLOSED_PARSE_ERR:
        return "DISPLAY inválido";
    case XCB_CONN_CLOSED_INVALID_SCREEN:
        return "a tela indicada em DISPLAY não existe";
    default:
        return "erro desconhecido";
    }
}

/*
 * Descreve em stderr por que uma operação falhou e libera error. Sem um erro
 * do protocolo (NULL), a causa é a própria conexão.
 */
static void report_failure(X11Backend *backend, const char *action,
                           xcb_generic_error_t *error)
{
    if (error != NULL) {
        fprintf(stderr,
                "lumbr: X11: não foi possível %s: erro %u do protocolo "
                "(requisição %u, recurso 0x%x)\n",
                action, (unsigned)error->error_code,
                (unsigned)error->major_code, (unsigned)error->resource_id);
        free(error);
        return;
    }

    int connection_error = xcb_connection_has_error(backend->connection);
    fprintf(stderr, "lumbr: X11: não foi possível %s: %s\n", action,
            describe_connection_error(connection_error));
}

/* Espera o servidor confirmar uma requisição feita com uma função _checked. */
static bool check_request(X11Backend *backend, xcb_void_cookie_t cookie,
                          const char *action)
{
    xcb_generic_error_t *error = xcb_request_check(backend->connection, cookie);

    /* Se a conexão cair, xcb_request_check também retorna NULL. */
    if (error != NULL || xcb_connection_has_error(backend->connection)) {
        report_failure(backend, action, error);
        return false;
    }

    return true;
}

static bool intern_atom(X11Backend *backend, const char *name, xcb_atom_t *atom)
{
    xcb_intern_atom_cookie_t cookie = xcb_intern_atom(
        backend->connection, 0, (uint16_t)strlen(name), name);

    xcb_generic_error_t *error = NULL;
    xcb_intern_atom_reply_t *reply =
        xcb_intern_atom_reply(backend->connection, cookie, &error);
    if (reply == NULL) {
        report_failure(backend, "obter um átomo", error);
        return false;
    }

    *atom = reply->atom;
    free(reply);
    return true;
}

static bool connect_to_server(X11Backend *backend, xcb_screen_t **screen)
{
    int screen_number = 0;

    /* Nunca retorna NULL: mesmo com erro, a conexão precisa ser liberada. */
    backend->connection = xcb_connect(NULL, &screen_number);
    if (xcb_connection_has_error(backend->connection)) {
        report_failure(backend, "conectar ao servidor", NULL);
        return false;
    }

    xcb_screen_iterator_t screens =
        xcb_setup_roots_iterator(xcb_get_setup(backend->connection));
    while (screens.rem > 0 && screen_number > 0) {
        xcb_screen_next(&screens);
        screen_number--;
    }

    if (screens.rem == 0) {
        fprintf(stderr, "lumbr: X11: a tela padrão não foi encontrada\n");
        return false;
    }

    *screen = screens.data;
    return true;
}

static bool create_window(X11Backend *backend, const xcb_screen_t *screen,
                          uint16_t width, uint16_t height)
{
    xcb_connection_t *connection = backend->connection;

    xcb_window_t window = xcb_generate_id(connection);
    if (window == (xcb_window_t)-1) {
        report_failure(backend, "gerar o identificador da janela", NULL);
        return false;
    }

    /* STRUCTURE_NOTIFY avisa se a janela for destruída por outro cliente. */
    const uint32_t values[] = {
        screen->black_pixel,
        XCB_EVENT_MASK_STRUCTURE_NOTIFY,
    };
    xcb_void_cookie_t cookie = xcb_create_window_checked(
        connection, XCB_COPY_FROM_PARENT, window, screen->root, 0, 0, width,
        height, 0, XCB_WINDOW_CLASS_INPUT_OUTPUT, screen->root_visual,
        XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK, values);
    if (!check_request(backend, cookie, "criar a janela")) {
        return false;
    }

    backend->window = window;
    return true;
}

static bool set_text_property(X11Backend *backend, xcb_atom_t property,
                              xcb_atom_t type, const char *text,
                              uint32_t length, const char *action)
{
    xcb_void_cookie_t cookie = xcb_change_property_checked(
        backend->connection, XCB_PROP_MODE_REPLACE, backend->window, property,
        type, 8, length, text);
    return check_request(backend, cookie, action);
}

/*
 * Converte UTF-8 para Latin-1, a codificação do tipo STRING. O que não pode ser
 * representado vira '?'. O resultado nunca é maior que o texto original, então
 * output precisa ter pelo menos strlen(text) bytes; não recebe '\0'.
 */
static uint32_t utf8_to_latin1(const char *text, char *output)
{
    const unsigned char *input = (const unsigned char *)text;
    uint32_t length = 0;

    while (*input != '\0') {
        unsigned int character = *input++;

        if ((character == 0xc2 || character == 0xc3) &&
            (*input & 0xc0) == 0x80) {
            /* Sequências de dois bytes que cobrem U+0080 a U+00FF. */
            character = ((character & 0x03) << 6) | (*input++ & 0x3f);
        } else if (character >= 0x80) {
            character = '?';
            while ((*input & 0xc0) == 0x80) {
                input++;
            }
        }

        /* Dos caracteres de controle, STRING só permite tab e nova linha. */
        bool is_control =
            character < 0x20 || (character >= 0x7f && character < 0xa0);
        if (is_control && character != '\t' && character != '\n') {
            character = '?';
        }

        output[length++] = (char)character;
    }

    return length;
}

static bool set_title(X11Backend *backend, const char *title)
{
    xcb_atom_t net_wm_name;
    xcb_atom_t utf8_string;
    if (!intern_atom(backend, "_NET_WM_NAME", &net_wm_name) ||
        !intern_atom(backend, "UTF8_STRING", &utf8_string)) {
        return false;
    }

    /* A conversão cabe em uint32_t: ver validate_input(). */
    size_t title_length = strlen(title);
    if (!set_text_property(backend, net_wm_name, utf8_string, title,
                           (uint32_t)title_length, "definir _NET_WM_NAME")) {
        return false;
    }

    /* WM_NAME atende programas que não conhecem _NET_WM_NAME. */
    char *latin1 = malloc(title_length);
    if (latin1 == NULL) {
        fprintf(stderr, "lumbr: X11: não foi possível definir WM_NAME: "
                        "memória insuficiente\n");
        return false;
    }

    uint32_t latin1_length = utf8_to_latin1(title, latin1);
    bool ok = set_text_property(backend, XCB_ATOM_WM_NAME, XCB_ATOM_STRING,
                                latin1, latin1_length, "definir WM_NAME");
    free(latin1);
    return ok;
}

static bool set_window_properties(X11Backend *backend, const char *title)
{
    if (!set_title(backend, title) ||
        !set_text_property(backend, XCB_ATOM_WM_CLASS, XCB_ATOM_STRING,
                           WM_CLASS_VALUE, sizeof(WM_CLASS_VALUE),
                           "definir WM_CLASS") ||
        !intern_atom(backend, "WM_PROTOCOLS", &backend->wm_protocols) ||
        !intern_atom(backend, "WM_DELETE_WINDOW", &backend->wm_delete_window)) {
        return false;
    }

    /* Pede ao gerenciador que avise antes de fechar, em vez de desconectar. */
    xcb_void_cookie_t cookie = xcb_change_property_checked(
        backend->connection, XCB_PROP_MODE_REPLACE, backend->window,
        backend->wm_protocols, XCB_ATOM_ATOM, 32, 1,
        &backend->wm_delete_window);
    return check_request(backend, cookie, "definir WM_PROTOCOLS");
}

static bool show_window(X11Backend *backend)
{
    xcb_void_cookie_t cookie =
        xcb_map_window_checked(backend->connection, backend->window);
    return check_request(backend, cookie, "exibir a janela");
}

/*
 * Recusa também o que é bem formado mas proibido em UTF-8: codificações mais
 * longas que o necessário, surrogates e valores acima de U+10FFFF.
 */
static bool is_valid_utf8(const char *text)
{
    const unsigned char *input = (const unsigned char *)text;

    while (*input != '\0') {
        unsigned char lead = *input++;
        int continuation_bytes;

        /* Alguns bytes iniciais restringem o byte seguinte. */
        unsigned char min = 0x80;
        unsigned char max = 0xbf;

        if (lead < 0x80) {
            continue;
        } else if (lead >= 0xc2 && lead <= 0xdf) {
            continuation_bytes = 1;
        } else if (lead >= 0xe0 && lead <= 0xef) {
            continuation_bytes = 2;
            min = lead == 0xe0 ? 0xa0 : min;
            max = lead == 0xed ? 0x9f : max;
        } else if (lead >= 0xf0 && lead <= 0xf4) {
            continuation_bytes = 3;
            min = lead == 0xf0 ? 0x90 : min;
            max = lead == 0xf4 ? 0x8f : max;
        } else {
            return false;
        }

        for (; continuation_bytes > 0; continuation_bytes--) {
            /* O '\0' final também cai aqui, se a sequência for truncada. */
            if (*input < min || *input > max) {
                return false;
            }
            input++;
            min = 0x80;
            max = 0xbf;
        }
    }

    return true;
}

static bool validate_input(const char *title, uint16_t width, uint16_t height)
{
    const char *problem = NULL;

    if (title == NULL) {
        problem = "o título não foi informado";
    } else if (title[0] == '\0') {
        problem = "o título está vazio";
    } else if (strlen(title) > UINT32_MAX) {
        problem = "o título é longo demais"; /* o XCB usa 32 bits */
    } else if (!is_valid_utf8(title)) {
        problem = "o título não é UTF-8 válido";
    } else if (width == 0) {
        problem = "a largura deve ser maior que zero";
    } else if (height == 0) {
        problem = "a altura deve ser maior que zero";
    }

    if (problem != NULL) {
        fprintf(stderr, "lumbr: X11: não foi possível criar a janela: %s\n",
                problem);
        return false;
    }

    return true;
}

X11Backend *x11_backend_create(const char *title, uint16_t width,
                               uint16_t height)
{
    if (!validate_input(title, width, height)) {
        return NULL;
    }

    X11Backend *backend = calloc(1, sizeof(*backend));
    if (backend == NULL) {
        fprintf(stderr, "lumbr: X11: não foi possível criar o backend: "
                        "memória insuficiente\n");
        return NULL;
    }

    xcb_screen_t *screen = NULL;
    if (!connect_to_server(backend, &screen) ||
        !create_window(backend, screen, width, height) ||
        !set_window_properties(backend, title) ||
        !show_window(backend)) {
        x11_backend_destroy(backend);
        return NULL;
    }

    return backend;
}

static bool is_close_request(const X11Backend *backend,
                             const xcb_client_message_event_t *message)
{
    return message->window == backend->window &&
           message->type == backend->wm_protocols && message->format == 32 &&
           message->data.data32[0] == backend->wm_delete_window;
}

X11EventResult x11_backend_wait_event(X11Backend *backend)
{
    xcb_generic_event_t *event = xcb_wait_for_event(backend->connection);
    if (event == NULL) {
        report_failure(backend, "receber eventos", NULL);
        return X11_EVENT_ERROR;
    }

    X11EventResult result = X11_EVENT_HANDLED;

    switch (event->response_type & EVENT_TYPE_MASK) {
    case 0: /* não é um evento, e sim um erro; report_failure o libera */
        report_failure(backend, "concluir uma operação",
                       (xcb_generic_error_t *)event);
        return X11_EVENT_ERROR;
    case XCB_CLIENT_MESSAGE:
        if (is_close_request(backend, (xcb_client_message_event_t *)event)) {
            result = X11_EVENT_CLOSE;
        }
        break;
    case XCB_DESTROY_NOTIFY:
        if (((xcb_destroy_notify_event_t *)event)->window == backend->window) {
            backend->window = XCB_WINDOW_NONE;
            result = X11_EVENT_CLOSE;
        }
        break;
    default:
        break;
    }

    free(event);
    return result;
}

void x11_backend_destroy(X11Backend *backend)
{
    if (backend == NULL) {
        return;
    }

    if (backend->connection != NULL) {
        /*
         * Sem verificação: DestroyWindow só falha se a janela já não existe, e
         * o servidor a destrói se a conexão cair. Relatar isso só encobriria o
         * erro que levou até aqui.
         */
        if (backend->window != XCB_WINDOW_NONE) {
            xcb_destroy_window(backend->connection, backend->window);
            xcb_flush(backend->connection);
        }

        xcb_disconnect(backend->connection);
    }

    free(backend);
}
