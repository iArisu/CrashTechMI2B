#include "display/display.h"
#include "display/modals/modal.h"

#include <stddef.h>

ModalResult ask_string(
    ModalProperties *modal_props,
    const char *question,
    const char *error_message,
    bool digit_only,
    char *buffer, // caller's responsability to allocate and free
    size_t buffer_size // includes null terminator
);