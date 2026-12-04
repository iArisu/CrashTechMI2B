#include "display/display.h"
#include "display/modals/modal.h"

#include <stdint.h>
#include <stdint.h>


ModalResult ask_int(
    ModalProperties *props,
    const char *pretty_error,
    int64_t min,
    int64_t max,
    int64_t *out_result
);