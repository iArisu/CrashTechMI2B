

#include "ask_int.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>


#include "util.h"
#include "display/modals/modal.h"
#include "display/term.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>


#define BUFFER_SIZE 11

typedef struct AskChoiceModal_s {
    int64_t min;
    int64_t max;
    int64_t value;

    const char *pretty_error;

    char buffer[BUFFER_SIZE]; // 10 + null terminator
    size_t buffer_fill;
} AskStringModal;


static Boundaries render_ask_int(const ModalContext *ctx, void *instance);

/** Return true to override default behavior. */
static bool handle_ask_int(ModalContext *ctx, void *instance, KeyEvent *event, char c);

/** Return true to cancel and show an error. */
static bool confirm_ask_int(ModalContext *ctx, void *instance);


ModalResult ask_int(
    ModalProperties *props,
    const char *pretty_error,
    int64_t min,
    int64_t max,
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

    ModalOps ops = {
        .instance = &data,
        .render = &render_ask_int,
        .handle = &handle_ask_int,
        .confirm = &confirm_ask_int
    };

    ModalResult result = execute_modal(props, &ops);
    if (result == ACTION_OK && out_result != NULL) {
        *out_result = data.value;
    }
    return result;
}



Boundaries render_ask_int(const ModalContext *ctx, void *instance) {
    AskStringModal *data = instance;

    const int fmt_len = (int)data->buffer_fill + 4; /*"> %s <"*/

    // we center the field
    const int field_x = win_center_x(&ctx->win_size, fmt_len);
    const int field_y = win_center_y(&ctx->win_size, 0);

    term_set_cursor_pos(field_x, field_y);
    printf("> %s <", data->buffer);

    return (Boundaries) { .start_y = field_y, .end_y = field_y + 1 };
}


bool handle_ask_int(ModalContext *ctx, void *instance, KeyEvent *event, char c) {    
    AskStringModal *data = instance;
    
    switch (event->kind) {
        case KEY_CHAR: {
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


bool confirm_ask_int(ModalContext *ctx, void *instance) {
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