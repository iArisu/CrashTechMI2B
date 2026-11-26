#include "load.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>


/**
 * Returns 1 on success, 0 on fail.
 */
int parse_line(char *line, size_t read, CarCrashCSVRow * out);


/**
 * Returns 1 on success, 0 on fail.
 */
int read_crash_row(FILE *file, CarCrashCSVRow *out) {
    if (file == NULL) return 0;
    if (out == NULL) return 0;

    char buffer[512];
    
    while (fgets(buffer, sizeof(buffer), file) != NULL) {
        if (parse_line(buffer, strlen(buffer), out)) {
            return 1;
        }
    }

    return 0;
}



int parse_line(char *line, size_t read, CarCrashCSVRow * out) {
    if (line == NULL) return 0;
    if (read < 9) return 0;

    size_t off = 0;
    uint32_t fields[9] = { 0 };

    for (int i = 0; i < 9; i++) {
        size_t start = off;
        uint32_t acc = 0;

        while (off < read && line[off] >= '0' && line[off] <= '9') {
            acc = acc * 10 + (uint32_t)(line[off] - '0');
            off++;
        }

        if (off == start) {
            return 0; // no int consumed
        }

        fields[i] = acc;

        if (i < 8) {
            if (off >= read || line[off] != ';') {
                return 0; // field must be followed by ';'
            }
            off++; // skip ';'
        }
    }

    while (off < read) {
        char c = line[off++];
        if (c != '\r' && c != '\n') {
            return 0;
        }

        off++;
    }

    out->year = (uint32_t)fields[0];
    out->collision_id = (uint32_t)fields[1];
    out->vehicle_id = (uint8_t)fields[2];
    out->location = (uint8_t)fields[3];
    out->user_type = (uint8_t)fields[4];
    out->severity = (uint8_t)fields[5];
    out->gender = (uint8_t)fields[6];
    out->birth_year = (uint32_t)fields[7];
    out->purpose = (int16_t)fields[8];

    return 1;
}