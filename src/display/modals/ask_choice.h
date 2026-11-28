#include "display/display.h"
#include "display/modals/modal.h"

#include <stddef.h>


ModalResult ask_choice(
    ModalProperties *modal_props,
    const char *question,
    const char * const*choices,
    size_t choices_len,
    const char *error_message,
    size_t start_choice
);