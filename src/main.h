#pragma once

#include <stdio.h>

// In this file we define was statistics modes are 
// recognized as valid ones. Each one is implemented 
// in a separate .c file that includes this header.

/**
 * YEAR_DATA mode's main.
 * 
 * @param file The CSV file to load.
 * @returns libc exit code: EXIT_SUCCESS / EXIT_FAILURE
 */
int main_year_data(FILE *file);

/**
 * AGE_DATA mode's main.
 * 
 * @param file The CSV file to load.
 * @returns libc exit code: EXIT_SUCCESS / EXIT_FAILURE
 */
int main_age_data(FILE *file);

/**
 * CRASH_DATA mode's main. 
 * 
 * @param file The CSV file to load.
 * @returns libc exit code: EXIT_SUCCESS / EXIT_FAILURE
 */
int main_crash_data(FILE *file);

/**
 * PLACE_DU_MORT mode's main. 
 * 
 * @param file The CSV file to load.
 * @returns libc exit code: EXIT_SUCCESS / EXIT_FAILURE
 */
int main_dead_mans_place(FILE *file);