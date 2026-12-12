#pragma once

#include <stdio.h>
#include <stdint.h>

#include "year_data.h"
#include "load.h"

typedef struct YearDataCrashNode_s {
    uint32_t collision_id;
    CrashSeverity severity;

    struct YearDataCrashNode_s* next;
} YearDataCrashNode;

typedef struct YearDataBucket_s {
    // Array of N=NUM_YEARS linked-lists (by pointer : YearDataCrash *)
    // index is 'year - START_YEAR', bound checked
    YearDataCrashNode *years[NUM_YEARS];
} YearDataBucket;

/**
 * Loads the crash data from a CSV file and organizes it by year.
 * 
 * @param file The CSV file to load from.
 * @param failed The pointer to the number of failed rows (can be NULL, else must be 0 initially).
 * 
 * @warning This function will never return NULL, instead the program
 * will be terminated.
 */
YearDataBucket *load_crashes_by_year(FILE *file, int *failed);

void free_crashes_by_year(YearDataBucket *bucket);