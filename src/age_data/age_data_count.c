#include "age_data_count.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>


#include "age_data.h"


// private definitions

int age_data_compute_stat(AgeDataNode *node, GenderQuery gender, uintptr_t stat_offset);


// public implementation

// Get the total number of injured.
int age_data_total_count(AgeDataNode *node, GenderQuery gender) {
    return age_data_compute_stat(node, gender, offsetof(GenderStatistics, total_count));
}

// Get the total number of drivers.
int age_data_driver_count(AgeDataNode *node, GenderQuery gender) {
    return age_data_compute_stat(node, gender, offsetof(GenderStatistics, driver_count));
}

// Get the total number of passengers.
int age_data_passenger_count(AgeDataNode *node, GenderQuery gender) {
    return age_data_compute_stat(node, gender, offsetof(GenderStatistics, passenger_count));
}

// Get the total number of pedestrians.
int age_data_pedestrian_count(AgeDataNode *node, GenderQuery gender) {
    return age_data_compute_stat(node, gender, offsetof(GenderStatistics, pedestrian_count));
}


AgeDataNode *age_data_find_age(AgeDataNode *list, int age) {
    AgeDataNode *iter = list;

    while (iter != NULL && iter->age <= age) {
        if (iter->age == age) {
            return iter;
        }

        iter = iter->next;
    }

    return NULL;
}



// private implementation

int age_data_compute_stat(AgeDataNode *node, GenderQuery gender, uintptr_t stat_offset) {
    if (node == NULL) {
        return -1;
    }


    switch (gender) {
        case GENDER_MALE:
            return *(int *)((uintptr_t)&node->males + stat_offset);

        case GENDER_FEMALE:
            return *(int *)((uintptr_t)&node->females + stat_offset);

        case GENDER_OTHER:
            return *(int *)((uintptr_t)&node->others + stat_offset);

        case GENDER_ALL:
        default:
            return *(int *)((uintptr_t)&node->males + stat_offset) 
                + *(int *)((uintptr_t)&node->females + stat_offset) 
                + *(int *)((uintptr_t)&node->others + stat_offset);
    }
}
