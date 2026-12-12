#pragma once


#include "age_data/age_data_list.h"


/**
 * Represents the user-choosed statistics mode.
 */
typedef enum StatisticsMode_e {
    BY_USER_LOCATION,   // by user location and age
    BY_USER_GENDER,     // by user gender   and age
} StatisticsMode;

typedef struct RenderData_s {
    const AgeDataNode *list;
    StatisticsMode mode;
    StatFilter filter;
    int step;
} RenderData;



ModalResult age_data_show_graph(const RenderData *data);