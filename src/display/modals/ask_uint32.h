

#include "display/display.h"
#include <stdint.h>

DisplayResult ask_uint32(
    Display *display,
    ModalProperties *modal_props,
    const char *question, 
    const char *error_message,
    uint32_t *out
);