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


double get_time_millis(void) {
    struct timeval  tv;
    gettimeofday(&tv, NULL);

    double time_in_mill = 
        (double)(tv.tv_sec) * 1000 + (double)(tv.tv_usec) / 1000.0;

    return time_in_mill;
}


size_t count_lines(const char *str) {
    if (str == NULL) return 0;
    size_t len = strlen(str);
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
    size_t len = strlen(str);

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

bool win_size_equal(struct winsize a, struct winsize b) {
    return (a.ws_col == b.ws_col) &&
            (a.ws_row == b.ws_row) && 
            (a.ws_xpixel == b.ws_xpixel) && 
            (a.ws_ypixel == b.ws_ypixel);
}

int win_center_x(const struct winsize *ws, const int width) {
    if (ws == NULL) return 0;
    // ansi starts coords at 1
    return ((ws->ws_col - width) / 2) + 1;
}

int win_center_y(const struct winsize *ws, const int height) {
    if (ws == NULL) return 0;
    // ansi starts coords at 1
    return ((ws->ws_row - height) / 2) + 1;
}

int8_t maxi8(int8_t a, int8_t b) {
    return a > b ? a : b;
}

int8_t mini8(int8_t a, int8_t b) {
    return a > b ? b : a;
}

bool fits_int8(int64_t val) {
    return INT8_MIN <= val && val <= INT8_MAX;
}

bool fits_int16(int64_t val) {
    return INT16_MIN <= val && val <= INT16_MAX;
}

bool fits_uint32(int64_t val) {
    return 0 <= val && val <= UINT32_MAX;
}


bool parse_int64(char *str, int64_t *out) {
    if (out == NULL || str == NULL || *str == '\0') {
        return false;
    }

    size_t len = strlen(str);

    // refuse leading witespace
    if (!isdigit((unsigned char )*str) && *str != '-') {
        return false;
    }

    char *endptr;
    errno = 0;

    // at least 64bits, uniform across arches / platforms
    long long val = strtoll(str, &endptr, 10);

    // check if the whole string is valid
    if ((uintptr_t)endptr != (uintptr_t)str + (uintptr_t)len) {
        return false;
    }

    // check for overflow
    if ((errno == ERANGE && val == LLONG_MAX) || val < INT64_MIN || val > INT64_MAX) {
        return false;
    }

    // accept as valid
    if (out != NULL) {
        *out = (int64_t)val;
    }
    return true;
}