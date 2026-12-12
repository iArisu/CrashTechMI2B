#pragma once

#include <stdint.h>
#include "year_data_crash.h"


typedef struct SeverityReport_s {
    int unharmed;          // = 1
    int killed;            // = 2
    int severely_injured; // = 3
    int slightly_injured;  // = 4

    int total_count;

    // Number of unique collisions in the year.
    // Note: each collision can have multiple victims.
    int total_unique_collisions;

    // the year for which this report is generated.
    int16_t year;
} SeverityReport;


SeverityReport *get_severity_report(YearDataBucket *bucket, int16_t year);

void free_severity_report(SeverityReport *report);

int count_crashes(YearDataBucket *bucket, int16_t year);