

#include "ask_uint32.h"
#include "display/modals/ask_string.h"
#include "display/format.h"

#include <stdlib.h>


DisplayResult ask_uint32(
    ModalProperties *modal_props,
    const char *question, 
    const char *error_message,
    uint32_t *out
) {
    if (out == NULL) return DISPLAY_FAILURE;

    uint32_t value = 0;
    char *result = NULL;
    const char *error = NULL;

    while (1) {
        DisplayResult display_result = 
            ask_string(modal_props, question, error, true, 10, &result);
        
        if (display_result != DISPLAY_OK) {
            return display_result;
        }
        
        if (result == NULL) {
            return DISPLAY_FAILURE;
        }

        if (!parse_uint32(result, &value)) {
            free(result);
            error = error_message;
        } else {
            free(result);
            break;
        }
    }

    *out = value;
    return DISPLAY_OK;
}