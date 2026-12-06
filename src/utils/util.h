#pragma once


#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include <sys/ioctl.h>


/**
 * Returns the current time in milliseconds.
 */
double get_time_millis(void);

/**
 * Counts the number of line in a given string.
 * @note A line is denoted by the separator '\n'.
 *
 * @param str The string to count the lines of (can be NULL),
 * but must be 0-terminated.
 */
size_t count_lines(const char *str);

/**
 * Counts the number of characters until the next '\n'.
 *
 * @param str The string to count the characters of (can be NULL),
 * but must be 0-terminated.
 */
size_t line_len(const char *str);

/**
 * @see line_len
 * Accounts for ANSI \033 codes and skips them.
 */
size_t visible_line_len(const char *str);

/**
 * Compares two winsize structures and returns true if they are equal.
 * @warning Passing NULL always returns false.
 */
bool win_size_equal(const struct winsize *a, const struct winsize *b);

/**
 * Computes the horizontal center for ANSI terminals using:
 *      (ws.ws_col - width) / 2 + 1
 *
 * @note ANSI starts at 1.
 * @warning Passing NULL returns 0.
 */
int win_center_x(const struct winsize *ws, int width);

/**
 * Computes the vertical center for ANSI terminals using:
 *      (ws.ws_row - height) / 2 + 1
 *
 * @note ANSI starts at 1.
 * @warning Passing NULL returns 0.
 */
int win_center_y(const struct winsize *ws, int height);


int max(int a, int b);
int min(int a, int b);

int8_t maxi8(int8_t a, int8_t b);
int8_t mini8(int8_t a, int8_t b);


bool fits_int8(int64_t val);
bool fits_int16(int64_t val);
bool fits_uint32(int64_t val);

/**
 * Parses an int64_t from a given string.
 *
 * @returns true on success, false otherwise.
 *
 * @warning returns false if str is NULL
 * @warning returns false if out is NULL
 * @warning returns false if str is malformed
 */
bool parse_int64(char *str, int64_t *out);
