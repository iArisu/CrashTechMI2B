#include "ask_int.h"

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>


#include "utils/util.h"
#include "display/modals/modal.h"
#include "display/term.h"




/* ========= PRIVATE DEFINITIONS ========= */

#define BUFFER_SIZE 11

typedef struct AskChoiceModal_s {
    int64_t min;
    int64_t max;
    int64_t value;

    const char *pretty_error;

    char buffer[BUFFER_SIZE]; // 10 + null terminator
    size_t buffer_fill;
} AskStringModal;


static Boundaries render_ask_int(void *instance, const struct winsize *win_size, const Coords *mouse);

/** Return true to override default behavior. */
static bool handle_ask_int(void *instance, const KeyEvent *event, ModalContext *ctx);

/** Return true to cancel and show an error. */
static bool confirm_ask_int(void *instance, ModalContext *ctx);




/* ========= PUBLIC IMPLEMENTATION ========= */

ModalResult ask_int(
    const ModalProperties *props,
    const char *pretty_error,
    const int64_t min,
    const int64_t max,
    int64_t *out_result
) {
    AskStringModal data = {
        .min = min,
        .max = max,
        .value = 0,
        .pretty_error = pretty_error,
        .buffer = { 0 },
        .buffer_fill = 0,
    };

    const ModalOps ops = {
        .instance = &data,
        .render = &render_ask_int,
        .handle = &handle_ask_int,
        .confirm = &confirm_ask_int
    };

    const ModalResult result = execute_modal(props, &ops);
    if (result == ACTION_OK && out_result != NULL) {
        *out_result = data.value;
    }
    return result;
}




/* ========= PRIVATE IMPLEMENTATION ========= */

static Boundaries render_ask_int(void *instance, const struct winsize *win_size, const Coords *mouse) {
    assert(instance != NULL);
    assert(win_size != NULL);
    assert(mouse != NULL);

    AskStringModal *data = instance;

    const int fmt_len = (int)data->buffer_fill + 4; /*"> %s <"*/

    // we center the field
    const int field_x = win_center_x(win_size, fmt_len);
    const int field_y = win_center_y(win_size, 0);

    term_set_cursor_pos(field_x, field_y);
    printf("> %s <", data->buffer);

    return (Boundaries) { .start_y = field_y, .end_y = field_y + 1 };
}


static bool handle_ask_int(void *instance, const KeyEvent *event, ModalContext *ctx) {
    assert(instance != NULL);
    assert(event != NULL);
    assert(ctx != NULL);

    AskStringModal *data = instance;
    
    switch (event->kind) {
        case KEY_CHAR: {
            const char c = event->payload.key;
            if ((data->buffer_fill == 0 && c == '-') || (unsigned char)(c - '0') <= 9) {
                if (data->buffer_fill == BUFFER_SIZE) {
                    modal_set_error(ctx, "Nombre trop grand !");
                } else {
                    data->buffer[data->buffer_fill++] = c;
                    data->buffer[data->buffer_fill] = '\0';
                }
            }

            return true; // override
        }

        case KEY_BACKSPACE: {
            if (data->buffer_fill > 0) data->buffer_fill--;
            data->buffer[data->buffer_fill] = '\0';
            return true; // override
        }

        default:
            break;
    }

    return false;
}


static bool confirm_ask_int(void *instance, ModalContext *ctx) {
    assert(instance != NULL);
    assert(ctx != NULL);

    AskStringModal *data = instance;

    if (data->buffer_fill == 0 || (data->buffer_fill == 1 && data->buffer[0] == '-')) {
        modal_set_error(ctx, "Vous n'avez rien écrit.");
        return false;
    }

    if (!parse_int64(data->buffer, &data->value) || data->value < data->min || data->value > data->max) {
        modal_set_error(
            ctx,
            data->pretty_error != NULL 
                ? data->pretty_error 
                : "Dépassement, entier trop grand / trop petit!"
        );
        return false;
    }

    return true;
}