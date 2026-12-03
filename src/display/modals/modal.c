#include "modal.h"
#include "display/display.h"
#include "display/term.h"
#include "display/term_event.h"
#include "util.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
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


Chrome calculate_chrome(ModalContext *ctx, Boundaries bounds);

void chrome_draw_ansi(VisualText text, Rect at, char *ansi_fmt);

void chrome_draw_title(ModalContext *ctx, Chrome *chrome);
void chrome_draw_question(ModalContext *ctx, Chrome *chrome);
void chrome_draw_error(ModalContext *ctx, Chrome *chrome);
void chrome_draw_button(ModalContext *ctx, ChromeButton *button);
void chrome_draw_buttons(ModalContext *ctx, Chrome *chrome);
void chrome_draw_sticky_lines(ModalContext *ctx, Chrome *chrome);

void handle_input(ModalContext *ctx, ModalOps *ops, Chrome *chrome);


ModalResult execute_modal(
    ModalProperties props,
    ModalOps ops,
    void *instance
) {
    const char *question = props.question;
    const char *ok_btn_str  = props.ok_btn ? props.ok_btn : "OK";
    const char *exit_btn_str = props.exit_btn ? props.exit_btn : "";

    size_t title_len = props.title ? strlen(props.title) : 0;
    size_t sticky_lines = props.sticky ? count_lines(props.sticky) : 0;

    size_t question_len = question == NULL ? 0 : strlen(question);
    size_t ok_len = strlen(ok_btn_str);
    size_t exit_len = strlen(exit_btn_str);


    ModalContext ctx = {
        .win_size = { 0 },
        .loop = true,

        .instance = instance,
        .allow_exit = props.exit_btn != NULL,

        .selected_button = BTN_OK,
        .hovering_button = BTN_NONE,

        .last_error = 0,
        
        .title_text = {
            .text = props.title,
            .len = title_len
        },

        .error_text.text = NULL,
        .question_text = {
            .text = question,
            .len = question_len
        },

        .ok_btn_text = {
            .text = ok_btn_str,
            .len = ok_len,
        },
        .exit_btn_text = {
            .text = exit_btn_str,
            .len = exit_len,
        },

        .sticky_lines = props.sticky,
        .sticky_lines_count = sticky_lines,
    };

    Chrome chrome;
    
    bool first_rendered = false;
    
    while (ctx.loop) {
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &ctx.win_size);
    

        if (ctx.error_text.text != NULL) {
            // show errors during 1.5s
            if (get_time_millis() - ctx.last_error > 1500) {
                ctx.error_text.text = NULL;
            }
        }

        bool do_render = !first_rendered || 
            ops.should_render == NULL ||
            ops.should_render(&ctx, instance);

        if (do_render) {
            term_clear_screen();

            Boundaries bounds;
            if (ops.render != NULL) {
                bounds = ops.render(&ctx, instance);
            } else {
                int center_y = (ctx.win_size.ws_row) / 2 + 1;
                bounds.start_y = center_y - 1;
                bounds.end_y = center_y + 1;
            }

            chrome = calculate_chrome(&ctx, bounds);
        }

        if (coords_in_rect(ctx.mouse, chrome.button_ok.rect)) {
            ctx.hovering_button = BTN_OK;
        } else if (coords_in_rect(ctx.mouse, chrome.button_exit.rect)) {
            ctx.hovering_button = BTN_EXIT;
        } else {
            ctx.hovering_button = BTN_NONE;
        }

        chrome_draw_ansi(ctx.title_text, chrome.title, HIGHLIGHT);
        chrome_draw_ansi(ctx.error_text, chrome.error, BOLD_RED);
        chrome_draw_ansi(ctx.question_text, chrome.question, HIGHLIGHT);
        
        chrome_draw_buttons(&ctx, &chrome);
        chrome_draw_sticky_lines(&ctx, &chrome);

        fflush(stdout);
        first_rendered = true;
    

        handle_input(&ctx, &ops, &chrome);
    }

    if (ctx.allow_exit && ctx.selected_button == BTN_EXIT) {
        return (ModalResult) { .action = ACTION_EXIT };
    }
    
    return (ModalResult) { .action = ACTION_OK };
}


void handle_input(ModalContext *ctx, ModalOps *ops, Chrome *chrome) {
    char c;

    KeyEvent key = read_key(&c);
    if (key.kind == KEY_MOUSE) {
        MousePayload m = key.payload.mouse;
        ctx->mouse.x = m.mouse_x;
        ctx->mouse.y = m.mouse_y;
    }

    if (ops->handle == NULL || !ops->handle(ctx, ctx->instance, &key, c)) {
        switch (key.kind) {
            case KEY_LEFT:
            case KEY_RIGHT:
            case KEY_TAB:
                ctx->selected_button = (ctx->selected_button + 1) % 2;
                break;

            case KEY_MOUSE: {
                bool dispatch_click = false;
                MousePayload m = key.payload.mouse;

                if (m.pressed && coords_in_rect(ctx->mouse, chrome->button_ok.rect)) {
                    ctx->selected_button = BTN_OK;
                    dispatch_click = true;
                } else if (m.pressed && ctx->allow_exit && coords_in_rect(ctx->mouse, chrome->button_exit.rect)) {
                    ctx->selected_button = BTN_EXIT;
                    dispatch_click = true;
                } /*else {
                    ctx->selected_button = BUTTON_NONE;
                }*/

                if (dispatch_click) {
                    if (ops->handle == NULL || !ops->handle(ctx, ctx->instance, &(KeyEvent) { .kind = KEY_ENTER }, 0)) {
                        /* KEY_ENTER handle */
                        if ((ctx->allow_exit && ctx->selected_button == BTN_EXIT) || ctx->selected_button == BTN_OK) {
                            ctx->loop = false;
                        }
                    }    
                }

                if (m.wheel && ops->handle != NULL) {
                    if (m.button == 64) {
                        ops->handle(ctx, ctx->instance, &(KeyEvent) { .kind = KEY_UP }, 0);
                    } else if (m.button == 65) {
                        ops->handle(ctx, ctx->instance, &(KeyEvent) { .kind = KEY_DOWN }, 0);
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
                    if (ops->confirm == NULL || ops->confirm(ctx, ctx->instance)) {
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



Chrome calculate_chrome(ModalContext *ctx, Boundaries bounds) {
    int button_ok_width = (int)ctx->ok_btn_text.len + 2 /* padding */;
    int button_exit_width = ctx->allow_exit ? (int)ctx->exit_btn_text.len + 2 /* padding */ : 0;

    // TODO: cache?
    int error_x = ((ctx->win_size.ws_col - (int)(ctx->error_text.len)) / 2) + 1;
    int error_y = bounds.end_y + 1;

    int question_x = ((ctx->win_size.ws_col - (int)ctx->question_text.len) / 2) + 1;

    int question_y = ctx->question_text.text == NULL 
        ? bounds.end_y
        : bounds.end_y + 2;

    // Sizes
    int buttons_width = button_ok_width + button_exit_width + (ctx->allow_exit ? 2 : 0); /* separator */

    // ansi starts coords at 1
    // we center the field
    int buttons_x = ((ctx->win_size.ws_col - (int)(buttons_width)) / 2) + 1;
    int buttons_y = question_y + 2;

    Chrome chrome = {
        .title = (Rect) {
            .x = ((ctx->win_size.ws_col - (int)(ctx->title_text.len + 2/*" %s "*/)) / 2) + 1,
            .y = bounds.start_y-2,
            .width = (int)ctx->title_text.len + 2/*" %s "*/,
            .height = 1
        },

        .error = (Rect) {
            .x = error_x,
            .y = error_y,
            .width = ctx->error_text.len,
            .height = 1
        },
        .question = (Rect) {
            .x = question_x,
            .y = question_y,
            .width = ctx->question_text.len,
            .height = 1
        },

        .button_ok = (ChromeButton) {
            .id = BTN_OK,
            .label = ctx->ok_btn_text.text,
            .rect = (Rect) {
                .x = buttons_x,
                .y = buttons_y,
                .width = button_ok_width,
                .height = 1
            },
        },

        .button_exit = (ChromeButton) {
            .id = BTN_EXIT,
            .label = ctx->exit_btn_text.text,
            .rect = (Rect) {
                .x = buttons_x + button_ok_width + 2 /* separator */,
                .y = buttons_y,
                .width = button_exit_width,
                .height = 1
            },
        },

        .sticky_lines_y = buttons_y + 1,
    };

    return chrome;
}

void chrome_draw_ansi(VisualText text, Rect at, char *ansi_fmt) {
    if (text.text != NULL) {
        term_set_cursor_pos(at.x, at.y);
        printf("%s %s " RESET, ansi_fmt, text.text);
    }
}


void chrome_draw_button(ModalContext *ctx, ChromeButton *button) {
    term_set_cursor_pos(button->rect.x, button->rect.y);
    printf("%s %s%s%s %s",
        (ctx->selected_button == button->id) ? HIGHLIGHT : RESET,
        (ctx->hovering_button == button->id) ? UNDERLINE : "",
        button->label,
        NO_UNDERLINE,
        RESET
    );
}

void chrome_draw_buttons(ModalContext *ctx, Chrome *chrome) {
    chrome_draw_button(ctx, &chrome->button_ok);

    if (ctx->allow_exit) {
        chrome_draw_button(ctx, &chrome->button_exit);
    }
}

void chrome_draw_sticky_lines(ModalContext *ctx, Chrome *chrome) {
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
    ctx->error_text.text = error_message;
    if (error_message != NULL) {
        ctx->error_text.len = error_message ? visible_line_len(error_message) : 0;
        ctx->last_error = get_time_millis();
    } else {
        ctx->error_text.len = 0;
        ctx->last_error = 0;
    }
}