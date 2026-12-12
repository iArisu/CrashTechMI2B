#include <stdlib.h>
#include <stdio.h>

#define xmalloc(size) xmalloc_impl((size), __FILE__, __LINE__)
#define xcalloc(count, size) xcalloc_impl((count), (size), __FILE__, __LINE__)
#define xrealloc(ptr, size) xrealloc_impl((ptr), (size), __FILE__, __LINE__)

static inline void *xmalloc_impl(size_t size, const char *file, int line) {
    if (size == 0) {
        fprintf(stderr, "panic: tentative d'allocation (malloc) de 0 octets à %s:%d\n", file, line);
        exit(EXIT_FAILURE);
    }

    void *ptr = malloc(size);
    if (ptr == NULL) {
        fprintf(stderr, "panic: Echec d'allocation mémoire (malloc) de %zu octets à %s:%d\n", size, file, line);
        exit(EXIT_FAILURE);
    }
    return ptr;
}


static inline void *xcalloc_impl(size_t count, size_t size, const char *file, int line) {
    if (count == 0 || size == 0) {
        fprintf(stderr, "panic: tentative d'allocation (calloc) de 0 octets à %s:%d\n", file, line);
        exit(EXIT_FAILURE);
    }

    void *ptr = calloc(count, size);
    if (ptr == NULL) {
        fprintf(stderr, "panic: Echec d'allocation mémoire (calloc) de %zu octets à %s:%d\n", count * size, file, line);
        exit(EXIT_FAILURE);
    }
    return ptr;
}

static inline void *xrealloc_impl(void *ptr, size_t size, const char *file, int line) {
    if (size == 0) {
        fprintf(stderr, "panic: tentative de réallocation (realloc) de 0 octets à %s:%d\n", file, line);
        exit(EXIT_FAILURE);
    }

    void *new_ptr = realloc(ptr, size);
    if (new_ptr == NULL) {
        fprintf(stderr, "panic: Echec de réallocation mémoire (realloc) de %zu octets à %s:%d\n", size, file, line);
        exit(EXIT_FAILURE);
    }
    return new_ptr;
}