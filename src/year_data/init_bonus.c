#include "init_bonus.h"
#include "year_data.h"
#include "year_data/statistics_year.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>



Extrem* initAcc(YearDataBucket* bucket){
    Extrem* initAcc = malloc(sizeof(Extrem));
    initAcc->worst->year = START_YEAR;
    initAcc->best->year = START_YEAR;
    initAcc->worst->number = count_crashes(bucket, START_YEAR);
    initAcc->best->number = count_crashes(bucket, START_YEAR);
    return initAcc;
}

Extrem* initDeath(YearDataBucket* bucket, SeverityReport start){
    Extrem* initDeath = malloc(sizeof(Extrem));
    initDeath->worst->year = START_YEAR;
    initDeath->best->year = START_YEAR;
    initDeath->worst->number = start.killed;
    initDeath->best->number = start.killed;
    return initDeath;
}

Extrem* initSlight(YearDataBucket* bucket, SeverityReport start){
    Extrem* initSl = malloc(sizeof(Extrem));
    initSl->worst->year = START_YEAR;
    initSl->best->year = START_YEAR;
    initSl->worst->number = start.slightly_injured;
    initSl->best->number = start.slightly_injured;
    return initSl;
}

Extrem* initSever(YearDataBucket* bucket, SeverityReport start){
    Extrem* initSv = malloc(sizeof(Extrem));
    initSv->worst->year = START_YEAR;
    initSv->best->year = START_YEAR;
    initSv->worst->number = start.seriously_injured;
    initSv->best->number = start.seriously_injured;
    return initSv;
}

Extrem* initUn(YearDataBucket* bucket, SeverityReport start){
    Extrem* initN = malloc(sizeof(Extrem));
    initN->worst->year = START_YEAR;
    initN->best->year = START_YEAR;
    initN->worst->number = start.unharmed;
    initN->best->number = start.unharmed;
    return initN;
}


yearBonus* initBonus(YearDataBucket* bucket){
    yearBonus* initial = malloc(sizeof(yearBonus));
    SeverityReport start = get_severity_report(bucket, START_YEAR);
    initial->Acc = initAcc(bucket/*, start*/);
    initial->Death = initDeath(bucket, start);
    initial->SlightlyH = initSlight(bucket, start);
    initial->SeverelyH = initSever(bucket, start);
    initial->Unharmed = initUn(bucket, start);
    return initial;
}