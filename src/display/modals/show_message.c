#include "show_message.h"
#include "display/modals/modal.h"
#include "display/term.h"
#include "util.h"

#include <stdio.h>
#include <unistd.h>


typedef struct ShowMessageModal_s {
    const char *message;
    size_t line_count;
} ShowMessageModal;


Boundaries render_show_message(ModalContext *ctx, struct winsize w);


DisplayResult show_message(
    Display *display,
    ModalProperties *modal_props,
    char *message
) {
    ShowMessageModal data = {
        .message = message ? message : "(null)",
        .line_count = count_lines(message ? message : "(null)")
    };

    return execute_modal(
        display, 
        modal_props, 
        &data,
        NULL, 
        &render_show_message, NULL);
}

Boundaries render_show_message(ModalContext *ctx, struct winsize w) {
    ShowMessageModal *data = ctx->data;

    // ansi starts coords at 1
    // we center the field
    int center_y = ((w.ws_row - (int)data->line_count) / 2) + 1;

    size_t off = 0;
    for (size_t i = 0; i < data->line_count; i++) {
        size_t len = line_len(&data->message[off]);
        int center_x = ((w.ws_col - (int)len) / 2) + 1;
        term_set_cursor_pos(center_x, center_y + (int)i);
        printf("%.*s", (int)len, &data->message[off]);
        off += len + 1;
    }

    return (Boundaries) { center_y, center_y + (int)data->line_count - 1 };
}