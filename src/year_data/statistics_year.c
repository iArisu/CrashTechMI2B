#include "statistics_year.h"

#include <stdio.h>
#include <stdlib.h>

#include "year_data.h"
#include "year_data_crash.h"


int count_crashes(YearDataBucket *bucket, int16_t year) {
    int index = year - START_YEAR;
    if (index < 0 || index >= NUM_YEARS || bucket->years[index] == NULL) {
        return 0;
    }

    YearDataCrashNode *cur = bucket->years[index];

    int crash_count = 1; // initial, since we iter by cur->next
    
    // since the list is sorted, this effectively acounts for dupes
    while (cur->next != NULL) {
        if (cur->next->collision_id != cur->collision_id) {
            crash_count++;
        }

        cur = cur->next;
    }

    return crash_count;
}

SeverityReport get_severity_report(YearDataBucket *bucket, int16_t year) {
    int16_t index = year - START_YEAR;

    if (index < 0 || index >= NUM_YEARS) {
        fprintf(stderr, "get_severity_report: année en dehors de la tranch [%d;%d]\n", START_YEAR, END_YEAR);
        exit(EXIT_FAILURE);
    }


    if (bucket->years[index] == NULL) {
        return (SeverityReport){0}; // return a report with all fields set to 0
    }

    SeverityReport report = {0}; // set all fields to 0

    YearDataCrashNode *cur = bucket->years[index];
    while (cur != NULL) {
        if (cur->severity == 1) /*      unharmed     */ report.unharmed++;
        if (cur->severity == 2) /*       killed      */ report.killed++;
        if (cur->severity == 3) /* seriously injured */ report.seriously_injured++;
        if (cur->severity == 4) /*  slightly injured */ report.slightly_injured++;
        
        report.total_count++;   /*     total count   */

        cur = cur->next;
    }

    return report;
}