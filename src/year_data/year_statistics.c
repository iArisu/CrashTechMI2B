#include "year_statistics.h"

#include <stdio.h>
#include <stdlib.h>

#include "year_data.h"
#include "year_data_crash.h"



SeverityReport *get_severity_report(YearDataBucket *bucket, int16_t year) {
    if (year < START_YEAR || year > END_YEAR) {
        fprintf(stderr, "get_severity_report: année invalide %d (doit être entre %d et %d)\n", year, START_YEAR, END_YEAR);
        exit(EXIT_FAILURE);
    }


    SeverityReport *report = calloc(1, sizeof(SeverityReport));
    if (report == NULL) {
        fprintf(stderr, "get_severity_report: Erreur d'allocation mémoire pour SeverityReport\n");
        exit(EXIT_FAILURE);
    }

    report->year = year;

    const YearDataCrashNode *year_node = bucket->years[year - START_YEAR];
    if (year_node == NULL) {
        // All report counters remain zero for a year with no matching events.
        return report;
    }


    const YearDataCrashNode *iter = year_node;
    while (iter != NULL) {
        if (iter->severity == SEVERITY_UNHARMED)          report->unharmed++;
        if (iter->severity == SEVERITY_KILLED)            report->killed++;
        if (iter->severity == SEVERITY_SERIOUSLY_INJURED) report->severely_injured++;
        if (iter->severity == SEVERITY_SLIGHTLY_INJURED)  report->slightly_injured++;
        
        report->total_count++;   /*     total count   */

        iter = iter->next;
    }

    report->total_unique_collisions = count_crashes(bucket, year);

    return report;
}

void free_severity_report(SeverityReport *report) {
    if (report != NULL) {
        free(report);
    }
}


int count_crashes(YearDataBucket *bucket, int16_t year) {
    int index = year - START_YEAR;
    if (index < 0 || index >= NUM_YEARS || bucket->years[index] == NULL) {
        return 0;
    }

    YearDataCrashNode *iter = bucket->years[index];

    int crash_count = 1; // initial, since we iter by iter->next
    
    // since the list is sorted, this effectively acounts for dupes
    while (iter->next != NULL) {
        if (iter->next->collision_id != iter->collision_id) {
            crash_count++;
        }

        iter = iter->next;
    }

    return crash_count;
}