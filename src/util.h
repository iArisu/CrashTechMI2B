#pragma once


#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include <sys/ioctl.h>


double get_time_millis(void);

size_t count_lines(const char *str);
size_t line_len(const char *str);
size_t visible_line_len(const char *str);

bool win_size_equal(struct winsize a, struct winsize b);

bool parse_int64(char *str, int64_t *out);