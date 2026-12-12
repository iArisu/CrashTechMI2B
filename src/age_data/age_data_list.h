#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>



#define GENDER_NONE     (int)0x0
#define GENDER_MALE     (int)0x1
#define GENDER_FEMALE   (int)0x2
#define GENDER_OTHER    (int)0x4
#define GENDER_ALL      (GENDER_MALE | GENDER_FEMALE | GENDER_OTHER)

#define POS_NONE        (int)0x0
#define POS_DRIVER      (int)0x1
#define POS_PASSENGER   (int)0x2
#define POS_PEDESTRIAN  (int)0x4
#define POS_ALL         (POS_DRIVER | POS_PASSENGER | POS_PEDESTRIAN)


typedef struct StatFilter_s {
    int gender;
    int location;
} StatFilter;



typedef struct GenderStatistics_s {
    int driver_count;
    int passenger_count;
    int pedestrian_count;
} GenderStatistics;

typedef struct AgeDataNode_s {
    int16_t age;

    GenderStatistics stats_male;
    GenderStatistics stats_female;
    GenderStatistics stats_other;

    struct AgeDataNode_s *next;
} AgeDataNode;


/**
 * Constructs an AgeDataNode linked list from a given CSV file.
 * If loading fails for any reason, this function will terminate 
 * the program.
 * 
 * @param failed The pointer to the number of failed rows (can be NULL, else must be 0 initially).
 * 
 * @warning This function will never return NULL, instead the program 
 * will be terminated..
 * 
 * @warning Passing file = NULL is treated as an error.
 */
AgeDataNode *age_data_load(FILE *file, int *failed);

/**
 * Frees the AgeDataNode linked list passed in parameter.
 * 
 * @note Passing NULL is no-op.
 */
void age_data_free(AgeDataNode *list);

/**
 * Finds a specific node, by it's matching age.
 * 
 * @note Passing NULL yields NULL.
 *       If the age is not found, yields NULL.
 */
AgeDataNode *age_data_find_age(AgeDataNode *list, int16_t age);


/**
 * Count the number of persons matching the filter at the given age.
 * AgeDataNode represents a single age and not the whole list.
 */
int age_data_count_number(
    const AgeDataNode *node,
    StatFilter filter
);




