#pragma once

#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <termios.h>


#define MODAL(TITLE, OK_BTN, EXIT_BTN) \
    ((ModalProperties) { \
        .title = TITLE, \
        .ok_btn = OK_BTN, \
        .exit_btn = EXIT_BTN \
    })

typedef struct Display_s {
    bool is_open;
    struct termios original;
} Display;

typedef struct ModalProperties_s {
    const char *title;
    const char *ok_btn;
    const char *exit_btn;
} ModalProperties;

typedef enum DisplayResult_e {
    DISPLAY_OK = 1,
    DISPLAY_EXIT = 2,

    DISPLAY_FAILURE = 3 // critical
} DisplayResult;

bool open_display(Display *out);
bool close_display(Display *display);

DisplayResult ask_string(
    Display *display,
    ModalProperties *modal_props,
    const char *question,
    const char *error_message,
    bool digit_only,
    size_t max_char,
    char **out
);

DisplayResult ask_uint32(
    Display *display,
    ModalProperties *modal_props,
    const char *question, 
    const char *error_message,
    uint32_t *out
);

DisplayResult show(
    Display *display,
    ModalProperties *modal_props,
    char *message
);

DisplayResult ask_choice(
    Display *display,
    ModalProperties *modal_props,
    const char *question,
    const char * const*choices,
    size_t choices_len,
    const char *error_message,
    size_t start_choice,
    size_t *out_idx
) ;