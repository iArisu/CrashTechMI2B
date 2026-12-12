#include "display/modals/modals.h"

#include <assert.h>


#include "display/term.h"
#include "utils/util.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>



/* ========= PRIVATE DEFINITIONS ========= */

typedef struct LastRender_s {
    struct winsize win_size;
    size_t scroll_offset;
} LastRender;

typedef struct ShowMessageModal_s {
    bool is_dynamic;

    char *message_cached;

    size_t line_count;
    size_t scroll_offset;

    LastRender last_render;

    union { // depending on is_dynamic
        render_message_sta_fn_t render_static;
        render_message_dyn_fn_t render_dynamic;
    };
    void *render_message_instance;

    size_t max_visible_lines;
    double last_tick_time;
    unsigned char tick_polar; // alternates between 1 and 0 every second to create a blinking effect
} ShowMessageModal;

static bool should_render_show_message(void *instance, const struct winsize *win_size, const Coords *mouse);
static Boundaries render_show_message(void *instance, const struct winsize *win_size, const Coords *mouse);
static bool handle_show_message(void *instance, const KeyEvent *event, ModalContext *ctx);



/* ========= PUBLIC IMPLEMENTATION ========= */

ModalResult show_message_dynamic(
    const ModalProperties *props,
    void *instance,
    const render_message_dyn_fn_t render_message
) {
    ShowMessageModal data = {
        .is_dynamic = true,
        .render_dynamic = render_message,
        .render_message_instance = instance,
        .message_cached = NULL,
        .line_count = 0,
        .scroll_offset = 0, 
        .last_render = { .win_size = { 0 } },
        .max_visible_lines = 0,
        .last_tick_time = 0.0,
        .tick_polar = 0
    };

    ModalOps ops = {
        .instance = &data,
        .render = &render_show_message, 
        .handle = &handle_show_message,
        .should_render = &should_render_show_message
    };

    ModalResult result = execute_modal(props, &ops);
    
    if (data.message_cached != NULL) {
        free(data.message_cached);
    }

    return result;
}

ModalResult show_message_static(
    const ModalProperties *props,
    void *instance,
    const render_message_sta_fn_t render_message
) {
    ShowMessageModal data = {
        .is_dynamic = false,
        .render_static = render_message,
        .render_message_instance = instance,
        .message_cached = NULL,
        .line_count = 0,
        .scroll_offset = 0,
        .last_render = { .win_size = { 0 } },
        .max_visible_lines = 0,
        .last_tick_time = 0.0,
        .tick_polar = 0
    };

    const ModalOps ops = {
        .instance = &data,
        .render = &render_show_message,
        .handle = &handle_show_message
    };

    const ModalResult result = execute_modal(props, &ops);
    if (data.message_cached != NULL) {
        free(data.message_cached);
    }
    return result;
}




/* ========= PRIVATE IMPLEMENTATION ========= */


static bool should_render_show_message(void *instance, const struct winsize *win_size, const Coords *mouse) {
    assert(instance != NULL);
    assert(win_size != NULL);
    assert(mouse != NULL);

    const ShowMessageModal *data = instance;

    if (data->message_cached == NULL || get_time_millis() - data->last_tick_time > 2000.0) {
        return true;
    }

    const LastRender last_render = data->last_render;

    const bool did_hit_cache =
        win_size_equal(win_size, &last_render.win_size) &&
        data->scroll_offset == last_render.scroll_offset;
    
    return !did_hit_cache;
}

static Boundaries render_show_message(void *instance, const struct winsize *win_size, const Coords *mouse) {
    assert(instance != NULL);
    assert(win_size != NULL);
    assert(mouse != NULL);

    ShowMessageModal *data = instance;

    size_t max_visible_lines = data->max_visible_lines = 
        (win_size->ws_row < 13) ? 1 : (size_t)(win_size->ws_row - 12);

    double current_time = get_time_millis();
    if (current_time - data->last_tick_time > 1000.0) {
        data->tick_polar ^= 1; // toggle between 0 and 1
        data->last_tick_time = current_time;
    }
    

    const char *message = data->message_cached;
    if (data->is_dynamic || data->message_cached == NULL) {
        // either message is dynamic or never rendered

        if (data->message_cached != NULL) {
            // was dynamic
            free(data->message_cached);
        }

        size_t bufsize;
        char *buf = NULL;
        FILE *fmtstream = open_memstream(&buf, &bufsize);
        if (fmtstream == NULL) {
            fprintf(stderr, "render_show_message: open_memstream a échoué.\n");
            exit(EXIT_FAILURE);
        }

        if (data->is_dynamic) {
            data->render_dynamic(data->render_message_instance, win_size, fmtstream);
        } else {
            data->render_static(data->render_message_instance, fmtstream);
        }
        
        fflush(fmtstream);

        if (fclose(fmtstream) != 0) {
            fprintf(stderr, "render_show_message: fclose a échoué.\n");
            exit(EXIT_FAILURE);
        }

        message = data->message_cached = (buf ? buf : "(null)");
        data->line_count = count_lines(message);
    }


    const bool is_scrollable = data->line_count > max_visible_lines;
    const size_t visible_lines = is_scrollable ? max_visible_lines : data->line_count;


    // ansi starts coords at 1
    // we center the field
    int center_y = win_center_y(win_size, (int)visible_lines);
    if (center_y < 2) {
        center_y = 2;
    }

    int bottom_y = center_y + (int)visible_lines - 1;

    
    // Top scroll indicator
    if (is_scrollable) {
        const char *up_indicator = data->scroll_offset ? (
            data->tick_polar % 2 ? "▲" : "▵"
        ) : " ";
        const int ind_x = win_center_x(win_size, 1);
        term_set_cursor_pos(ind_x, center_y - 1);
        printf("%s", up_indicator);
    }

    // advance to the first visible line
    size_t off = 0;
    for (size_t i = 0; i < data->scroll_offset; i++) {
        off += line_len(&message[off]) + 1;
    }

    const bool center = !data->is_dynamic;
    for (size_t i = 0; i < visible_lines; i++) {
        const size_t len = line_len(&message[off]);

        if (center) {
            const int visible_len = (int)visible_line_len(&message[off]);

            const int center_x = max(win_center_x(win_size, visible_len), 1);
            term_set_cursor_pos(center_x, center_y + (int)i);
        } else {
            term_set_cursor_pos(1, center_y + (int)i);
        }
        printf("%.*s", (int)len, &message[off]);
        off += len + 1;
    }



    // Bottom scroll indicator
    if (is_scrollable) {
        const char *down_indicator = (data->scroll_offset + visible_lines < data->line_count) ? (
            data->tick_polar % 2 ? "▼" : "▿"
        ) : " ";
        int ind_x = win_center_x(win_size, 1);
        term_set_cursor_pos(ind_x, bottom_y + 1);
        printf("%s", down_indicator);
    }

    data->last_render.win_size = *win_size;
    data->last_render.scroll_offset = data->scroll_offset;

    return (Boundaries) {
        .start_y = is_scrollable ? center_y - 1 : center_y,
        .end_y = is_scrollable ? bottom_y + 1 : bottom_y
    };
}


static bool handle_show_message(void *instance, const KeyEvent *event, ModalContext *ctx) {
    assert(instance != NULL);
    assert(event != NULL);
    assert(ctx != NULL);
    ShowMessageModal *data = instance;

    const size_t max_visible_lines = data->max_visible_lines;

    if (data->line_count <= max_visible_lines) {
        return false;
    }

    const size_t max_offset = data->line_count - max_visible_lines;
    size_t page_increment = max_visible_lines > 2 ?
        max_visible_lines - 2 : 
        max_visible_lines - 1; /* max_visible_lines >= 1 */
        
    if (page_increment == 0) {
        page_increment = 1;
    }

    switch (event->kind) {
        case KEY_PAGE_UP:
            if (data->scroll_offset >= page_increment) {
                data->scroll_offset -= page_increment;
            } else {
                data->scroll_offset = 0;
            }
            return true;

        case KEY_PAGE_DOWN:
            if (data->scroll_offset + page_increment <= max_offset) {
                data->scroll_offset += page_increment;
            } else {
                data->scroll_offset = max_offset;
            }
            return true;

        case KEY_UP:
            if (data->scroll_offset > 0) {
                data->scroll_offset--;
            }
            return true;

        case KEY_DOWN:
            if (data->scroll_offset < max_offset) {
                data->scroll_offset++;
            }
            return true;

        default:
            break;
    }

    return false;
}