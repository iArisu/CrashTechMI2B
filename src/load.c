#include "load.h"

#include <assert.h>

#include "utils/util.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>



/* ========= PRIVATE DEFINITIONS ========= */

/**
 * Returns true on success, false on fail.
 */
static bool parse_line(const char *line, size_t read, CarCrashCSVRow *out);




/* ========= PUBLIC IMPLEMENTATION ========= */

bool read_crash_row(FILE *file, CarCrashCSVRow *out, int *failed) {
    if (file == NULL || out == NULL) return false;

    // Enough to hold a line, a line bigger couldn't fit valid data.
    char buffer[512];
    
    // Parses the file line by line.
    while (fgets(buffer, sizeof(buffer), file) != NULL) {
        if (strcmp(buffer, "year;collision_id;vehicle_id;location;user_type;severity;gender;birth_year;purpose") == 0) {
            // Skip the header line.
            continue;
        }

        if (strlen(buffer) == 0 || buffer[0] == '\n' || buffer[0] == '\r') {
            // Skip empty lines.
            continue;
        }

        if (parse_line(buffer, strlen(buffer), out)) {
            return true;
        } else {
            if (failed != NULL) {
                (*failed)++;
            }
        }
    }

    return false;
}



/* ========= PRIVATE IMPLEMENTATION ========= */

static bool parse_line(const char *line, const size_t read, CarCrashCSVRow *out) {
    assert(line != NULL);
    assert(out != NULL);

    if (read < 9) {
        return false;
    }

    // Parse manually each field as an int64_t.

    size_t off = 0;
    int64_t fields[9] = { 0 };

    // special case, the actual value is stored here
    // it's the third field, i = 2
    VehicleId vehicle_id = {0};

    for (int i = 0; i < 9; i++) {
        // consume headline spaces **just in case**
        while (off < read && line[off] == ' ') {
            off++;
        }

        const size_t start = off;


        if (i == 2) {
            // Parse a vehicle id (special case).

            int64_t buffer_idx = 0;

            // special case for possibly alpha-numeric vehicle id
            while (off < read && (isalnum((unsigned char)line[off]) || line[off] == '-')) {
                vehicle_id[buffer_idx++] = line[off++];
                if (buffer_idx == sizeof(vehicle_id)) {
                    // out of bounds
                    return false;
                }
                vehicle_id[buffer_idx] = '\0';
            }
        } else {
            // Parse a normal int value.

            int64_t acc = 0;
            bool minus_flag = false;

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

            if ((!minus_flag && off == start) || (minus_flag && off == start + 1)) {
                return false; // nothing consumed
            }

            fields[i] = minus_flag ? -acc : acc;
        }

        if (i < 8) {
            if (off >= read || line[off] != ';') {
                return false; // field must be followed by ';'
            }
            off++; // skip ';'
        }
    }

    while (off < read) {
        const char c = line[off++];
        if (c != '\r' && c != '\n') {
            return false;
        }
    }


    // Check the validity of the parsed fields 
    // and fill them in the structure.

    // Raw numeric ones.
    if (
        !fits_int16(fields[0])  || // year
        !fits_uint32(fields[1]) || // collision_id
        !fits_int16(fields[7])     // birth_year
    ) {
        return false;
    }

    // Fill year, it's valid.
    out->year           = (int16_t )fields[0];

    // Fill collision_id, it's valid.
    out->collision_id   = (uint32_t)fields[1];

    // vehicle_id is always valid.
    memcpy(out->vehicle_id, vehicle_id, sizeof(vehicle_id));


    // location
    switch (fields[3]) {
        case 1:  out->location = USER_LOCATION_DRIVER;     break;
        case 2:  out->location = USER_LOCATION_FRONT_PASSENGER;  break;
        case 10: out->location = USER_LOCATION_PEDESTRIAN; break;
        default: out->location = USER_LOCATION_OTHER;      break;
    }

    // user_type
    switch (fields[4]) {
        case 1:  out->user_type = USER_TYPE_DRIVER;     break;
        case 2:  out->user_type = USER_TYPE_PASSENGER;  break;
        case 3:  out->user_type = USER_TYPE_PEDESTRIAN; break;
        default: return false; // invalid, discard
    }

    // severity
    switch (fields[5]) {
        case 1:  out->severity = SEVERITY_UNHARMED;          break;
        case 2:  out->severity = SEVERITY_KILLED;            break;
        case 3:  out->severity = SEVERITY_SERIOUSLY_INJURED; break;
        case 4:  out->severity = SEVERITY_SLIGHTLY_INJURED;  break;
        default: return false; // invalid, discard
    }

    // gender
    switch (fields[6]) {
        case 1:  out->gender = USER_GENDER_MALE;     break;
        case 2:  out->gender = USER_GENDER_FEMALE;   break;
        default: out->gender = USER_GENDER_OTHER;  break;
    }


    // Fill birth_year, it's valid.
    out->birth_year     = (int16_t )fields[7];

    // purpose
    switch (fields[8]) {
        case -1: 
        case 0:  out->purpose = PURPOSE_UNKNOWN;            break;

        case 1:  out->purpose = PURPOSE_HOME_TO_WORK;       break;
        case 2:  out->purpose = PURPOSE_HOME_TO_SCHOOL;     break;
        case 3:  out->purpose = PURPOSE_HOME_TO_SHOPPING;   break;
        case 4:  out->purpose = PURPOSE_BUSINESS_TRIP;      break;
        case 5:  out->purpose = PURPOSE_HOBBIES;            break;

        case 6:
        default: out->purpose = PURPOSE_OTHERS;             break;
    }


    return true;
}

