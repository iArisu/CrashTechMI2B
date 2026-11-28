#include "display/display.h"
#include "display/modals/modal.h"

#include <stdint.h>


DisplayResult ask_uint32(
    ModalProperties *modal_props,
    const char *question, 
    const char *error_message,
    uint32_t *out
);