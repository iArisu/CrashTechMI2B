#include "display/display.h"
#include "display/modals/modal.h"
#include <stdio.h>


typedef void (*render_message_fn_t)(ModalContext *ctx, void *instance, FILE *fmt);

ModalResult show_message(
    ModalProperties *modal_props,
    void *instance,
    render_message_fn_t render_message
);

ModalResult show_message_static(
    ModalProperties *modal_props,
    char *message
);