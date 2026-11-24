#pragma once

#include <stdint.h>
#include <stdlib.h>

char *ask_id(
    const char *title, 
    const char *question, 
    const char *error, 
    size_t max_char
);

uint32_t ask_uint32(
    const char *title, 
    const char *question, 
    const char *error_message
);

void display(
    const char *title, 
    char **lines,
    size_t line_count
);