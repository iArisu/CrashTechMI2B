#pragma once


#include <stddef.h>
#include <sys/ioctl.h>
#include <stdbool.h>

double get_time_millis(void);

size_t count_lines(const char *str);
size_t line_len(const char *str);
size_t visible_line_len(const char *str);

bool win_size_equal(struct winsize a, struct winsize b);