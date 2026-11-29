#include "display/display.h"
#include "display/modals/modal.h"

#include <stdint.h>
#include <stdint.h>


ModalResult ask_int(
    ModalProperties *modal_props,
    const char *question, 
    const char *error_message,
    int64_t min,
    int64_t max
);