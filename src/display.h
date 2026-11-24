#pragma once

#include <stdlib.h>

char *ask_id(
    const char *title, 
    const char *question, 
    const char *error, 
    size_t max_char
);

void display(
    const char *title, 
    char **lines,
    size_t line_count
);