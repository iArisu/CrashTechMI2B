#include "ask_choice.h"

#include <assert.h>

#include "display/modals/modal.h"
#include "display/term.h"
#include "display/term_event.h"

#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>

#include "utils/util.h"



/* ========= PRIVATE DEFINITIONS ========= */

typedef struct AskChoiceModal_s {
    size_t choice;
    size_t choices_len;
    char **choices;

    size_t field_y;
} AskChoiceModal;


static Boundaries render_ask_choice(void *instance, const struct winsize* win_size, const Coords *mouse);

/**
 * Return true to override default behavior.
 */
static bool handle_ask_choice(void *instance, const KeyEvent *event, ModalContext *ctx);




/* ========= PUBLIC IMPLEMENTATION ========= */


ModalResult ask_choice(
    const ModalProperties *props,
    char *choices[],
    const size_t start_choice,
    size_t *out_result
) {
    if (props == NULL) return ACTION_EXIT;
    if (choices == NULL) return ACTION_EXIT;

    // NULL terminated choices
    size_t choices_len = 0;
    while (choices[choices_len] != NULL) {
        choices_len++;
    }

    AskChoiceModal data = {
        .choice = (start_choice < choices_len ? start_choice : 0),
        .choices_len = choices_len,
        .choices = choices,
        .field_y = 0,
    };

    const ModalOps ops = {
        .instance = &data,
        .render = &render_ask_choice,
        .handle = &handle_ask_choice,
    };

    const ModalResult result = execute_modal(props, &ops);

    if (result == ACTION_OK) {
        if (out_result != NULL) {
            *out_result = data.choice;
        }
    }

    return result;
}



/* ========= PRIVATE IMPLEMENTATION ========= */

static Boundaries render_ask_choice(void *instance, const struct winsize* win_size, const Coords *mouse) {
    assert(instance != NULL);
    assert(win_size != NULL);
    assert(mouse != NULL);

    const AskChoiceModal *data = instance;

    // ansi starts coords at 1
    // we center the field
    //int field_x = ((w.ws_col - (int)choices_len) / 2) + 1;
    const int field_y = win_center_y(win_size, (int)data->choices_len);

    const int end_y = field_y + (int)data->choices_len;

    for (size_t i = 0; i < data->choices_len; i++) {
        const int width = (int)strlen(data->choices[i]) + 4;
        const int x = win_center_x(win_size, width);
        const int y = field_y + (int)i;
        Rect r = rect(x, y, width, 1);

        term_set_cursor_pos(x, y);
        printf("%s> %s%s%s <%s",
            i == data->choice ? HIGHLIGHT : RESET,
            coords_in_rect(mouse, &r) ? UNDERLINE : "",
            data->choices[i],
            NO_UNDERLINE,
            RESET
        );
    }

    return (Boundaries) { .start_y = field_y, .end_y = end_y };
}


static bool handle_ask_choice(void *instance, const KeyEvent *event, ModalContext *ctx) {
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

            struct winsize w;
            modal_get_win_size(ctx, &w);

            // ansi starts coords at 1
            // we center the field
            //int field_x = ((w.ws_col - (int)choices_len) / 2) + 1;
            const int field_y = win_center_y(&w, (int)data->choices_len);

            for (size_t i = 0; i < data->choices_len; i++) {
                const int width = (int)strlen(data->choices[i]) + 4;
                const int x = win_center_x(&w, width);
                const int y = field_y + (int)i;
                Rect r = rect(x, y, width, 1);

                if (m.pressed && m.button == 0 && coords_in_rect(&m.coords, &r)) {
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