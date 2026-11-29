#include "modal.h"
#include "display/display.h"
#include "display/term.h"
#include "display/term_event.h"
#include "util.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>


ModalResult execute_modal(
    ModalProperties *modal_props,
    void *data,
    const char *initial_error,
    render_modal_fn_t render_modal_fn,
    handle_modal_fn_t handle_modal_fn
) {
    assert(modal_props != NULL);

    ModalContext ctx = {
        .modal_props = modal_props,
        .win_size = { 0 },
        .loop = true,

        .data = data,
        .allow_exit = modal_props->exit_btn != NULL,

        .selected_button = BUTTON_OK,
        .hovering_button = BUTTON_NONE,

        .error_message = initial_error,
        .last_error = initial_error ? get_time_millis() : 0
    };

    const char *ok_btn_str  = modal_props->ok_btn ? modal_props->ok_btn : "OK";
    const char *exit_btn_str = modal_props->exit_btn ? modal_props->exit_btn : "";

    size_t title_len = modal_props->title ? strlen(modal_props->title) : 0;
    size_t sticky_lines = modal_props->sticky ? count_lines(modal_props->sticky) : 0;

    size_t ok_len = strlen(ok_btn_str);
    size_t exit_len = strlen(exit_btn_str);

    int mouse_x = -1, mouse_y = -1;


    // Sizes
    int ok_width = (int)ok_len + 2 /* padding */;
    int exit_width = ctx.allow_exit ? (int)exit_len + 2 /* padding */ : 0;
    int buttons_width = ok_width + exit_width + (ctx.allow_exit ? 2 : 0); /* separator */

    char c;
    while (ctx.loop) {
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &ctx.win_size);

        if (ctx.error_message) {
            // show errors during 1.5s
            if (get_time_millis() - ctx.last_error > 1500) {
                ctx.error_message = NULL;
            }
        }

        term_clear_screen();

        Boundaries content;
        if (render_modal_fn != NULL) {
            content = render_modal_fn(&ctx);
        } else {
            int center_y = (ctx.win_size.ws_row) / 2 + 1;
            content.start_y = center_y - 1;
            content.end_y = center_y + 1;
        }

        // ansi starts coords at 1
        // we center the field
        int title_x = ((ctx.win_size.ws_col - (int)(title_len + 2/*" %s "*/)) / 2) + 1;
        int title_y = content.start_y-2;        

        int buttons_x = ((ctx.win_size.ws_col - (int)(buttons_width)) / 2) + 1;
        int buttons_y = content.end_y+2;

        int ok_x = buttons_x;
        int exit_x = buttons_x + ok_width + 2 /* separator */;

        

        if (mouse_y == buttons_y) {
            if (mouse_x >= ok_x && mouse_x < ok_x + ok_width) {
                ctx.hovering_button = BUTTON_OK;
            } else if (ctx.allow_exit && mouse_x >= exit_x && mouse_x < exit_x + exit_width) {
                ctx.hovering_button = BUTTON_EXIT;
            } else {
                ctx.hovering_button = BUTTON_NONE;
            }
        } else {
            ctx.hovering_button = BUTTON_NONE;
        }


        if (modal_props->title) {
            term_set_cursor_pos(title_x, title_y);
            printf(HIGHLIGHT " %s " RESET, modal_props->title);
        }

        term_set_cursor_pos(buttons_x, buttons_y);
        printf("%s %s%s%s %s  %s %s%s%s %s",
            (ctx.selected_button == BUTTON_OK || !ctx.allow_exit) ? HIGHLIGHT : RESET,
            (ctx.hovering_button == BUTTON_OK) ? UNDERLINE : "",
            ok_btn_str,
            NO_UNDERLINE,
            RESET,
            (ctx.selected_button == BUTTON_EXIT && ctx.allow_exit) ? HIGHLIGHT : RESET,
            (ctx.hovering_button == BUTTON_EXIT) ? UNDERLINE : "",
            exit_btn_str,
            NO_UNDERLINE,
            RESET
        );

        
        size_t off = 0;
        for (size_t i = 0; i < sticky_lines; i++) {
            size_t len = line_len(&modal_props->sticky[off]);
            size_t visible_len = visible_line_len(&modal_props->sticky[off]);

            
            int center_x = ((ctx.win_size.ws_col - (int)visible_len) / 2) + 1;
            
            if (center_x < 1) {
                center_x = 1;
            }

            term_set_cursor_pos(center_x, buttons_y + 1 + (int)i);
            printf("%.*s", (int)len, &modal_props->sticky[off]);
            off += len + 1;
        }


        fflush(stdout);

        KeyEvent key = read_key(&c);
        if (key.kind == KEY_MOUSE) {
            MousePayload m = key.payload.mouse;
            ctx.mouse_x = m.mouse_x;
            ctx.mouse_y = m.mouse_y;
        }

        if (handle_modal_fn == NULL || !handle_modal_fn(&ctx, &key, c)) {
            switch (key.kind) {
                case KEY_LEFT:
                case KEY_RIGHT:
                case KEY_TAB:
                    ctx.selected_button = (ctx.selected_button + 1) % 2;
                    break;

                case KEY_MOUSE: {
                    bool dispatch_click = false;
                    MousePayload m = key.payload.mouse;
                    mouse_x = m.mouse_x;
                    mouse_y = m.mouse_y;
                    if (m.pressed && m.button == 0 && mouse_y == buttons_y) {
                        if (mouse_x >= ok_x && mouse_x < ok_x + ok_width) {
                            ctx.selected_button = BUTTON_OK;
                            dispatch_click = true;
                        } else if (ctx.allow_exit && (mouse_x >= exit_x && mouse_x < exit_x + exit_width)) {
                            ctx.selected_button = BUTTON_EXIT;
                            dispatch_click = true;
                        }
                    }

                    if (dispatch_click) {
                        if (handle_modal_fn == NULL || !handle_modal_fn(&ctx, &(KeyEvent) { .kind = KEY_ENTER }, 0)) {
                            /* KEY_ENTER handle */
                            if ((ctx.allow_exit && ctx.selected_button == BUTTON_EXIT) || ctx.selected_button == BUTTON_OK) {
                                ctx.loop = false;
                            }
                        }
                        
                    }

                    if (m.wheel && handle_modal_fn != NULL) {
                        if (m.button == 64) {
                            handle_modal_fn(&ctx, &(KeyEvent) { .kind = KEY_UP }, 0);
                        } else if (m.button == 65) {
                            handle_modal_fn(&ctx, &(KeyEvent) { .kind = KEY_DOWN }, 0);
                        }
                    }
                    break;
                }

                case KEY_ENTER: {
                    if ((ctx.allow_exit && ctx.selected_button == BUTTON_EXIT) || ctx.selected_button == BUTTON_OK) {
                        ctx.loop = false;
                    }
                    
                    break;
                }

                case KEY_CTRL_C: {
                    if (ctx.allow_exit)
                        return (ModalResult) { .action = ACTION_EXIT };
                    break;
                }

                default:
                    break;
            }
        }
    }

    if (ctx.allow_exit && ctx.selected_button == BUTTON_EXIT) {
        return (ModalResult) { .action = ACTION_EXIT };
    }
    
    return (ModalResult) { .action = ACTION_OK };
}





