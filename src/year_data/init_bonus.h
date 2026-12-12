#pragma once

#include <stdlib.h>
#include <stdio.h>

#include "year_data_crash.h"
#include "statistics_year.h"


typedef struct {
    int16_t year;
    int number;
} yearCrashReport;

typedef struct {
    yearCrashReport* worst; //worst year
    yearCrashReport* best; //best year
} Extrem;

typedef struct {
    Extrem* Acc;
    Extrem* Death;
    Extrem* SlightlyH;
    Extrem* SeverelyH;
    Extrem* Unharmed;
} yearBonus;


Extrem* initAcc(YearDataBucket* bucket);

Extrem* initDeath(SeverityReport* start);

Extrem* initSlight(SeverityReport* start);

Extrem* initSever(SeverityReport* start);

Extrem* initUn(SeverityReport* start);


yearBonus* initBonus(YearDataBucket* bucket);