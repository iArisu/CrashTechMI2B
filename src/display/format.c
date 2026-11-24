#include "format.h"

#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>


bool parse_uint32(char *str, uint32_t *out) {
    if (str == NULL || *str == '\0') {
        return false;
    }

    size_t len = strlen(str);

    // refuse leading witespace and '-'
    if (((unsigned char )(*str - '0')) > 9) {
        return false;
    }

    char *endptr;
    errno = 0;

    // at least 64bits, uniform across arches / platforms
    unsigned long long val = strtoull(str, &endptr, 10);

    // check if the whole string is valid
    if ((uintptr_t)endptr != (uintptr_t)str + (uintptr_t)len) {
        return false;
    }

    // check for overflow beyond UINT32_MAX
    if ((errno == ERANGE && val == ULLONG_MAX) || val > UINT32_MAX) {
        return false;
    }

    // accept as valid
    if (out != NULL) {
        *out = (uint32_t)val;
    }
    return true;
}