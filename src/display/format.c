#include "format.h"

#include <assert.h>
#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>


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