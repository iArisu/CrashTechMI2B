#include "ask_choice.h"
#include "display/modals/modal.h"
#include "display/term.h"
#include "display/term_event.h"
#include "util.h"

#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>


typedef struct AskChoiceModal_s {
    size_t choice;
    size_t choices_len;
    char **choices;
    
    const char *question;
    size_t question_len;
} AskChoiceModal;


Boundaries render_ask_choice(ModalContext *ctx);

/**
 * Return true to override default behaviour.
 */
bool handle_ask_choice(ModalContext *ctx, KeyEvent *event, char c);


ModalResult ask_choice(
    ModalProperties modal_props,
    char *choices[],
    size_t choices_len,
    size_t start_choice
) {
    AskChoiceModal data = {
        .choice = (start_choice < choices_len ? start_choice : 0),
        .choices_len = choices_len,
        .choices = choices,
    };

    ModalOps ops = {
        .data = &data,
        .render = &render_ask_choice,
        .handle = &handle_ask_choice,
        .confirm = NULL
    };
    
    ModalResult result = execute_modal(modal_props, ops);

    if (result.action == ACTION_OK) {
        result.payload.ask_choice = data.choice;
    }

    return result;
}


Boundaries render_ask_choice(ModalContext *ctx) {
    struct winsize w = ctx->win_size;
    AskChoiceModal *data = ctx->ops.data;

    // ansi starts coords at 1
    // we center the field
    //int field_x = ((w.ws_col - (int)choices_len) / 2) + 1;
    int field_y = ((w.ws_row - (int)data->choices_len) / 2) + 1;

    int end_y = field_y + (int)data->choices_len;

    for (size_t i = 0; i < data->choices_len; i++) {
        int width = (int)strlen(data->choices[i]) + 4;
        int x = ((w.ws_col - width) / 2) + 1;
        int y = field_y + (int)i;

        term_set_cursor_pos(x, y);
        printf("%s> %s%s%s <%s",
            i == data->choice ? HIGHLIGHT : RESET,
            (ctx->mouse.y == y && ctx->mouse.x >= x && ctx->mouse.x < x + width) ? UNDERLINE : "",
            data->choices[i],
            NO_UNDERLINE,
            RESET
        );
    }

    return (Boundaries) { field_y, end_y };
}


bool handle_ask_choice(ModalContext *ctx, KeyEvent *event, char c) {    
    (void)c;

    AskChoiceModal *data = ctx->ops.data;
    switch (event->kind) {
        case KEY_UP: { // arrow up
            if (data->choice > 0) {
                data->choice--;
            } else {
                ctx->error_message = "Vous êtes au bout.";
                ctx->last_error = get_time_millis();
            }
            return true; // override
        }

        case KEY_DOWN: { // arrow down
            if (data->choice < data->choices_len - 1) {
                data->choice++;
            } else {
                ctx->error_message = "Vous êtes au bout.";
                ctx->last_error = get_time_millis();
            }
            return true; // override
        }

        case KEY_MOUSE: {
            MousePayload m = event->payload.mouse;
            int mx = m.mouse_x;
            int my = m.mouse_y;
            struct winsize w = ctx->win_size;
            // ansi starts coords at 1
            // we center the field
            //int field_x = ((w.ws_col - (int)choices_len) / 2) + 1;
            int field_y = ((w.ws_row - (int)data->choices_len) / 2) + 1;

            for (size_t i = 0; i < data->choices_len; i++) {
                int width = (int)strlen(data->choices[i]) + 4;
                int x = ((w.ws_col - width) / 2) + 1;
                int y = field_y + (int)i;

                if (m.pressed && m.button == 0 && my == y) {
                    if (mx >= x && mx < x + width) {
                        data->choice = i;
                        return true; // overriden
                    }
                }
            }
            break;
        }

        default:
            break;
    }

    return false;
}