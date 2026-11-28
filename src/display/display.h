#pragma once

#include <stdbool.h>
#include <termios.h>



typedef struct Display_s {
    struct termios original;
} Display;


typedef enum DisplayResult_e {
    DISPLAY_OK = 1,
    DISPLAY_EXIT = 2,

    DISPLAY_FAILURE = 3 // critical
} DisplayResult;


Display display_open();
void display_close(Display *display);