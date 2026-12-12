#include "year_bonus.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "year_data_crash.h"
#include "year_statistics.h"


/* ========= PRIVATE DEFINITIONS ========= */

/**
 * A sentinel value to indicate that a year has not been set yet.
 */
#define YEAR_NOT_SET -1

/**
 * Helper function to replace the highest year if the new 
 * number is higher than the current highest.
 */
static void replaceHighestIfHigher(Extrem *extrem, int16_t year, int number);

/**
 * Helper function to replace the lowest year if the new
 * number is lower than the current lowest.
 */
static void replaceLowestIfLower(Extrem *extrem, int16_t year, int number);



/**
 * Helper function to account for the extremum crash count for a given year.
 * This is essentially O(n) extremum searching.
 */
static void account_extremum_crash(YearBonus* bonus, int16_t year, const SeverityReport *year_report);

/**
 * Helper function to account for the extremum deaths count for a given year.
 * This is essentially O(n) extremum searching.
 */
static void account_extremum_deaths(YearBonus* bonus, int16_t year, const SeverityReport *year_report);

/**
 * Helper function to account for the extremum unharmed count for a given year.
 * This is essentially O(n) extremum searching.
 */
static void account_extremum_unharmed(YearBonus* bonus, int16_t year, const SeverityReport *year_report);

/**
 * Helper function to account for the extremum slightly harmed count for a given year.
 * This is essentially O(n) extremum searching.
 */
static void account_extremum_slightly_harmed(YearBonus* bonus, int16_t year, const SeverityReport *year_report);

/**
 * Helper function to account for the extremum severely harmed count for a given year.
 * This is essentially O(n) extremum searching.
 */
static void account_extremum_severely_harmed(YearBonus* bonus, int16_t year, const SeverityReport *year_report);





/* ========= PUBLIC IMPLEMENTATION ========= */

YearBonus *bonus_initialize(YearDataBucket *bucket) {
    if (bucket == NULL) {
        fprintf(stderr, "bonus_initialize: bucket is NULL\n");
        exit(EXIT_FAILURE);
    }

    /* zero-initialize the bonus structure */
    YearBonus *bonus = calloc(1, sizeof(YearBonus));
    
    if (bonus == NULL) {
        fprintf(stderr, "bonus_initialize: Erreur d'allocation mémoire pour yearBonus\n");
        exit(EXIT_FAILURE);
    }

    bonus->crashes = (Extrem) {
        .highest_year.year = YEAR_NOT_SET,
        .lowest_year.year = YEAR_NOT_SET,
    };

    bonus->deaths = (Extrem) {
        .highest_year.year = YEAR_NOT_SET,
        .lowest_year.year = YEAR_NOT_SET,
    };

    bonus->slightly_injured = (Extrem) {
        .highest_year.year = YEAR_NOT_SET,
        .lowest_year.year = YEAR_NOT_SET,
    };

    bonus->severely_injured = (Extrem) {
        .highest_year.year = YEAR_NOT_SET,
        .lowest_year.year = YEAR_NOT_SET,
    };

    bonus->unharmed = (Extrem) {
        .highest_year.year = YEAR_NOT_SET,
        .lowest_year.year = YEAR_NOT_SET,
    };


    // Search the higest_year and lowest_year year
    // END_YEAR is included (<=)
    for (int16_t year = START_YEAR; year <= END_YEAR; year++) {
        if (bucket->years[year - START_YEAR] == NULL) {
            // No data for this year, skip it
            continue;
        }
        
        SeverityReport *report = get_severity_report(bucket, year);

        account_extremum_crash(bonus, year, report);

        account_extremum_deaths(bonus, year, report);
        account_extremum_unharmed(bonus, year, report);
        account_extremum_slightly_harmed(bonus, year, report);
        account_extremum_severely_harmed(bonus, year, report);

        free_severity_report(report);
    }
    return bonus;
}


void free_bonus(YearBonus *bonus) {
    if (bonus != NULL) {
        free(bonus);
    }
}



/* ========= PRIVATE IMPLEMENTATION ========= */


static void replaceHighestIfHigher(Extrem *extrem, int16_t year, int number) {
    assert(extrem != NULL);

    if (extrem->highest_year.year == YEAR_NOT_SET || number > extrem->highest_year.number) {
        extrem->highest_year.year = year;
        extrem->highest_year.number = number;
    }
}

static void replaceLowestIfLower(Extrem *extrem, int16_t year, int number) {
    assert(extrem != NULL);

    if (extrem->lowest_year.year == YEAR_NOT_SET || number < extrem->lowest_year.number) {
        extrem->lowest_year.year = year;
        extrem->lowest_year.number = number;
    }
}



static void account_extremum_crash(YearBonus *bonus, int16_t year, const SeverityReport *year_report) {
    assert(bonus != NULL);
    assert(year_report != NULL);

    // find the year with the most crashs
    replaceHighestIfHigher(&bonus->crashes, year, year_report->total_unique_collisions);

    // find the year with the least crashs
    replaceLowestIfLower(&bonus->crashes, year, year_report->total_unique_collisions);
}

static void account_extremum_deaths(YearBonus *bonus, int16_t year, const SeverityReport *year_report) {
    assert(bonus != NULL);
    assert(year_report != NULL);

    // find the year with the most deaths
    replaceHighestIfHigher(&bonus->deaths, year, year_report->killed);

    // find the year with the least deaths
    replaceLowestIfLower(&bonus->deaths, year, year_report->killed);
}

static void account_extremum_unharmed(YearBonus *bonus, int16_t year, const SeverityReport *year_report) {
    assert(bonus != NULL);
    assert(year_report != NULL);

    // find the year with the highest number of unharmed
    replaceHighestIfHigher(&bonus->unharmed, year, year_report->unharmed);

    // find the year with the lowest number of unharmed
    replaceLowestIfLower(&bonus->unharmed, year, year_report->unharmed);
}

static void account_extremum_slightly_harmed(YearBonus *bonus, int16_t year, const SeverityReport *year_report) {
    assert(bonus != NULL);
    assert(year_report != NULL);

    // find the year with the biggest number of slightly harmed person
    replaceHighestIfHigher(&bonus->slightly_injured, year, year_report->slightly_injured);

    // find the year with the smallest number of slightly harmed person
    replaceLowestIfLower(&bonus->slightly_injured, year, year_report->slightly_injured);
}

static void account_extremum_severely_harmed(YearBonus *bonus, int16_t year, const SeverityReport *year_report) {
    assert(bonus != NULL);
    assert(year_report != NULL);

    // find the year with the biggest number of severely injured person
    replaceHighestIfHigher(&bonus->severely_injured, year, year_report->severely_injured);

    // find the year with the smallest of severely injured person
    replaceLowestIfLower(&bonus->severely_injured, year, year_report->severely_injured);
}

