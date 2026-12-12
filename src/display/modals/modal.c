#include "modal.h"

#include <assert.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "display/term.h"
#include "display/term_event.h"
#include "display/ansi_codes.h"
#include "utils/util.h"



/* ========= PRIVATE DEFINITIONS ========= */


/**
 * Represent's the modal state.
 * opaque.
 */
typedef struct ModalContext_s {
    struct winsize win_size;
    bool loop;

    Coords mouse;

    bool allow_exit;
    ButtonId selected_button;
    ButtonId hovering_button;
    double last_error;

    VisualText title, question, error;
    VisualText ok_btn, exit_btn;

    const char *sticky_lines;
    size_t sticky_lines_count;
} ModalContext;

/**
 * Represents a modal's chrome button.
 * Can either be BTN_OK or BTN_EXIT.
 * BTN_NONE is forbidden as id.
 */
typedef struct ChromeButton_s {
    const char *label;
    Rect rect;
    ButtonId id;
} ChromeButton;

/**
 * Represents the modal's chrome (or skeleton).
 * It has every bound computed off the modal's
 * content returned boundaries. It's the sole
 * source of truth for interactive elements.
 */
typedef struct Chrome_s {
    Rect title;
    Rect error;
    Rect question;
    ChromeButton button_ok, button_exit;

    int sticky_lines_y;
} Chrome;



/**
 * Compute the modal's chrome from the given inputs.
 * @pre @p ctx non-null
 *
 * @param ctx The modal's context (window size, text lengths, etc.)
 * @param bounds The rendered modal's content's size (foreign).
 * @return The computed chrome.
 */
static Chrome chrome_compute(const ModalContext *ctx, Boundaries bounds);

/**
 * Draws a given button in the modal.
 * @pre @p ctx non-null
 * @pre @p button non-null
 *
 * @param ctx The modal's context (selected button, hovered one, etc.)
 * @param button The button to draw.
 */
static void chrome_draw_button(const ModalContext *ctx, const ChromeButton *button);

/**
 * Draws the sticky lines at the bottom of the modal.
 * @pre @p ctx non-null
 *
 * @param ctx The modal's context (window size, sticky buffer, etc.)
 * @param sticky_lines_y The start y index where to draw the lines
 * (obtained from the chrome).
 */
static void chrome_draw_sticky_lines(const ModalContext *ctx, int sticky_lines_y);


/**
 * Polls, handles and dispatches typed keys (read from stdin).
 * @pre @p ctx non-null
 * @pre @p ops non-null
 * @pre @p chrome non-null
 *
 * @param ctx The modal context.
 * @param ops The modal's content's handlers.
 * @param chrome The chrome (used to make the skeleton interactive).
 */
static void handle_input(ModalContext *ctx, const ModalOps *ops, const Chrome *chrome);



/* ========= PUBLIC IMPLEMENTATION ========= */

ModalResult execute_modal(
    const ModalProperties *props,
    const ModalOps *ops
) {
    if (ops == NULL || props == NULL) return ACTION_EXIT;

    // Exit is allowed if, and only if, the string passed as
    // exit button is non-NULL.
    const bool allow_exit = props->exit != NULL;

    const char *sticky = props->sticky;
    const size_t sticky_lines = sticky ? count_lines(sticky) : 0;

    ModalContext ctx = {
        .win_size = { 0 },
        .loop = true,

        .mouse = { .x = -1, .y = -1 },

        .allow_exit = allow_exit,

        .selected_button = BTN_OK,
        .hovering_button = BTN_NONE,

        .last_error = 0,

        .title = vtext(props->title),
        .error = vtext(NULL),
        .question = vtext(props->question),
        .ok_btn = vtext(props->ok ? props->ok : "OK"),
        .exit_btn = vtext(props->exit),

        .sticky_lines = sticky,
        .sticky_lines_count = sticky_lines,
    };

    Chrome chrome;
    
    bool content_first_rendered = false;
    
    while (ctx.loop) {
        // 1. poll the terminal size
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &ctx.win_size);

        // 2. render the modal's content
        const bool needs_to_render_content = !content_first_rendered
            || ops->should_render == NULL
            || ops->should_render(ops->instance, &ctx.win_size, &ctx.mouse);

        if (needs_to_render_content) {
            term_clear_screen();

            Boundaries bounds;
            if (ops->render != NULL) {
                bounds = ops->render(ops->instance, &ctx.win_size, &ctx.mouse);
            } else {
                // mock align on empty bounds
                const int center_y = win_center_y(&ctx.win_size, 0);
                bounds.start_y = center_y - 1;
                bounds.end_y = center_y + 1;
            }

            chrome = chrome_compute(&ctx, bounds);
            content_first_rendered = true;
        }


        // 3. tick modal elements

        // tick errors
        if (ctx.error.text != NULL) {
            // show errors during 1.5s
            if (get_time_millis() - ctx.last_error > 1500) {
                ctx.error.text = NULL;
            }
        }

        // tick mouse hover
        // computed here to catch movements earlier than handle_input
        if (coords_in_rect(&ctx.mouse, &chrome.button_ok.rect)) {
            ctx.hovering_button = BTN_OK;
        } else if (coords_in_rect(&ctx.mouse, &chrome.button_exit.rect)) {
            ctx.hovering_button = BTN_EXIT;
        } else {
            ctx.hovering_button = BTN_NONE;
        }

        // 4. render the modal's skeleton
        visual_text_draw(&ctx.title, &chrome.title, TEXT_HIGHLIGHT);
        visual_text_draw(&ctx.error, &chrome.error, TEXT_BOLD_RED);
        visual_text_draw(&ctx.question, &chrome.question, TEXT_HIGHLIGHT);

        chrome_draw_button(&ctx, &chrome.button_ok);
        if (ctx.allow_exit) {
            chrome_draw_button(&ctx, &chrome.button_exit);
        }
        chrome_draw_sticky_lines(&ctx, chrome.sticky_lines_y);

        fflush(stdout);


        // 5. handle interactions
        handle_input(&ctx, ops, &chrome);
    }

    // check if loop interruption was an exit
    if (ctx.allow_exit && ctx.selected_button == BTN_EXIT) {
        return ACTION_EXIT;
    }
    
    return ACTION_OK;
}

void modal_get_mouse(const ModalContext *ctx, Coords *coords_out) {
    if (ctx == NULL || coords_out == NULL) return;
    *coords_out = ctx->mouse;
}

void modal_get_win_size(const ModalContext *ctx, struct winsize *win_size_out) {
    if (ctx == NULL || win_size_out == NULL) return;
    *win_size_out = ctx->win_size;
}

void modal_set_error(ModalContext *ctx, const char *error_message) {
    if (ctx == NULL) return;

    ctx->error.text = error_message;
    if (error_message != NULL) {
        // reset the timer
        ctx->error.len = (int)visible_line_len(error_message);
        ctx->last_error = get_time_millis();
    } else {
        // clear cached values
        ctx->error.len = 0;
        ctx->last_error = 0;
    }
}




/* ========= PRIVATE IMPLEMENTATION ========= */


static Chrome chrome_compute(const ModalContext *ctx, const Boundaries bounds) {
    assert(ctx != NULL);

    const int button_ok_width = ctx->ok_btn.len + 2 /* padding */;
    const int button_exit_width = ctx->allow_exit ? ctx->exit_btn.len + 2 /* padding */ : 0;

    const int error_x = win_center_x(&ctx->win_size, ctx->error.len);
    const int error_y = bounds.end_y + 1;

    const int question_x = win_center_x(&ctx->win_size, ctx->question.len);
    const int question_y = ctx->question.text != NULL
        ? bounds.end_y + 2
        : bounds.end_y;

    const int buttons_width = button_ok_width + button_exit_width + (ctx->allow_exit ? 2 : 0); /* separator */

    const int sticky_y = ctx->sticky_lines_count > 0
        ? question_y + 2
        : question_y;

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
    assert(ctx != NULL);
    assert(button != NULL);

    if (button->id == BTN_NONE) return;

    term_set_cursor_pos(button->rect.x, button->rect.y);
    printf("%s %s%s%s %s",
        ctx->selected_button == button->id ? TEXT_HIGHLIGHT : ANSI_RESET,
        ctx->hovering_button == button->id ? TEXT_UNDERLINE : "",
        button->label,
        TEXT_NO_UNDERLINE,
        ANSI_RESET
    );
}

static void chrome_draw_sticky_lines(const ModalContext *ctx, const int sticky_lines_y) {
    assert(ctx != NULL);

    // Since the "lines" is a single char *chunk with '\0' acting
    // as terminator and '\n' as line separator, we need to manually
    // iterate over it.

    int off = 0;
    for (size_t i = 0; i < ctx->sticky_lines_count; i++) {
        const int len = (int)line_len(&ctx->sticky_lines[off]);
        const int visible_len = (int)visible_line_len(&ctx->sticky_lines[off]);
        const int center_x = max(win_center_x(&ctx->win_size, visible_len), 1);

        term_set_cursor_pos(center_x, sticky_lines_y + (int)i);

        // print exactly len chars
        printf("%.*s", len, &ctx->sticky_lines[off]);

        off += len + 1; // consume line + character '\n'
    }
}

static void handle_input(ModalContext *ctx, const ModalOps *ops, const Chrome *chrome) {
    assert(ctx != NULL);
    assert(ops != NULL);
    assert(chrome != NULL);

    KeyEvent key;
    read_key(&key);

    // special case, handle mouse anyway to track it's  (x,y) position
    if (key.kind == KEY_MOUSE) {
        const MousePayload m = key.payload.mouse;
        ctx->mouse = m.coords;
    }

    // ops->handle: returns true to capture the event (and override default behavior)
    if (ops->handle == NULL || !ops->handle(ops->instance, &key, ctx)) {
        switch (key.kind) {
            case KEY_LEFT:
            case KEY_RIGHT:
            case KEY_TAB: {
                // Changes the focused button.
                // Works since BTN_OK and BTN_EXIT are, respectively, 0 and 1.
                ctx->selected_button = (ctx->selected_button == BTN_OK) ? BTN_EXIT : BTN_OK;
                break;
            }

            case KEY_MOUSE: {
                const MousePayload m = key.payload.mouse;

                // handle button click
                if (m.pressed) {
                    if (coords_in_rect(&ctx->mouse, &chrome->button_ok.rect)) {
                        ctx->selected_button = BTN_OK;

                        // ops->confirm: returns true to accept, false to cancel OK (and show error?).
                        if (ops->confirm == NULL || ops->confirm(ops->instance, ctx)) {
                            // returned true, accept close modal
                            ctx->loop = false;
                        }
                    } else if (ctx->allow_exit && coords_in_rect(&ctx->mouse, &chrome->button_exit.rect)) {
                        ctx->selected_button = BTN_EXIT;
                        ctx->loop = false;
                    }
                } else if (m.wheel) {
                    if (ops->handle != NULL) {
                        if (m.button == 64) {
                            ops->handle(ops->instance, &(KeyEvent) { .kind = KEY_UP }, ctx);
                        } else if (m.button == 65) {
                            ops->handle(ops->instance, &(KeyEvent) { .kind = KEY_DOWN }, ctx);
                        }
                    }
                }
                break;
            }

            case KEY_ENTER: {
                if (ctx->selected_button == BTN_EXIT && ctx->allow_exit) {
                    ctx->loop = false;
                }

                if (ctx->selected_button == BTN_OK) {
                    // confirm returns false to cancel and (possibly show an error)
                    if (ops->confirm == NULL || ops->confirm(ops->instance, ctx)) {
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