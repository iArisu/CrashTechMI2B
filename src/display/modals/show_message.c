#include "show_message.h"
#include "display/modals/modal.h"
#include "display/term.h"
#include "util.h"

#include <stdio.h>
#include <unistd.h>



typedef struct ShowMessageModal_s {
    const char *message;
    size_t line_count;
    size_t scroll_offset;
    size_t max_visible_lines;
} ShowMessageModal;


Boundaries render_show_message(ModalContext *ctx);
bool handle_show_message(ModalContext *ctx, KeyEvent *event, char c);

ModalResult show_message(
    ModalProperties *modal_props,
    char *message
) {
    ShowMessageModal data = {
        .message = message ? message : "(null)",
        .line_count = count_lines(message ? message : "(null)"),
        .scroll_offset = 0
    };

    return execute_modal(
        modal_props, 
        &data,
        NULL, 
        &render_show_message, &handle_show_message);
}

Boundaries render_show_message(ModalContext *ctx) {
    struct winsize w = ctx->win_size;
    ShowMessageModal *data = ctx->data;

    data->max_visible_lines = ctx->win_size.ws_row - 10;
    bool is_scrollable = data->line_count > data->max_visible_lines;
    size_t visible_lines = is_scrollable ? data->max_visible_lines : data->line_count;


    // ansi starts coords at 1
    // we center the field
    int center_y = ((w.ws_row - (int)visible_lines) / 2) + 1;
    if (center_y < 2) {
        center_y = 2;
    }

    // Top scroll indicator
    if (is_scrollable) {
        const char *up_indicator = data->scroll_offset ? "▲" : " ";
        int ind_x = ((w.ws_col - 1) / 2) + 1;
        term_set_cursor_pos(ind_x, center_y - 1);
        printf("%s", up_indicator);
    }

    // advance to the first visible line
    size_t off = 0;
    for (size_t i = 0; i < data->scroll_offset; i++) {
        off += line_len(&data->message[off]) + 1;
    }

    //size_t off = 0;
    for (size_t i = 0; i < visible_lines; i++) {
        size_t len = line_len(&data->message[off]);
        size_t visible_len = visible_line_len(&data->message[off]);

        
        int center_x = ((w.ws_col - (int)visible_len) / 2) + 1;
        
        if (center_x < 1) {
            center_x = 1;
        }

        term_set_cursor_pos(center_x, center_y + (int)i);
        printf("%.*s", (int)len, &data->message[off]);
        off += len + 1;
    }


    int bottom_y = center_y + (int)visible_lines - 1;

    // Bottom scroll indicator
    if (is_scrollable) {
        const char *down_indicator = (data->scroll_offset + visible_lines < data->line_count) ? "▼" : " ";
        int ind_x = ((w.ws_col - 1) / 2) + 1;
        term_set_cursor_pos(ind_x, bottom_y + 1);
        printf("%s", down_indicator);
        bottom_y++;
    }

    return (Boundaries) {
        (is_scrollable) ? center_y - 1 : center_y,
        bottom_y
    };
}


bool handle_show_message(ModalContext *ctx, KeyEvent *event, char c) {
    (void)c;
    ShowMessageModal *data = ctx->data;

    if (data->line_count <= data->max_visible_lines) {
        return false;
    }

    size_t max_offset = data->line_count - data->max_visible_lines;

    switch (event->kind) {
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