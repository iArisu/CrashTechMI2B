#include "ask_string.h"
#include "display/modals/modal.h"
#include "display/term.h"
#include "util.h"

#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>


typedef struct AskChoiceModal_s {
    bool digit_only;
    char *id;
    const char *question;
    size_t id_fill;
    size_t max_char;
    size_t question_len;
} AskStringModal;


Boundaries render_ask_string(ModalContext *ctx, struct winsize w);

/**
 * Return true to override default behaviour.
 */
bool handle_ask_string(ModalContext *ctx, struct winsize w, KeyEvent *event, char c, bool *loop);


DisplayResult ask_string(
    Display *display,
    ModalProperties *modal_props,
    const char *question,
    const char *error_message,
    bool digit_only,
    size_t max_char,
    char **out
) {
    char *id = malloc(sizeof(char) * (max_char + 1));
    if (!id) return DISPLAY_FAILURE;

    size_t question_len = question ? strlen(question) : 0;    

    size_t id_fill = 0;
    id[id_fill] = '\0';

    size_t title_len = modal_props->title ? strlen(modal_props->title) : 0;

    AskStringModal data = {
        .digit_only = digit_only,
        .id = id,
        .id_fill = id_fill,
        .max_char = max_char,
        .question = question,
        .question_len = question_len,
    };

    DisplayResult result = execute_modal(
        display, 
        modal_props, 
        &data, 
        error_message, 
        &render_ask_string,
        &handle_ask_string
    );

    if (result == DISPLAY_OK) {
        *out = id;
    } else {
        free(id);
    }

    return result;
}



Boundaries render_ask_string(ModalContext *ctx, struct winsize w) {
    AskStringModal *data = ctx->data;
    size_t fmt_len = data->id_fill + 4; /*"> %s <"*/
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
    printf("> %s <", data->id);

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
                if (data->id_fill == data->max_char) {
                    if (data->digit_only) {
                        ctx->error_message = "Nombre trop grand !";
                        ctx->last_error = get_time_millis();
                    } else {
                        ctx->error_message = "Texte trop grand !";
                        ctx->last_error = get_time_millis();
                    }
                } else {
                    data->id[data->id_fill++] = c;
                    data->id[data->id_fill] = '\0';
                }
            }

            return true; // override
        }

        case KEY_ENTER: {
            if (ctx->allow_exit && ctx->selected_button == BUTTON_EXIT) {
                *loop = false;
            } else {            
                if (data->id_fill > 0) {
                    *loop = false;
                } else {
                    ctx->error_message = "Vous n'avez rien écrit.";
                    ctx->last_error = get_time_millis();
                }
            }

            return true; // override
        }

        case KEY_BACKSPACE: {
            if (data->id_fill > 0) data->id_fill--;
            data->id[data->id_fill] = '\0';
            return true; // override
        }

        default:
            break;
    }

    return false;
}