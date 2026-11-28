#include "ask_string.h"
#include "display/modals/modal.h"
#include "display/term.h"
#include "util.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>


typedef struct AskChoiceModal_s {
    const char *question;
    size_t question_len;

    bool digit_only;

    char *buffer;
    size_t buffer_size;
    size_t buffer_fill;
} AskStringModal;


Boundaries render_ask_string(ModalContext *ctx, struct winsize w);

/**
 * Return true to override default behaviour.
 */
bool handle_ask_string(ModalContext *ctx, struct winsize w, KeyEvent *event, char c, bool *loop);


ModalResult ask_string(
    ModalProperties *modal_props,
    const char *question,
    const char *error_message,
    bool digit_only,
    char *buffer,
    size_t buffer_size // includes null terminator
) {
    assert(modal_props != NULL);
    assert(buffer != NULL);
    assert(buffer_size > 0);

    size_t question_len = question ? strlen(question) : 0;    

    buffer[0] = '\0';

    AskStringModal data = {
        .digit_only = digit_only,
        .buffer = buffer,
        .buffer_size = buffer_size,
        .buffer_fill = 0,
        .question = question,
        .question_len = question_len,
    };

    return execute_modal(
        modal_props, 
        &data, 
        error_message, 
        &render_ask_string,
        &handle_ask_string
    );
}



Boundaries render_ask_string(ModalContext *ctx, struct winsize w) {
    AskStringModal *data = ctx->data;
    size_t fmt_len = data->buffer_fill + 4; /*"> %s <"*/
    size_t error_len = ctx->error_message ? strlen(ctx->error_message) : 0;

    // ansi starts coords at 1
    // we center the field
    int field_x = ((w.ws_col - (int)fmt_len) / 2) + 1;
    int field_y = (w.ws_row / 2) + 1;

    int error_x = ((w.ws_col - (int)(error_len + 2/*" %s "*/)) / 2) + 1;
    int error_y = field_y+1;

    int question_x = ((w.ws_col - (int)(data->question_len + 2/*" %s "*/)) / 2) + 1;
    int question_y = field_y+3;

    term_set_cursor_pos(field_x, field_y);
    printf("> %s <", data->buffer);

    if (ctx->error_message) {
        term_set_cursor_pos(error_x, error_y);
        printf(BOLD_RED " %s " RESET, ctx->error_message);
    }

    if (data->question) {
        term_set_cursor_pos(question_x, question_y);
        printf(HIGHLIGHT " %s " RESET, data->question);
    }

    return (Boundaries) { field_y, question_y };
}


bool handle_ask_string(ModalContext *ctx, struct winsize w, KeyEvent *event, char c, bool *loop) {
    AskStringModal *data = ctx->data;
    switch (event->kind) {
        case KEY_CHAR: {
            if (!data->digit_only || (unsigned char)(c - '0') <= 9) {
                if (data->buffer_fill == data->buffer_size) {
                    if (data->digit_only) {
                        ctx->error_message = "Nombre trop grand !";
                        ctx->last_error = get_time_millis();
                    } else {
                        ctx->error_message = "Texte trop grand !";
                        ctx->last_error = get_time_millis();
                    }
                } else {
                    data->buffer[data->buffer_fill++] = c;
                    data->buffer[data->buffer_fill] = '\0';
                }
            }

            return true; // override
        }

        case KEY_ENTER: {
            if (ctx->allow_exit && ctx->selected_button == BUTTON_EXIT) {
                *loop = false;
            } else {            
                if (data->buffer_fill > 0) {
                    *loop = false;
                } else {
                    ctx->error_message = "Vous n'avez rien écrit.";
                    ctx->last_error = get_time_millis();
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