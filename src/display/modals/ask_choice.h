#pragma once

#include "display/modals/modal.h"


ModalResult ask_choice(
    const ModalProperties *props,
    char *choices[],
    size_t choices_len,
    size_t start_choice,
    size_t *out_result
);