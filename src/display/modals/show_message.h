#include "display/display.h"
#include "display/modals/modal.h"
#include <stdio.h>
#include <stdbool.h>


typedef void (*render_message_fn_t)(ModalContext *ctx, void *instance, FILE *fmt);

ModalResult show_message(
    ModalProperties modal_props,
    void *instance,
    render_message_fn_t render_message,
    bool pure_render // render is pure and only depends on screen size
);

ModalResult show_message_static(
    ModalProperties modal_props,
    char *message
);