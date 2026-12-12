#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <sys/ioctl.h>

#include "display/modals/modal_engine.h"




/* ========== Show Message Modal ========== */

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




/* ========== Ask Int Modal ========== */

ModalResult ask_int(
    const ModalProperties *props,
    const char *pretty_error,
    int64_t min,
    int64_t max,
    int64_t *out_result
);




/* ========== Ask choice Modal ========== */

/**
 * @param choices NULL-terminated array
 */
ModalResult ask_choice(
    const ModalProperties *props,
    char *choices[],
    size_t start_choice,
    size_t *out_result
);

/**
 * @param choices NULL-terminated array
 */
ModalResult ask_choice_multiple(
    const ModalProperties *props,
    char *choices[],
    bool *tick_state
);




/* ========== Display Lines Failed ========== */

void display_lines_failed(int failed);