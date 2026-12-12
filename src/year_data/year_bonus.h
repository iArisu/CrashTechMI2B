#pragma once

#include <stdlib.h>

#include "year_data_crash.h"


/**
 * Represents a local point (year, number) for a given extremum.
 * It can be either the max or the min of the computed year range.
 */
typedef struct {
    int16_t year;
    int number;
} YearCrashReport;

/**
 * An extremum for the year range, containing the highest and lowest years.
 * High != bad and Low != good, it is just a comparison of the numbers.
 * 
 * For example, the highest year for deaths is the (worst year), while 
 * the highest year for unharmed is the 'best year'.
 * 
 * Care should be taken when interpreting the data.
 */
typedef struct {
    YearCrashReport highest_year;
    YearCrashReport lowest_year;
} Extrem;

/**
 * Represents all the extremum statistics for the year range.
 * This includes the highest and lowest years for:
 * - crashes (unique collision id total),
 * - deaths
 * - slightly injured
 * - severely injured
 * - unharmed individuals.
 */
typedef struct {
    Extrem crashes;
    Extrem deaths;
    Extrem slightly_injured;
    Extrem severely_injured;
    Extrem unharmed;
} YearBonus;

/**
 * Allocates and initializes a YearBonus structure based on the given YearDataBucket.
 * The function calculates the highest and lowest years for: 
 * - crashes (unique collision id total), 
 * - deaths
 * - slightly injured
 * - severely injured
 * - unharmed individuals.
 * 
 * The return value is a malloc'ed pointer to a YearBonus structure.
 * The caller is responsible for freeing this memory using bonus_free().
 */
YearBonus *bonus_initialize(YearDataBucket *bucket);


/**
 * Frees the memory allocated for a YearBonus structure.
 */
void bonus_free(YearBonus *bonus);