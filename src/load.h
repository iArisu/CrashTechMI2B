#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

/**
 * It is unclear whether the VehicleId is an int or a string.
 * In all the concrete examples, it was an int. Though, it was
 * shown with letters on paper.
 *
 * We will admit it to be up to 7 chars (+1 for 0-terminator).
 */
typedef char VehicleId[8];

/**
 * Represents a CSV row.
 */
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


/**
 * Reads a CSV row from the given file and returns it by pointer.
 *
 * @param file The file to read the row from.
 * @param out The pointer to return to.
 *
 * @return true if a row was read, false if no row can be read anymore.
 *
 * @warning When this function will eventually return false, it's the caller's
 * duty to check whether the file was fully processed (feof) or if an error
 * happened (ferror).
 *
 * @warning Passing NULL to either pointer will yield false.
 */
bool read_crash_row(FILE *file, CarCrashCSVRow *out);