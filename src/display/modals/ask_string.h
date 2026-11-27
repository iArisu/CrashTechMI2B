#include "display/display.h"

DisplayResult ask_string(
    Display *display,
    ModalProperties *modal_props,
    const char *question,
    const char *error_message,
    bool digit_only,
    size_t max_char,
    char **out
);