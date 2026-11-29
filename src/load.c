#include "load.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>


/**
 * Returns true on success, false on fail.
 */
bool parse_line(char *line, size_t read, CarCrashCSVRow * out);

bool fits_int8(int64_t val);
bool fits_int16(int64_t val);
bool fits_uint32(int64_t val);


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



bool parse_line(char *line, size_t read, CarCrashCSVRow * out) {
    if (out == NULL) return false;
    if (line == NULL) return false;
    if (read < 9) return false;

    size_t off = 0;
    int64_t fields[9] = { 0 };

    // special case, acc is used as index
    VehicleId vehicle_id = {0};

    for (int i = 0; i < 9; i++) {
        // consume headline spaces **just in case**
        while (off < read && line[off] == ' ') {
            off++;
        }

        size_t start = off;

        int64_t acc = 0;
        bool minus_flag = false;

        if (i == 2) {
            // special case for possibly alpha-numeric vehicle id
            while (off < read && (isalnum((unsigned char)line[off]) || line[off] == '-')) {
                vehicle_id[acc++] = line[off++];
                if (acc == sizeof(vehicle_id)) {
                    // out of bounds
                    return false;
                }
                vehicle_id[acc] = '\0';
            }
        } else {
            while (off < read && (isdigit((unsigned char)line[off]) || line[off] == '-')) {
                if (line[off] == '-') {
                    if (off == start) {
                        minus_flag = true;
                    } else {
                        return false; // malformed, found a minus in between digits
                    }
                } else {
                    // overflow protection
                    if (acc > (INT64_MAX / 10) - 9) {
                        return false;
                    }
                    acc = acc * 10 + (int64_t)(line[off] - '0');
                }
                off++;
            }
        }

        if ((!minus_flag && off == start) || (minus_flag && off == start + 1)) {
            return false; // nothing consumed
        }

        fields[i] = (minus_flag) ? -acc : acc;

        if (i < 8) {
            if (off >= read || line[off] != ';') {
                return false; // field must be followed by ';'
            }
            off++; // skip ';'
        }
    }

    while (off < read) {
        char c = line[off++];
        if (c != '\r' && c != '\n') {
            return false;
        }
    }

    if (
        !fits_int16(fields[0])  || // year
        !fits_uint32(fields[1]) || // collision_id
        //!fits_int8(fields[2])   || // vehicle_id
        !fits_int8(fields[3])   || // location
        !fits_int8(fields[4])   || // user_type
        !fits_int8(fields[5])   || // severity
        !fits_int8(fields[6])   || // gender
        !fits_int16(fields[7])  || // birth_year
        !fits_int8(fields[8])      // purpose
    ) return false;

    out->year           = (int16_t )fields[0];
    out->collision_id   = (uint32_t)fields[1];
    //out->vehicle_id     = (uint8_t )fields[2];
    memcpy(out->vehicle_id, vehicle_id, sizeof(vehicle_id));
    out->location       = (int8_t  )fields[3];
    out->user_type      = (int8_t  )fields[4];
    out->severity       = (int8_t  )fields[5];
    out->gender         = (int8_t  )fields[6];
    out->birth_year     = (int16_t )fields[7];
    out->purpose        = (int8_t  )fields[8];

    return true;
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