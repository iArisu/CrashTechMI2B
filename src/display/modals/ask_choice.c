#include "ask_choice.h"
#include "display/modals/modal.h"
#include "display/term.h"
#include "display/term_event.h"

#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>

#include "util.h"


typedef struct AskChoiceModal_s {
    size_t choice;
    size_t choices_len;
    char **choices;
} AskChoiceModal;


static Boundaries render_ask_choice(const ModalContext *ctx, void *instance);

/**
 * Return true to override default behavior.
 */
static bool handle_ask_choice(ModalContext *ctx, void *instance, KeyEvent *event, char c);


ModalResult ask_choice(
    const ModalProperties *props,
    char *choices[],
    size_t choices_len,
    size_t start_choice,
    size_t *out_result
) {
    AskChoiceModal data = {
        .choice = (start_choice < choices_len ? start_choice : 0),
        .choices_len = choices_len,
        .choices = choices,
    };

    ModalOps ops = {
        .instance = &data,
        .render = &render_ask_choice,
        .handle = &handle_ask_choice,
    };
    
    ModalResult result = execute_modal(props, &ops);

    if (result == ACTION_OK && out_result != NULL) {
        *out_result = data.choice;
    }

    return result;
}


Boundaries render_ask_choice(const ModalContext *ctx, void *instance) {
    const AskChoiceModal *data = instance;

    const struct winsize w = ctx->win_size;

    // ansi starts coords at 1
    // we center the field
    //int field_x = ((w.ws_col - (int)choices_len) / 2) + 1;
    const int field_y = win_center_x(&w, (int)data->choices_len);

    const int end_y = field_y + (int)data->choices_len;

    for (size_t i = 0; i < data->choices_len; i++) {
        const int width = (int)strlen(data->choices[i]) + 4;
        const int x = win_center_x(&w, width);
        const int y = field_y + (int)i;
        Rect r = rect(x, y, width, 1);

        term_set_cursor_pos(x, y);
        printf("%s> %s%s%s <%s",
            i == data->choice ? HIGHLIGHT : RESET,
            coords_in_rect(&ctx->mouse, &r) ? UNDERLINE : "",
            data->choices[i],
            NO_UNDERLINE,
            RESET
        );
    }

    return (Boundaries) { .start_y = field_y, .end_y = end_y };
}


bool handle_ask_choice(ModalContext *ctx, void *instance, KeyEvent *event, char c) {    
    (void)c;
    AskChoiceModal *data = instance;

    switch (event->kind) {
        case KEY_UP: { // arrow up
            if (data->choice > 0) {
                data->choice--;
            } else {
                modal_set_error(ctx, "Vous êtes au bout.");
            }
            return true; // override
        }

        case KEY_DOWN: { // arrow down
            if (data->choice < data->choices_len - 1) {
                data->choice++;
            } else {
                modal_set_error(ctx, "Vous êtes au bout.");
            }
            return true; // override
        }

        case KEY_MOUSE: {
            const MousePayload m = event->payload.mouse;
            const struct winsize w = ctx->win_size;
            // ansi starts coords at 1
            // we center the field
            //int field_x = ((w.ws_col - (int)choices_len) / 2) + 1;
            const int field_y = win_center_x(&w, (int)data->choices_len);

            for (size_t i = 0; i < data->choices_len; i++) {
                const int width = (int)strlen(data->choices[i]) + 4;
                const int x = win_center_x(&w, width);
                const int y = field_y + (int)i;
                Rect r = rect(x, y, width, 1);

                if (m.pressed && m.button == 0 && coords_in_rect(&ctx->mouse, &r)) {
                    data->choice = i;
                    return true; // overridden
                }
            }
            break;
        }

        default:
            break;
    }

    return false;
}