#include "util.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/time.h>



/* ========= PUBLIC IMPLEMENTATION ========= */

double get_time_millis(void) {
    struct timeval t;
    gettimeofday(&t, NULL);

    return (double)t.tv_sec * 1000 + (double)t.tv_usec / 1000.0;
}


size_t count_lines(const char *str) {
    if (str == NULL) return 0;

    const size_t len = strlen(str);
    size_t count = 0;

    bool at_least_1 = false;
    for (size_t off = 0; off < len; off++) {
        if (str[off] == '\n') {
            count++;
        }

        at_least_1 = true;
    }

    return (count == 0 && at_least_1) ? 1 : count;
}

size_t line_len(const char *str) {
    if (str == NULL) return 0;

    const size_t len = strlen(str);
    for (size_t off = 0; off < len; off++) {
        if (str[off] == '\n') {
            return off;
        }
    }

    return len;
}


size_t visible_line_len(const char *str) {
    if (str == NULL) return 0;

    size_t visible_len = 0;
    bool in_escape = false;

    for (size_t i = 0; str[i] != '\0' && str[i] != '\n'; i++) {
        if ((str[i] & 0xC0) == 0x80) continue;
        
        if (str[i] == '\x1b') {
            in_escape = true;
            continue;
        }

        if (in_escape) {
            // Standard ANSI CSI sequences end with a letter in '@'..'~' (0x40..0x7E)
            if (str[i] >= '@' && str[i] <= '~' && str[i] != '[') {
                in_escape = false;
            }
            continue;
        }

        visible_len++;
    }

    return visible_len;
}

bool win_size_equal(const struct winsize *a, const struct winsize *b) {
    if (a == NULL || b == NULL) return false;
    return a->ws_col == b->ws_col
        && a->ws_row == b->ws_row
        && a->ws_xpixel == b->ws_xpixel
        && a->ws_ypixel == b->ws_ypixel;
}

int win_center_x(const struct winsize *ws, const int width) {
    if (ws == NULL) return 0;
    return (ws->ws_col - width) / 2 + 1;
}

int win_center_y(const struct winsize *ws, const int height) {
    if (ws == NULL) return 0;
    return (ws->ws_row - height) / 2 + 1;
}

int max(const int a, const int b) {
    return a > b ? a : b;
}

int min(const int a, const int b) {
    return a < b ? a : b;
}

int8_t maxi8(const int8_t a, const int8_t b) {
    return (int8_t)max(a, b);
}

int8_t mini8(const int8_t a, const int8_t b) {
    return (int8_t)min(a, b);
}

bool fits_int8(const int64_t val) {
    return INT8_MIN <= val && val <= INT8_MAX;
}

bool fits_int16(const int64_t val) {
    return INT16_MIN <= val && val <= INT16_MAX;
}

bool fits_uint32(const int64_t val) {
    return 0 <= val && val <= UINT32_MAX;
}


bool parse_int64(char *str, int64_t *out) {
    if (out == NULL || str == NULL || *str == '\0') {
        return false;
    }

    // refuse leading whitespace
    if (!isdigit((unsigned char )*str) && *str != '-') {
        return false;
    }

    char *end_ptr;
    errno = 0;

    // at least 64bits, uniform across arches / platforms
    const long long val = strtoll(str, &end_ptr, 10);


    // check if the whole string is valid
    const size_t len = strlen(str);
    if ((uintptr_t)end_ptr != (uintptr_t)str + (uintptr_t)len) {
        return false;
    }

    // check for overflow
    if ((errno == ERANGE && (val == LLONG_MAX || val == LLONG_MIN)) || val < INT64_MIN || val > INT64_MAX) {
        return false;
    }

    // accept as valid
    if (out != NULL) {
        *out = (int64_t)val;
    }
    return true;
}