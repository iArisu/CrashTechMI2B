#pragma once

#include <stdint.h>
#include <stdint.h>
#include <stdio.h>


typedef enum GenderQuery_e {
    GENDER_MALE,
    GENDER_FEMALE,
    GENDER_OTHER,
    GENDER_ALL
} GenderQuery;

typedef struct GenderStatistics_s {
    int total_count;
    int driver_count;
    int passenger_count;
    int pedestrian_count;
} GenderStatistics;

typedef struct AgeDataNode_s{
    int16_t age;
    GenderStatistics males, females, others;

    struct AgeDataNode_s *next;
} AgeDataNode;


AgeDataNode *age_data_load(FILE *file);
void age_data_free(AgeDataNode *list);

AgeDataNode *age_data_create_node(int16_t age);
AgeDataNode *age_data_find_age(AgeDataNode *list, int16_t age);



