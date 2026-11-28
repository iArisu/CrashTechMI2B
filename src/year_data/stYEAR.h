#pragma once

#include <stdio.h>
#include <stdint.h>
#include "constants.h"
#include "year_data_crash.h"


typedef struct SeverityReport_s {
    int unharmed;          // = 1
    int killed;            // = 2
    int seriously_injured; // = 3
    int slightly_injured;  // = 4

    int total_count;
} SeverityReport;

SeverityReport get_severity_report(YDCrashNode* year_bucket[NUM_YEARS], int year);
int count_crashes(YDCrashNode* year_bucket[NUM_YEARS], int year);