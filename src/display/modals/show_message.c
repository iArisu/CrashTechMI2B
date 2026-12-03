#include "show_message.h"
#include "display/display.h"
#include "display/modals/modal.h"
#include "display/term.h"
#include "display/term_event.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>


typedef struct ShowMessageRenderData_s {
    struct winsize win_size;

    size_t line_count;
    size_t scroll_offset;
    size_t max_visible_lines;
} ShowMessageRenderData;

typedef struct ShowMessageModal_s {
    const char *message_static;
    char *message_cached;

    ShowMessageRenderData data, last_render;

    void *render_message_instance;
    render_message_fn_t render_message_fn;
    bool pure_render;
} ShowMessageModal;

Boundaries render_show_message(ModalContext *ctx);
bool handle_show_message(ModalContext *ctx, KeyEvent *event, char c);


ModalResult show_message(
    ModalProperties modal_props,
    void *instance,
    render_message_fn_t render_message,
    bool pure_render
) {
    ShowMessageModal data = {
        .message_static = NULL,
        .render_message_fn = render_message,
        .render_message_instance = instance,
        .message_cached = NULL,
        .pure_render = pure_render,
        .data = {
            .win_size = {},
            .line_count = 0,
            .scroll_offset = 0
        },
        .last_render = {}
    };

    ModalOps ops = {
        .data = &data,
        .render = &render_show_message, 
        .handle = &handle_show_message,
        .confirm = NULL
    };

    return execute_modal(modal_props, ops);
}

ModalResult show_message_static(
    ModalProperties modal_props,
    char *message
) {
    ShowMessageModal data = {
        .message_static = message ? message : "(null)",
        .render_message_fn = NULL,
        .render_message_instance = NULL,
        .message_cached = NULL,
        .pure_render = true,
        .data = {
            .win_size = {},
            .line_count = 0,
            .scroll_offset = 0
        },
        .last_render = {}
    };

    ModalOps ops = {
        .data = &data,
        .render = &render_show_message,
        .handle = &handle_show_message,
        .confirm = NULL
    };

    ModalResult result = execute_modal(modal_props, ops);
    if (data.message_cached != NULL) {
        free(data.message_cached);
    }
    return result;
}

bool did_hit_cache(ShowMessageModal *data) {
    return  win_size_equal(data->data.win_size, data->last_render.win_size) &&
            data->data.line_count == data->last_render.line_count && 
            data->data.scroll_offset == data->last_render.scroll_offset && 
            data->data.max_visible_lines == data->last_render.max_visible_lines;
}

Boundaries render_show_message(ModalContext *ctx) {
    struct winsize w = ctx->win_size;
    ShowMessageModal *data = ctx->ops.data;

    data->data.win_size = w;
    data->data.max_visible_lines = w.ws_row - 10;


    bool cache_hit = false;
    const char *message = data->message_static;
    if (data->message_static == NULL) {
        if (data->render_message_fn != NULL) {
            if (!data->pure_render || data->message_cached == NULL || !did_hit_cache(data)) {
                if (data->message_cached != NULL) {
                    free(data->message_cached);
                }

                size_t bufsize;
                char *buf = NULL;
                FILE *fmtstream = open_memstream(&buf, &bufsize);
                if (fmtstream == NULL) {
                    fprintf(stderr, "render_show_message: open_memstream a échoué.\n");
                    exit(EXIT_FAILURE);
                }

                data->render_message_fn(ctx, data->render_message_instance, fmtstream);
                fflush(fmtstream);

                if (fclose(fmtstream) != 0) {
                    fprintf(stderr, "render_show_message: fclose a échoué.\n");
                    exit(EXIT_FAILURE);
                }

                data->message_cached = (buf ? buf : "(null)");
            } else {
                cache_hit = true;
            }

            message = data->message_cached;
            data->data.line_count = count_lines(message);
        } else {
            message = "(null)";
        }
    }


    bool is_scrollable = data->data.line_count > data->data.max_visible_lines;
    size_t visible_lines = is_scrollable ? data->data.max_visible_lines : data->data.line_count;


    // ansi starts coords at 1
    // we center the field
    int center_y = ((w.ws_row - (int)visible_lines) / 2) + 1;
    if (center_y < 2) {
        center_y = 2;
    }

    int bottom_y = center_y + (int)visible_lines - 1;

    
    if (!cache_hit) {
        // Top scroll indicator
        if (is_scrollable) {
            const char *up_indicator = data->data.scroll_offset ? "▲" : " ";
            int ind_x = ((w.ws_col - 1) / 2) + 1;
            term_set_cursor_pos(ind_x, center_y - 1);
            printf("%s", up_indicator);
        }

        // advance to the first visible line
        size_t off = 0;
        for (size_t i = 0; i < data->data.scroll_offset; i++) {
            off += line_len(&message[off]) + 1;
        }

        //size_t off = 0;
        for (size_t i = 0; i < visible_lines; i++) {
            size_t len = line_len(&message[off]);
            size_t visible_len = visible_line_len(&message[off]);

            
            int center_x = ((w.ws_col - (int)visible_len) / 2) + 1;
            
            if (center_x < 1) {
                center_x = 1;
            }

            term_set_cursor_pos(center_x, center_y + (int)i);
            printf("%.*s", (int)len, &message[off]);
            off += len + 1;
        }



        // Bottom scroll indicator
        if (is_scrollable) {
            const char *down_indicator = (data->data.scroll_offset + visible_lines < data->data.line_count) ? "▼" : " ";
            int ind_x = ((w.ws_col - 1) / 2) + 1;
            term_set_cursor_pos(ind_x, bottom_y + 1);
            printf("%s", down_indicator);
        }

        data->last_render = data->data;
    }

    return (Boundaries) {
        (is_scrollable) ? center_y - 1 : center_y,
        (is_scrollable) ? bottom_y + 1 : bottom_y
    };
}


bool handle_show_message(ModalContext *ctx, KeyEvent *event, char c) {
    (void)c;
    ShowMessageModal *data = ctx->ops.data;

    if (data->data.line_count <= data->data.max_visible_lines) {
        return false;
    }

    size_t max_offset = data->data.line_count - data->data.max_visible_lines;
    size_t page_increment = data->data.max_visible_lines > 2 ?
        data->data.max_visible_lines - 2 : 
        data->data.max_visible_lines - 1; /* max_visible_lines >= 1 */
        
    if (page_increment == 0) {
        page_increment = 1;
    }

    switch (event->kind) {
        case KEY_PAGE_UP:
            if (data->data.scroll_offset >= page_increment) {
                data->data.scroll_offset -= page_increment;
            } else {
                data->data.scroll_offset = 0;
            }
            return true;

        case KEY_PAGE_DOWN:
            if (data->data.scroll_offset + page_increment <= max_offset) {
                data->data.scroll_offset += page_increment;
            } else {
                data->data.scroll_offset = max_offset;
            }
            return true;

        case KEY_UP:
            if (data->data.scroll_offset > 0) {
                data->data.scroll_offset--;
            }
            return true;

        case KEY_DOWN:
            if (data->data.scroll_offset < max_offset) {
                data->data.scroll_offset++;
            }
            return true;

        default:
            break;
    }

    return false;
}