#pragma once

#include "init_bonus.h"
#include "year_bonus.h"
#include "year_data/statistics_year.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct RenderData_s {
    int16_t year, nb_crashes;
} RenderData;

void display_Bonus(YearDataBucket* bucket);