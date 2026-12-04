#include "modal.h"
#include "display/term.h"
#include "display/term_event.h"
#include "util.h"

#include <assert.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>


typedef struct ChromeButton_s {
    Rect rect;
    int id;
    const char *label;
} ChromeButton;


typedef struct Chrome_s {
    Rect title;
    Rect error;
    Rect question;
    ChromeButton button_ok, button_exit;
    int sticky_lines_y;
} Chrome;


static Chrome calculate_chrome(const ModalContext *ctx, Boundaries bounds);

static void chrome_draw_button(const ModalContext *ctx, const ChromeButton *button);
static void chrome_draw_buttons(const ModalContext *ctx, const Chrome *chrome);
static void chrome_draw_sticky_lines(const ModalContext *ctx, const Chrome *chrome);

static void handle_input(ModalContext *ctx, ModalOps *ops, Chrome *chrome);


ModalResult execute_modal(
    const ModalProperties *props,
    ModalOps *ops
) {
    if (ops == NULL || props == NULL) return ACTION_EXIT;

    const bool allow_exit = props->exit_btn != NULL;

    const char *sticky = props->sticky;
    const size_t sticky_lines = sticky ? count_lines(sticky) : 0;


    ModalContext ctx = {
        .win_size = { 0 },
        .loop = true,

        .allow_exit = allow_exit,

        .selected_button = BTN_OK,
        .hovering_button = BTN_NONE,

        .last_error = 0,
        
        .title = vtext(props->title),
        .error = vtext(NULL),
        .question = vtext(props->question),
        .ok_btn = vtext(props->ok_btn ? props->ok_btn : "OK"),
        .exit_btn = vtext(props->exit_btn),

        .sticky_lines = sticky,
        .sticky_lines_count = sticky_lines,
    };

    Chrome chrome;
    
    bool first_rendered = false;
    
    while (ctx.loop) {
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &ctx.win_size);
    

        if (ctx.error.text != NULL) {
            // show errors during 1.5s
            if (get_time_millis() - ctx.last_error > 1500) {
                ctx.error.text = NULL;
            }
        }

        bool do_render = !first_rendered || 
            ops->should_render == NULL ||
            ops->should_render(&ctx, ops->instance);

        if (do_render) {
            term_clear_screen();

            Boundaries bounds;
            if (ops->render != NULL) {
                bounds = ops->render(&ctx, ops->instance);
            } else {
                const int center_y = win_center_y(&ctx.win_size, 0);
                bounds.start_y = center_y - 1;
                bounds.end_y = center_y + 1;
            }

            chrome = calculate_chrome(&ctx, bounds);
        }

        if (coords_in_rect(&ctx.mouse, &chrome.button_ok.rect)) {
            ctx.hovering_button = BTN_OK;
        } else if (coords_in_rect(&ctx.mouse, &chrome.button_exit.rect)) {
            ctx.hovering_button = BTN_EXIT;
        } else {
            ctx.hovering_button = BTN_NONE;
        }

        visual_text_draw(&ctx.title, &chrome.title, HIGHLIGHT);
        visual_text_draw(&ctx.error, &chrome.error, BOLD_RED);
        visual_text_draw(&ctx.question, &chrome.question, HIGHLIGHT);
        
        chrome_draw_buttons(&ctx, &chrome);
        chrome_draw_sticky_lines(&ctx, &chrome);

        fflush(stdout);
        first_rendered = true;
    

        handle_input(&ctx, ops, &chrome);
    }

    if (ctx.allow_exit && ctx.selected_button == BTN_EXIT) {
        return ACTION_EXIT;
    }
    
    return ACTION_OK;
}


void handle_input(ModalContext *ctx, ModalOps *ops, Chrome *chrome) {
    char c;

    KeyEvent key = read_key(&c);
    if (key.kind == KEY_MOUSE) {
        MousePayload m = key.payload.mouse;
        ctx->mouse.x = m.mouse_x;
        ctx->mouse.y = m.mouse_y;
    }

    if (ops->handle == NULL || !ops->handle(ctx, ops->instance, &key, c)) {
        switch (key.kind) {
            case KEY_LEFT:
            case KEY_RIGHT:
            case KEY_TAB:
                ctx->selected_button = (ctx->selected_button + 1) % 2;
                break;

            case KEY_MOUSE: {
                bool dispatch_click = false;
                const MousePayload m = key.payload.mouse;

                if (m.pressed && coords_in_rect(&ctx->mouse, &chrome->button_ok.rect)) {
                    ctx->selected_button = BTN_OK;
                    dispatch_click = true;
                } else if (m.pressed && ctx->allow_exit && coords_in_rect(&ctx->mouse, &chrome->button_exit.rect)) {
                    ctx->selected_button = BTN_EXIT;
                    dispatch_click = true;
                } /*else {
                    ctx->selected_button = BUTTON_NONE;
                }*/

                if (dispatch_click) {
                    if (ops->handle == NULL || !ops->handle(ctx, ops->instance, &(KeyEvent) { .kind = KEY_ENTER }, 0)) {
                        /* KEY_ENTER handle */
                        if ((ctx->allow_exit && ctx->selected_button == BTN_EXIT) || ctx->selected_button == BTN_OK) {
                            ctx->loop = false;
                        }
                    }    
                }

                if (m.wheel && ops->handle != NULL) {
                    if (m.button == 64) {
                        ops->handle(ctx, ops->instance, &(KeyEvent) { .kind = KEY_UP }, 0);
                    } else if (m.button == 65) {
                        ops->handle(ctx, ops->instance, &(KeyEvent) { .kind = KEY_DOWN }, 0);
                    }
                }
                break;
            }

            case KEY_ENTER: {
                if (ctx->allow_exit && ctx->selected_button == BTN_EXIT) {
                    ctx->loop = false;
                }

                if (ctx->selected_button == BTN_OK) {
                    // confirm returns false to cancel and (possibly show an error)
                    if (ops->confirm == NULL || ops->confirm(ctx, ops->instance)) {
                        // returned true, accept close modal
                        ctx->loop = false;
                    }
                }
                
                break;
            }

            case KEY_CTRL_C: {
                if (ctx->allow_exit) {
                    ctx->selected_button = BTN_EXIT;
                    ctx->loop = false;
                }
                break;
            }

            default:
                break;
        }
    }
}



static Chrome calculate_chrome(const ModalContext *ctx, const Boundaries bounds) {
    const int button_ok_width = ctx->ok_btn.len + 2 /* padding */;
    const int button_exit_width = ctx->allow_exit ? ctx->exit_btn.len + 2 /* padding */ : 0;

    const int error_x = win_center_x(&ctx->win_size, ctx->error.len);
    const int error_y = bounds.end_y + 1;

    const int question_x = win_center_x(&ctx->win_size, ctx->question.len);
    const int question_y = ctx->question.text == NULL
        ? bounds.end_y
        : bounds.end_y + 2;

    // Sizes
    const int buttons_width = button_ok_width + button_exit_width + (ctx->allow_exit ? 2 : 0); /* separator */

    const int sticky_y = ctx->sticky_lines_count > 0
        ? question_y + 2
        : question_y;

    // ansi starts coords at 1
    // we center the field
    const int buttons_x = win_center_x(&ctx->win_size, buttons_width);
    const int buttons_y = sticky_y + 2;

    return (Chrome) {
        .title = rect(
            win_center_x(&ctx->win_size, ctx->title.len + 2/*" %s "*/),
            bounds.start_y - 2,
            ctx->title.len + 2/*" %s "*/,
            1
        ),

        .error = rect(error_x, error_y, ctx->error.len, 1),
        .question = rect(question_x, question_y, ctx->question.len, 1),

        .button_ok = (ChromeButton) {
            .id = BTN_OK,
            .label = ctx->ok_btn.text,
            .rect = rect(buttons_x, buttons_y, button_ok_width, 1),
        },

        .button_exit = (ChromeButton) {
            .id = BTN_EXIT,
            .label = ctx->exit_btn.text,
            .rect = rect(buttons_x + button_ok_width + 2 /* separator */, buttons_y,
                button_exit_width, 1),
        },

        .sticky_lines_y = sticky_y,
    };
}


static void chrome_draw_button(const ModalContext *ctx, const ChromeButton *button) {
    term_set_cursor_pos(button->rect.x, button->rect.y);
    printf("%s %s%s%s %s",
        (ctx->selected_button == button->id) ? HIGHLIGHT : RESET,
        (ctx->hovering_button == button->id) ? UNDERLINE : "",
        button->label,
        NO_UNDERLINE,
        RESET
    );
}

static void chrome_draw_buttons(const ModalContext *ctx, const Chrome *chrome) {
    chrome_draw_button(ctx, &chrome->button_ok);

    if (ctx->allow_exit) {
        chrome_draw_button(ctx, &chrome->button_exit);
    }
}

static void chrome_draw_sticky_lines(const ModalContext *ctx, const Chrome *chrome) {
    size_t off = 0;
    for (size_t i = 0; i < ctx->sticky_lines_count; i++) {
        size_t len = line_len(&ctx->sticky_lines[off]);
        size_t visible_len = visible_line_len(&ctx->sticky_lines[off]);

        
        int center_x = ((ctx->win_size.ws_col - (int)visible_len) / 2) + 1;
        
        if (center_x < 1) {
            center_x = 1;
        }

        term_set_cursor_pos(center_x, (int)chrome->sticky_lines_y + (int)i);
        printf("%.*s", (int)len, &ctx->sticky_lines[off]);
        off += len + 1;
    }
}


void modal_set_error(ModalContext *ctx, const char *error_message) {
    ctx->error.text = error_message;
    if (error_message != NULL) {
        ctx->error.len = error_message ? (int)visible_line_len(error_message) : 0;
        ctx->last_error = get_time_millis();
    } else {
        ctx->error.len = 0;
        ctx->last_error = 0;
    }
}