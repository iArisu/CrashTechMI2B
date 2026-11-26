#pragma once

#include <stdint.h>
#include <stdio.h>

typedef struct BulkLoadedCarCrashCSVRow_s {
    uint32_t year;
    uint32_t birth_year;
    uint32_t collision_id;
    int16_t purpose;
    uint8_t vehicle_id;
    uint8_t location;
    uint8_t user_type;
    uint8_t severity;
    uint8_t gender;
} CarCrashCSVRow;

int read_crash_row(FILE *file, CarCrashCSVRow *out);