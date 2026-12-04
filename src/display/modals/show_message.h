#include "display/display.h"
#include "display/modals/modal.h"
#include <stdio.h>
#include <stdbool.h>
#include <sys/ioctl.h>


typedef void (*render_message_sta_fn_t)(void *instance, FILE *fmt);
typedef void (*render_message_dyn_fn_t)(struct winsize winsize, void *instance, FILE *fmt);


ModalResult show_message_static(
    ModalProperties *props,
    void *instance,
    render_message_sta_fn_t render_message
);

ModalResult show_message_dynamic(
    ModalProperties *props,
    void *instance,
    render_message_dyn_fn_t render_message
);
