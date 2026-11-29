#pragma once

#include <stdio.h>
#include <stdint.h>
#include "year_data.h"
#include "year_data_crash.h"


typedef struct SeverityReport_s {
    int unharmed;          // = 1
    int killed;            // = 2
    int seriously_injured; // = 3
    int slightly_injured;  // = 4

    int total_count;
} SeverityReport;

SeverityReport get_severity_report(YearDataBucket *bucket, int16_t year);
int count_crashes(YearDataBucket *bucket, int16_t year);