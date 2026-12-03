#include "display/display.h"
#include "display/modals/modal.h"

#include <stdint.h>
#include <stdint.h>


ModalResult ask_int(
    ModalProperties modal_props,
    const char *pretty_error,
    int64_t min,
    int64_t max
);