#pragma once

#include <stdlib.h>
#include <stdio.h>

#include "load.h"
#include "stYEAR.h"

Accident* insertAccident(Accident* tab, CarCrashCSVRow row);
Accident* createTab(FILE* f);