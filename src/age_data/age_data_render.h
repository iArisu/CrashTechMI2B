#pragma once

#include "display/modals/modal.h"
#include "age_data/age_data_list.h"


/**
 * Represents the statistics mode selected by the user.
 */
typedef enum StatisticsMode_e {
    BY_USER_LOCATION,   // by user location and age
    BY_USER_GENDER,     // by user gender   and age
} StatisticsMode;

typedef struct RenderData_s {
    const AgeDataNode *list;
    StatisticsMode mode;
    StatFilter filter;
    size_t step;
} RenderData;



ModalResult age_data_show_graph(RenderData *data);