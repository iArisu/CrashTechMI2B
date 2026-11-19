#include <stdio.h>

#include <stdlib.h>
#include <string.h>


int main_statA(const char *file);
int main_statB(const char *file);
int main_statC(const char *file);


typedef struct BulkLoadedCarCrashCSVRow_s {
    int a;
    int b;
    int c;
    int d;
    int e;
    int f;
    int g;
    int h;
    int i;
    int j;
} BulkLoadedCarCrashCSVRow;

typedef void (*blk_carcrashes_csv_callback_fn)(void *, const BulkLoadedCarCrashCSVRow *);


/*
 * Aggressively optimized routine to parse a line with a hardcoded pattern.
 *
 * 10-times faster than:
 *  sscanf(line, "%d;%d;%d;%d;%d;%d;%d;%d;%d;%d", &(out->...), &(out->...), ...);
 *
 * returns 0 on fail, 10 on success
*/
static inline int parse_line(const char *const restrict _line, ssize_t const _read, BulkLoadedCarCrashCSVRow *const restrict _out) {
    if (_line == NULL) return 0;
    if (_read == -1) return 0;
    if (_read < 9) return 0;
    
    int *const fields[10] = {
        &_out->a, &_out->b, &_out->c, &_out->d, 
        &_out->e, &_out->f, &_out->g, &_out->h, 
        &_out->i, &_out->j };
    const int field_count = sizeof(fields)/sizeof(int*);

    ssize_t off = 0;
    for (int field_idx = 0; field_idx < field_count; field_idx++) {
        unsigned char consumed = 0; // acts as flag
        int acc = 0;

        for (; off < _read; off++) {
            const char c = _line[off];
            const unsigned char normalized = (unsigned char) (c - '0');

            if (normalized <= 9) {
                consumed = 1;
                acc = acc * 10 + normalized;
            } else {
                // skip LF/CRLF
                if (c == '\n' || c == '\r') {
                    off++;
                    break;
                }

                if (c == ';' && consumed && field_idx < field_count - 1) {
                    off++;
                    break;
                }

                // if (c == ';' && !consumed)
                // ==> fail, no int parsed

                // if field_idx == field_count - 1
                // ends with ';' ?

                // else
                // ==> fail, not an int nor control char
                return 0;
            }
        }

        if (!consumed) {
            return 0;
        }

        *fields[field_idx] = acc;
    }

    while (off < _read) {
        const char c = _line[off++];
        if (c != '\r' && c != '\n') return 0;
    }

    return field_count;
}

int bulk_load_carcrashes_csv(
    const char *const _file,
    const int _has_header,
    void *_instance_object,
    blk_carcrashes_csv_callback_fn const _fn
) {
    if (!_file) return -1;
    if (!_fn) return -2;
    
    FILE *const f = fopen(_file, "rb");
    if (!f) return -3;

    // increase buffuring to try reducing bottle neck due to small reads
    // BUFSIZ
    setvbuf(f, NULL, _IOFBF, 1024 * 16);
    
    char *line = NULL;
    size_t line_alloc_len = 0;
    ssize_t read = 0;

    BulkLoadedCarCrashCSVRow row;

    if (_has_header) {
        while ((read = getline(&line, &line_alloc_len, f)) < 9) {
            if (read == -1) {
                // couldn't find the separator
                if (line) free(line);
                fclose(f);

                return -1;
            }
            // wait for a line with more than 9 chars (9 separators)
            continue;
        }
    }

    char buff[8192];
    while ((read = getline(&line, &line_alloc_len, f)) != -1) {
        if (parse_line(line, read, &row)) {
            _fn(_instance_object, &row);
        }
    }

    if (line) free(line);
    fclose(f);

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc <= 1 || argv[1] == NULL) {
        // only exe path provided
        fprintf(stderr, "Missing argument: <STAT MODE>\nUse like: %s <STAT MODE>\n", 
            argc == 1 ? argv[0] : "(null)");
        return EXIT_FAILURE;
    }

    const char *const file_stat_path = "./stat.csv";
    const char *const stat_mode = argv[1];

    if (strcmp(stat_mode, "STAT_A") == 0)
        return main_statA(file_stat_path);

    if (strcmp(stat_mode, "STAT_B") == 0)
        return main_statB(file_stat_path);

    if (strcmp(stat_mode, "STAT_C") == 0)
        return main_statC(file_stat_path);

    fprintf(
        stderr, 
        "Invalid stat mode: %s\nOnly STAT_A, STAT_B, STAT_C are valid\n", 
        stat_mode
    );
    return EXIT_FAILURE;
}


void print_row(void *const _null, const BulkLoadedCarCrashCSVRow *const _row) {
    (*((int*)_null))++;
    /*printf("-> %d %d %d %d %d %d %d %d %d %d\n",
        _row->a, 
        _row->b, 
        _row->c, 
        _row->d, 
        _row->e, 
        _row->f, 
        _row->g, 
        _row->h, 
        _row->i, 
        _row->j
    );*/
}

int main_statA(const char *file) {
    int k = 0;
    bulk_load_carcrashes_csv(file, 1, &k, &print_row);
    printf("Records : %d\n", k);

    return EXIT_SUCCESS;
}
int main_statB(const char *file) { return EXIT_SUCCESS; }
int main_statC(const char *file) { return EXIT_SUCCESS; }
