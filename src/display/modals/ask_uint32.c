

#include "ask_uint32.h"
#include "display/display.h"
#include "display/modals/ask_string.h"
#include "display/format.h"

#include <assert.h>
#include <stdlib.h>


ModalResult ask_uint32(
    ModalProperties *modal_props,
    const char *question, 
    const char *error_message
) {
    uint32_t value = 0;
    char buffer[11]; // 10 + null terminator
    const char *error = NULL;

    while (1) {
        ModalResult result = 
            ask_string(modal_props, question, error, true, buffer, 10);
        
        if (result.action != ACTION_OK) {
            return result;
        }

        if (!parse_uint32(buffer, &value)) {
            error = error_message;
        } else {
            break;
        }
    }

    return (ModalResult) {
        .action = ACTION_OK,
        .payload.ask_uint32 = value
    };
}