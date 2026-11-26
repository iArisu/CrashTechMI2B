#pragma once

#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <termios.h>


typedef struct Display_s {
    bool is_open;
    struct termios original;
} Display;

bool open_display(Display *out);
bool close_display(Display *display);

char *ask_string(
    Display *display,
    const char *title,
    const char *question,
    const char *error_message,
    bool digit_only,
    size_t max_char
);

uint32_t ask_uint32(
    Display *display,
    const char *title, 
    const char *question, 
    const char *error_message
);

void show(
    Display *display,
    const char *title, 
    char *message
);