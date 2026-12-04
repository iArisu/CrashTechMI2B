#pragma once

#include <stdlib.h>

#include "crash_data/crash_data_avl.h"


void count_deadsplace(const CrashDataAVL *node, size_t *deaths_out, size_t *deaths_deadsplace_out);
void count_deadsplace_recursive(const CrashDataAVL *node, bool match_year, int16_t year, size_t *deaths_out, size_t *deaths_deadsplace_out);
