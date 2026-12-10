#pragma once

#include "display/modals/modal.h"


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