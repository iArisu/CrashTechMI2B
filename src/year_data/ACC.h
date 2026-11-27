#pragma once

#include <stdio.h>
#include <stdint.h>
#include "load.h"

typedef struct acc{
    BulkLoadedCarCrashCSVRow accident;
    struct acc* next;
} Accident;