#pragma once


#include <stddef.h>

double get_time_millis(void);

size_t count_lines(const char *str);
size_t line_len(const char *str);
size_t visible_line_len(const char *str);