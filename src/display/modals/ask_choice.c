#include "ask_choice.h"

#include <assert.h>

#include "display/modals/modal.h"
#include "display/ansi_codes.h"
#include "display/term.h"
#include "display/term_event.h"

#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>

#include "utils/util.h"



typedef enum SelectionMode_e {
    CHECK_BOX,
    RADIO_BUTTON
} SelectionMode;



/* ========= PRIVATE DEFINITIONS ========= */

typedef struct AskChoiceModal_s {
    SelectionMode mode;

    // NULL if mode is CHECK_BOX 
    bool *tick_state;

    size_t selected_idx;
    
    char **choices;
    size_t choices_len;

    size_t field_y;
} AskChoiceModal;


static Boundaries render_ask_choice(void *instance, const struct winsize* win_size, const Coords *mouse);

/**
 * Return true to override default behavior.
 */
static bool handle_ask_choice(void *instance, const KeyEvent *event, ModalContext *ctx);


static bool confirm_ask_choice(void *instance, ModalContext *ctx);



/* ========= PUBLIC IMPLEMENTATION ========= */


ModalResult ask_choice(
    const ModalProperties *props,
    char *choices[],
    const size_t start_choice,
    size_t *out_result
) {
    if (props == NULL) return ACTION_EXIT;
    if (choices == NULL) return ACTION_EXIT;
    if (out_result == NULL) return ACTION_EXIT;

    // NULL terminated choices
    size_t choices_len = 0;
    while (choices[choices_len] != NULL) {
        choices_len++;
    }

    AskChoiceModal data = {
        .mode = RADIO_BUTTON,
        .tick_state = NULL,

        .selected_idx = (start_choice < choices_len ? start_choice : 0),
        .choices = choices,
        .choices_len = choices_len,

        .field_y = 0,
    };

    const ModalOps ops = {
        .instance = &data,
        .render = &render_ask_choice,
        .handle = &handle_ask_choice,
    };

    const ModalResult result = execute_modal(props, &ops);

    if (result == ACTION_OK) {
        *out_result = data.selected_idx;
    }

    return result;
}


ModalResult ask_choice_multiple(
    const ModalProperties *props,
    char *choices[],
    bool *tick_state
) {
    if (props == NULL) return ACTION_EXIT;
    if (choices == NULL) return ACTION_EXIT;
    if (tick_state == NULL) return ACTION_EXIT;

    // NULL terminated choices
    size_t choices_len = 0;
    while (choices[choices_len] != NULL) {
        choices_len++;
    }

    if (choices_len == 0) return ACTION_EXIT;

    

    AskChoiceModal data = {
        .mode = CHECK_BOX,
        .tick_state = tick_state,

        .selected_idx = 0,
        .choices = choices,
        .choices_len = choices_len,        

        .field_y = 0,
    };

    const ModalOps ops = {
        .instance = &data,
        .render = &render_ask_choice,
        .handle = &handle_ask_choice,
        .confirm = &confirm_ask_choice
    };

    return execute_modal(props, &ops);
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
        
        if (data->mode == CHECK_BOX) {
            printf("%s%s %s%s%s %s",    
                i == data->selected_idx ? TEXT_HIGHLIGHT : ANSI_RESET,
                data->tick_state[i] ? "☑" : "☐",
                coords_in_rect(mouse, &r) ? TEXT_UNDERLINE : "",
                data->choices[i],
                TEXT_NO_UNDERLINE,
                ANSI_RESET
            );    
        } else {
            printf("%s> %s%s%s <%s",    
                i == data->selected_idx ? TEXT_HIGHLIGHT : ANSI_RESET,
                coords_in_rect(mouse, &r) ? TEXT_UNDERLINE : "",
                data->choices[i],
                TEXT_NO_UNDERLINE,
                ANSI_RESET
            );
        }
    }

    return (Boundaries) { .start_y = field_y, .end_y = end_y };
}


static bool handle_ask_choice(void *instance, const KeyEvent *event, ModalContext *ctx) {
    AskChoiceModal *data = instance;

    switch (event->kind) {
        case KEY_CHAR: {
            if (event->payload.key == ' ') {
                if (data->mode == CHECK_BOX) {
                    data->tick_state[data->selected_idx] ^= true;
                    return true; // overriden
                }
            }
            break;
        }
        case KEY_UP: { // arrow up
            if (data->selected_idx > 0) {
                data->selected_idx--;
            } else {
                modal_set_error(ctx, "Vous êtes au bout.");
            }
            return true; // override
        }

        case KEY_DOWN: { // arrow down
            if (data->selected_idx < data->choices_len - 1) {
                data->selected_idx++;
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
                    data->selected_idx = i;

                    if (data->mode == CHECK_BOX) {
                        data->tick_state[data->selected_idx] ^= true;
                    }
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


static bool confirm_ask_choice(void *instance, ModalContext *ctx) {
    assert(instance != NULL);
    assert(ctx != NULL);

    AskChoiceModal *data = instance;

    // no check
    if (data->mode == RADIO_BUTTON) {
        return true;
    }

    for (size_t i = 0; i < data->choices_len; i++) {
        if (data->tick_state[i]) {
            return true;
        }
    }

    modal_set_error(ctx, "Il faut au moins sélectionner un élement!");
    return false;
}