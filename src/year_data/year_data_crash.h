#pragma once

#include <stdio.h>
#include <stdint.h>

#include "constants.h"

typedef struct YDCrashNode_s {
    uint32_t collision_id;
    uint8_t severity;

    struct YDCrashNode_s* next;
} YDCrashNode;

// (YearDataCrash *)[NUM_YEARS]
YDCrashNode **load_crashes_by_year(FILE *file);

void free_crashes_by_year(YDCrashNode *array[NUM_YEARS]);