#include "age_data_count.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>


#include "age_data.h"


static int age_data_count(GenderStatistics *stats, UserPositionQuery type);

int age_data_compute_stat(AgeDataNode *node, GenderQuery gender, UserPositionQuery type) {
    if (node == NULL) {
        return -1;
    }

    switch (gender) {
        case GENDER_MALE:
        case GENDER_FEMALE:
        case GENDER_OTHER:
            return age_data_count(&node->stats[gender], type);

        case GENDER_ALL:
            return age_data_count(&node->stats[GENDER_MALE], type) +
                age_data_count(&node->stats[GENDER_FEMALE], type) +
                age_data_count(&node->stats[GENDER_OTHER], type);
        default:
            return -1;
    }
}

AgeDataNode *age_data_find_age(AgeDataNode *list, int16_t age) {
    AgeDataNode *iter = list;

    while (iter != NULL && iter->age <= age) {
        if (iter->age == age) {
            return iter;
        }

        iter = iter->next;
    }

    return NULL;
}

static int age_data_count(GenderStatistics *stats, UserPositionQuery type) {
    switch (type) {
        case POS_DRIVER:
        case POS_PASSENGER:
        case POS_PEDESTRIAN:
            return stats->counts[type];
        case POS_ALL:
            return stats->counts[POS_DRIVER] + 
                stats->counts[POS_PASSENGER] + 
                stats->counts[POS_PEDESTRIAN];
        default:
            return -1;
    }
}