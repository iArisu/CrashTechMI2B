#include "display/display.h"

DisplayResult ask_choice(
    Display *display,
    ModalProperties *modal_props,
    const char *question,
    const char * const*choices,
    size_t choices_len,
    const char *error_message,
    size_t start_choice,
    size_t *out_idx
);