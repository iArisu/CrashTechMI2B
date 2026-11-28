#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <termios.h>



typedef struct Display_s {
    struct termios original;
} Display;


typedef enum ModalActionResult_e {
    ACTION_OK = 1,
    ACTION_EXIT = 2,
} ModalActionResult;

typedef struct ModalResult_s {
    ModalActionResult action;

    union {
        uint32_t ask_uint32;
        size_t ask_choice;
    } payload;
} ModalResult;

Display display_open();
void display_close(Display *display);