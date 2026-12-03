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





void handle_input(ModalContext *ctx, Chrome *chrome);

Chrome calculate_chrome(ModalContext *ctx, Boundaries bounds) {
    int button_ok_width = (int)ctx->ok_len + 2 /* padding */;
    int button_exit_width = ctx->allow_exit ? (int)ctx->exit_len + 2 /* padding */ : 0;

    // TODO: cache?
    size_t error_len = ctx->error_message ? visible_line_len(ctx->error_message) : 0;
    int error_x = ((ctx->win_size.ws_col - (int)(error_len)) / 2) + 1;
    int error_y = bounds.end_y + 1;

    int question_x = ((ctx->win_size.ws_col - (int)(ctx->question_len)) / 2) + 1;
    int question_y = ctx->question_str == NULL ? bounds.end_y : bounds.end_y + 2;

    // Sizes
    int buttons_width = button_ok_width + button_exit_width + (ctx->allow_exit ? 2 : 0); /* separator */

    // ansi starts coords at 1
    // we center the field
    int buttons_x = ((ctx->win_size.ws_col - (int)(buttons_width)) / 2) + 1;
    int buttons_y = question_y + 2;

    Chrome chrome = {
        .title = (Rect) {
            .x = ((ctx->win_size.ws_col - (int)(ctx->title_len + 2/*" %s "*/)) / 2) + 1,
            .y = bounds.start_y-2,
            .width = (int)ctx->title_len + 2/*" %s "*/,
            .height = 1
        },

        .error = (Rect) {
            .x = error_x,
            .y = error_y,
            .width = error_len,
            .height = 1
        },
        .question = (Rect) {
            .x = question_x,
            .y = question_y,
            .width = ctx->question_len,
            .height = 1
        },

        .button_ok = (ChromeButton) {
            .id = BUTTON_OK,
            .label = ctx->ok_btn_str,
            .rect = (Rect) {
                .x = buttons_x,
                .y = buttons_y,
                .width = button_ok_width,
                .height = 1
            },
        },

        .button_exit = (ChromeButton) {
            .id = BUTTON_EXIT,
            .label = ctx->exit_btn_str,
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

void chrome_draw_title(ModalContext *ctx, Chrome *chrome) {
    if (ctx->title) {
        term_set_cursor_pos(chrome->title.x, chrome->title.y);
        printf(HIGHLIGHT " %s " RESET, ctx->title);
    }
}

void chrome_draw_question(ModalContext *ctx, Chrome *chrome) {
    if (ctx->question_str != NULL) {
        term_set_cursor_pos(chrome->question.x, chrome->question.y);
        printf(HIGHLIGHT " %s " RESET, ctx->question_str);
    }
}

void chrome_draw_error(ModalContext *ctx, Chrome *chrome) {
    if (ctx->error_message != NULL) {
        term_set_cursor_pos(chrome->error.x, chrome->error.y);
        printf(BOLD_RED " %s " RESET, ctx->error_message);
    }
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

bool win_size_equal(struct winsize a, struct winsize b) {
    return (a.ws_col == b.ws_col) &&
            (a.ws_row == b.ws_row) && 
            (a.ws_xpixel && b.ws_xpixel) && 
            (a.ws_ypixel && b.ws_ypixel);
}

ModalResult execute_modal(
    ModalProperties modal_props,
    ModalOps ops
) {
    const char *question = modal_props.question;
    const char *ok_btn_str  = modal_props.ok_btn ? modal_props.ok_btn : "OK";
    const char *exit_btn_str = modal_props.exit_btn ? modal_props.exit_btn : "";

    size_t title_len = modal_props.title ? strlen(modal_props.title) : 0;
    size_t sticky_lines = modal_props.sticky ? count_lines(modal_props.sticky) : 0;

    size_t question_len = question == NULL ? 0 : strlen(question);
    size_t ok_len = strlen(ok_btn_str);
    size_t exit_len = strlen(exit_btn_str);


    ModalContext ctx = {
        .win_size = { 0 },
        .loop = true,

        .ops = ops,
        .allow_exit = modal_props.exit_btn != NULL,

        .selected_button = BUTTON_OK,
        .hovering_button = BUTTON_NONE,

        .error_message = NULL,
        .last_error = 0,
        

        .question_str = question,
        .ok_btn_str  = ok_btn_str,
        .exit_btn_str = exit_btn_str,

        .title = modal_props.title,
        .title_len = title_len,

        .sticky_lines = modal_props.sticky,
        .sticky_lines_count = sticky_lines,

        .question_len = question_len,
        .ok_len = ok_len,
        .exit_len = exit_len,
    };

    Chrome chrome;
    bool first_rendered = false;
    while (ctx.loop) {
        struct winsize prev = ctx.win_size;
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &ctx.win_size);

        bool has_changed = false;
    
        if (ctx.error_message != NULL) {
            // show errors during 1.5s
            if (get_time_millis() - ctx.last_error > 1500) {
                ctx.error_message = NULL;
                has_changed = true;
            }
        }

        if (!has_changed) {
            has_changed = win_size_equal(prev, ctx.win_size);
        }

        if (!first_rendered || has_changed) {
            term_clear_screen();

            Boundaries bounds;
            if (ops.render != NULL) {
                bounds = ops.render(&ctx);
            } else {
                int center_y = (ctx.win_size.ws_row) / 2 + 1;
                bounds.start_y = center_y - 1;
                bounds.end_y = center_y + 1;
            }

            chrome = calculate_chrome(&ctx, bounds);

            if (coords_in_rect(ctx.mouse, chrome.button_ok.rect)) {
                ctx.hovering_button = BUTTON_OK;
            } else if (coords_in_rect(ctx.mouse, chrome.button_exit.rect)) {
                ctx.hovering_button = BUTTON_EXIT;
            } else {
                ctx.hovering_button = BUTTON_NONE;
            }

            chrome_draw_title(&ctx, &chrome);
            chrome_draw_error(&ctx, &chrome);
            chrome_draw_question(&ctx, &chrome);
            chrome_draw_buttons(&ctx, &chrome);
            chrome_draw_sticky_lines(&ctx, &chrome);

            fflush(stdout);
            first_rendered = true;
        }

        handle_input(&ctx, &chrome);
    }

    if (ctx.allow_exit && ctx.selected_button == BUTTON_EXIT) {
        return (ModalResult) { .action = ACTION_EXIT };
    }
    
    return (ModalResult) { .action = ACTION_OK };
}


void handle_input(ModalContext *ctx, Chrome *chrome) {
    char c;

    KeyEvent key = read_key(&c);
    if (key.kind == KEY_MOUSE) {
        MousePayload m = key.payload.mouse;
        ctx->mouse.x = m.mouse_x;
        ctx->mouse.y = m.mouse_y;
    }

    if (ctx->ops.handle == NULL || !ctx->ops.handle(ctx, &key, c)) {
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
                    ctx->selected_button = BUTTON_OK;
                    dispatch_click = true;
                } else if (m.pressed && ctx->allow_exit && coords_in_rect(ctx->mouse, chrome->button_exit.rect)) {
                    ctx->selected_button = BUTTON_EXIT;
                    dispatch_click = true;
                } /*else {
                    ctx->selected_button = BUTTON_NONE;
                }*/

                if (dispatch_click) {
                    if (ctx->ops.handle == NULL || !ctx->ops.handle(ctx, &(KeyEvent) { .kind = KEY_ENTER }, 0)) {
                        /* KEY_ENTER handle */
                        if ((ctx->allow_exit && ctx->selected_button == BUTTON_EXIT) || ctx->selected_button == BUTTON_OK) {
                            ctx->loop = false;
                        }
                    }    
                }

                if (m.wheel && ctx->ops.handle != NULL) {
                    if (m.button == 64) {
                        ctx->ops.handle(ctx, &(KeyEvent) { .kind = KEY_UP }, 0);
                    } else if (m.button == 65) {
                        ctx->ops.handle(ctx, &(KeyEvent) { .kind = KEY_DOWN }, 0);
                    }
                }
                break;
            }

            case KEY_ENTER: {
                if (ctx->allow_exit && ctx->selected_button == BUTTON_EXIT) {
                    ctx->loop = false;
                }

                if (ctx->selected_button == BUTTON_OK) {
                    if (ctx->ops.confirm == NULL) {
                        ctx->loop = false;
                    } else {
                        const char *err = ctx->ops.confirm(ctx);
                        if (err != NULL) {
                            // confirm returns error char* to cancel and show an error,
                            // NULL to let pass
                            ctx->error_message = err;
                            ctx->last_error = get_time_millis();
                        } else {
                            ctx->loop = false;
                        }
                    }
                }
                
                break;
            }

            case KEY_CTRL_C: {
                if (ctx->allow_exit) {
                    ctx->selected_button = BUTTON_EXIT;
                    ctx->loop = false;
                }
                break;
            }

            default:
                break;
        }
    }
}