#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>


#define GENDER_COUNT  3
#define GENDER_MALE_IDX     (int)0
#define GENDER_FEMALE_IDX   (int)1
#define GENDER_OTHER_IDX    (int)2

#define GENDER_NONE     (int)0x0
#define GENDER_MALE     (int)0x1
#define GENDER_FEMALE   (int)0x2
#define GENDER_OTHER    (int)0x4
#define GENDER_ALL      (GENDER_MALE | GENDER_FEMALE | GENDER_OTHER)

typedef int GenderQuery;


#define POS_COUNT  3
#define POS_DRIVER_IDX     (int)0
#define POS_PASSENGER_IDX  (int)1
#define POS_PEDESTRIAN_IDX (int)2

#define POS_NONE     (int)0x0
#define POS_DRIVER      (int)0x1
#define POS_PASSENGER   (int)0x2
#define POS_PEDESTRIAN  (int)0x4
#define POS_ALL         (POS_DRIVER | POS_PASSENGER | POS_PEDESTRIAN)

typedef int UserPositionQuery;


typedef struct GenderStatistics_s {
    int counts[POS_COUNT];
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




