#pragma once

#include <termios.h>


typedef struct Display_s {
    struct termios original;
} Display;


void display_open(Display *display_out);
void display_close(Display *display);