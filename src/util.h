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
int win_center_x(const struct winsize *ws, int width);
int win_center_y(const struct winsize *ws, int height);


int8_t maxi8(int8_t a, int8_t b);
int8_t mini8(int8_t a, int8_t b);

bool fits_int8(int64_t val);
bool fits_int16(int64_t val);
bool fits_uint32(int64_t val);

bool parse_int64(char *str, int64_t *out);
