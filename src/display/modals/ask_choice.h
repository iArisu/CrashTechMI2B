#include "display/display.h"
#include "display/modals/modal.h"

#include <stddef.h>


ModalResult ask_choice(
    ModalProperties *props,
    char *choices[],
    size_t choices_len,
    size_t start_choice,
    size_t *out_result
);