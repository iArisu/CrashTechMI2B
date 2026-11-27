#pragma once

#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <termios.h>

#define BUTTON_NONE -1
#define BUTTON_OK 0
#define BUTTON_EXIT 1

#define HIGHLIGHT "\033[47;30m"
#define UNDERLINE "\033[4m"
#define NO_UNDERLINE "\033[24m"
#define BOLD_RED "\033[1;31m"
#define RESET "\033[0m"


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