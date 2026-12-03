

#include "ask_int.h"
#include "display/display.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>


#include "display/format.h"
#include "display/modals/modal.h"
#include "display/term.h"
#include "util.h"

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


Boundaries render_ask_int(ModalContext *ctx, void *instance);

/** Return true to override default behaviour. */
bool handle_ask_int(ModalContext *ctx, void *instance, KeyEvent *event, char c);

/** Return true to cancel and show an error. */
bool confirm_ask_int(ModalContext *ctx, void *instance);


ModalResult ask_int(
    ModalProperties modal_props,
    const char *pretty_error,
    int64_t min,
    int64_t max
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
        .render = &render_ask_int,
        .handle = &handle_ask_int,
        .confirm = &confirm_ask_int,
        .should_render = NULL
    };

    ModalResult result = execute_modal(modal_props, ops, &data);
    result.payload.ask_int = data.value;
    return result;
}



Boundaries render_ask_int(ModalContext *ctx, void *instance) {
    AskStringModal *data = instance;
    
    size_t fmt_len = data->buffer_fill + 4; /*"> %s <"*/


    // ansi starts coords at 1
    // we center the field
    struct winsize w = ctx->win_size;
    int field_x = ((w.ws_col - (int)fmt_len) / 2) + 1;
    int field_y = (w.ws_row / 2) + 1;

    term_set_cursor_pos(field_x, field_y);
    printf("> %s <", data->buffer);

    return (Boundaries) { field_y, field_y + 1 };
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