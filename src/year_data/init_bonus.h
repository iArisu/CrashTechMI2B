#pragma once

#include <stdio.h>
#include <stdlib.h>

#include "year_data/statistics_year.h"
#include "year_data_crash.h"



typedef struct {
    int16_t year;
    int16_t number;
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

Extrem* initDeath(YearDataBucket* bucket, SeverityReport start);

Extrem* initSlight(YearDataBucket* bucket, SeverityReport start);

Extrem* initSever(YearDataBucket* bucket, SeverityReport start);

Extrem* initUn(YearDataBucket* bucket, SeverityReport start);


yearBonus* initBonus(YearDataBucket* bucket);