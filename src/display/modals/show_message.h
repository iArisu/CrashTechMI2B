#pragma once

#include "display/modals/modal.h"
#include <stdio.h>
#include <sys/ioctl.h>


typedef void (*render_message_sta_fn_t)(void *instance, FILE *fmt);
typedef void (*render_message_dyn_fn_t)(void *instance, const struct winsize *win_size, FILE *fmt);


ModalResult show_message_static(
    const ModalProperties *props,
    void *instance,
    render_message_sta_fn_t render_message
);

ModalResult show_message_dynamic(
    const ModalProperties *props,
    void *instance,
    render_message_dyn_fn_t render_message
);
