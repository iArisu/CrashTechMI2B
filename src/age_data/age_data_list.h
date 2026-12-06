#pragma once

#include <stdint.h>
#include <stdio.h>


// sentinel
#define GENDER_COUNT  3
typedef enum GenderQuery_e {
    GENDER_MALE = 0,
    GENDER_FEMALE = 1,
    GENDER_OTHER = 2,
    GENDER_ALL,
} GenderQuery;

// sentinel
#define TYPE_COUNT 3
typedef enum UserPositionQuery_e {
    POS_DRIVER = 0,
    POS_PASSENGER = 1,
    POS_PEDESTRIAN = 2,
    POS_ALL,
} UserPositionQuery;

typedef struct GenderStatistics_s {
    int counts[TYPE_COUNT];
} GenderStatistics;

typedef struct AgeDataNode_s {
    int16_t age;

    GenderStatistics stats[GENDER_COUNT];

    struct AgeDataNode_s *next;
} AgeDataNode;


AgeDataNode *age_data_load(FILE *file);
void age_data_free(AgeDataNode *list);

AgeDataNode *age_data_find_age(AgeDataNode *list, int16_t age);
int age_data_compute_stat(
    const AgeDataNode *node,
    GenderQuery gender,
    UserPositionQuery type
);




