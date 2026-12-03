#include "worst_year.h"
#include "year_data/statistics_year.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int worstCrash(YearDataBucket *bucket){
    int most = count_crashes(bucket, START_YEAR);
    int worst=START_YEAR;
    for (int16_t i = 1; i < NUM_YEARS; i++) {
        if (count_crashes(bucket, START_YEAR + i) > most) {
            worst = START_YEAR + i;
        }
    }
    return worst;
}

int bestCrash(YearDataBucket *bucket) {
    int least = count_crashes(bucket, START_YEAR);
    int best = START_YEAR;
    for(int16_t i = 1; i < NUM_YEARS; i++) {
        if(count_crashes(bucket, START_YEAR + i) < least){
            best = START_YEAR+i;
        }
    }
    return best;
}