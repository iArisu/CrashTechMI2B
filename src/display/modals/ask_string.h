#include "display/display.h"
#include "display/modals/modal.h"

#include <stddef.h>

DisplayResult ask_string(
    ModalProperties *modal_props,
    const char *question,
    const char *error_message,
    bool digit_only,
    size_t max_char,
    char **out
);