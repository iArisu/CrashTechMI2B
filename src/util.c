#include "util.h"

#include <string.h>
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

    for (size_t off = 0; off < len; off++) {
        if (str[off] == '\n') {
            count++;
        }
    }

    return count;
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
