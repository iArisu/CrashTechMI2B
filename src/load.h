#pragma once

#include <stdint.h>
#include <stdio.h>

typedef char VehicleId[8];

typedef struct CarCrashCSVRow_s {
    uint32_t collision_id;
    int16_t year;
    int16_t birth_year;
    int8_t purpose;
    
    // Ambiguous. 
    // Example shows alpha-numeric and real 
    // data is numeric only, assume both.
    VehicleId vehicle_id;

    int8_t location;
    int8_t user_type;
    int8_t severity;
    int8_t gender;
} CarCrashCSVRow;

int read_crash_row(FILE *file, CarCrashCSVRow *out);