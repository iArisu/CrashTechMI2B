

#include "ask_int.h"
#include "display/display.h"
#include "display/modals/ask_string.h"
#include "display/format.h"

#include <assert.h>
#include <stdlib.h>


ModalResult ask_int(
    ModalProperties *modal_props,
    const char *question, 
    const char *error_message,
    int64_t min,
    int64_t max
) {
    int64_t value = 0;
    char buffer[11]; // 10 + null terminator
    const char *error = NULL;

    while (1) {
        ModalResult result = 
            ask_string(modal_props, question, error, true, buffer, 10);
        
        if (result.action != ACTION_OK) {
            return result;
        }

        if (!parse_int64(buffer, &value) || value < min || value > max) {
            error = error_message;
        } else {
            break;
        }
    }

    return (ModalResult) {
        .action = ACTION_OK,
        .payload.ask_int = value
    };
}