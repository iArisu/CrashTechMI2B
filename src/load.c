#include "load.h"

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>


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
    
    int32_t fields[9] = { 0 };
    const int field_count = sizeof(fields)/sizeof(int32_t);

    ssize_t off = 0;
    for (int field_idx = 0; field_idx < field_count; field_idx++) {
        uint8_t consumed = 0; // acts as flag
        int32_t acc = 0;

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

        fields[field_idx] = acc;
    }

    while (off < _read) {
        const char c = _line[off++];
        if (c != '\r' && c != '\n') return 0;
    }

    _out->year = (uint32_t)fields[0];
    _out->collision_id = (uint32_t)fields[1];
    _out->vehicle_id = (uint8_t)fields[2];
    _out->location = (uint8_t)fields[3];
    _out->user_type = (uint8_t)fields[4];
    _out->severity = (uint8_t)fields[5];
    _out->gender = (uint8_t)fields[6];
    _out->birth_year = (uint32_t)fields[7];
    _out->purpose = (uint8_t)fields[8];

    return field_count;
}

int bulk_load_carcrashes_csv(
    FILE *const _file,
    const int _has_header,
    void *_instance_object,
    blk_carcrashes_csv_callback_fn const _fn
) {
    if (!_file) return -1;
    if (!_fn) return -2;

    // increase buffuring to try reducing bottle neck due to small reads
    // BUFSIZ
    setvbuf(_file, NULL, _IOFBF, 1024 * 16);
    
    char *line = NULL;
    size_t line_alloc_len = 0;
    ssize_t read = 0;

    BulkLoadedCarCrashCSVRow row;

    if (_has_header) {
        while ((read = getline(&line, &line_alloc_len, _file)) < 9) {
            if (read == -1) {
                // couldn't find the separator
                if (line) free(line);
                fclose(_file);

                return -1;
            }
            // wait for a line with more than 9 chars (9 separators)
            continue;
        }
    }

    while ((read = getline(&line, &line_alloc_len, _file)) != -1) {
        if (parse_line(line, read, &row)) {
            _fn(_instance_object, &row);
        }
    }

    if (line) free(line);
    fclose(_file);

    return 0;
}