#pragma once

#include <stdio.h>
#include <stdint.h>

#include "constants.h"

typedef struct YearDataCrashNode_s {
    uint32_t collision_id;
    int8_t severity;

    struct YearDataCrashNode_s* next;
} YearDataCrashNode;

typedef struct YearDataBucket_s {
    // Array of N=NUM_YEARS linked-lists (by pointer : YearDataCrash *)
    // index is 'year - START_YEAR', bound checked
    YearDataCrashNode *years[NUM_YEARS];
} YearDataBucket;

YearDataBucket *load_crashes_by_year(FILE *file);

void free_crashes_by_year(YearDataBucket *bucket);