#include "stYEAR.h"

#include <stdlib.h>

#include "year_data.h"


int count_crashes(YDCrashNode *year_bucket[NUM_YEARS], int year) {
    int index = year - START_YEAR;
    if (index < 0 || index >= NUM_YEARS || year_bucket[index] == NULL) {
        //printf("Il n'y a pas eu d'accidents routiers en %d.\n", year);
        return -1;
    }

    YDCrashNode *cur = year_bucket[index];

    int crash_count = 1; // initial, since we iter by cur->next
    
    // since the list is sorted, this effectively acounts for dupes
    while (cur->next != NULL) {
        if (cur->next->collision_id != cur->collision_id) {
            crash_count++;
        }

        cur = cur->next;
    }

    //printf("En %d, il y a eu %d accidents.\n", year, crash);
    return crash_count;
}

SeverityReport get_severity_report(YDCrashNode *year_bucket[NUM_YEARS], int year) {
    int index = year - START_YEAR;

    if (index < 0 || index >= NUM_YEARS || year_bucket[index] == NULL) {
        exit(2);
    }

    SeverityReport report = {0}; // set all fields to 0

    YDCrashNode* cur = year_bucket[index];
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