#include "init_bonus.h"
#include "year_data.h"
#include "year_data/statistics_year.h"

#include <stdlib.h>



Extrem* initAcc(YearDataBucket* bucket){
    Extrem* initAcc = malloc(sizeof(Extrem));
    initAcc->worst = malloc(sizeof(yearCrashReport));
    initAcc->best = malloc(sizeof(yearCrashReport));
    initAcc->worst->year = START_YEAR;
    initAcc->best->year = START_YEAR;
    initAcc->worst->number = count_crashes(bucket, START_YEAR);
    initAcc->best->number = count_crashes(bucket, START_YEAR);
    return initAcc;
}

Extrem* initDeath(SeverityReport* start){
    Extrem* initDeath = malloc(sizeof(Extrem));
    initDeath->worst = malloc(sizeof(yearCrashReport));
    initDeath->best = malloc(sizeof(yearCrashReport));
    initDeath->worst->year = START_YEAR;
    initDeath->best->year = START_YEAR;
    initDeath->worst->number = start->killed;
    initDeath->best->number = start->killed;
    return initDeath;
}

Extrem* initSlight(SeverityReport* start){
    Extrem* initSl = malloc(sizeof(Extrem));
    initSl->worst = malloc(sizeof(yearCrashReport));
    initSl->best = malloc(sizeof(yearCrashReport));
    initSl->worst->year = START_YEAR;
    initSl->best->year = START_YEAR;
    initSl->worst->number = start->slightly_injured;
    initSl->best->number = start->slightly_injured;
    return initSl;
}

Extrem* initSever(SeverityReport* start){
    Extrem* initSv = malloc(sizeof(Extrem));
    initSv->worst = malloc(sizeof(yearCrashReport));
    initSv->best = malloc(sizeof(yearCrashReport));
    initSv->worst->year = START_YEAR;
    initSv->best->year = START_YEAR;
    initSv->worst->number = start->seriously_injured;
    initSv->best->number = start->seriously_injured;
    return initSv;
}

Extrem* initUn(SeverityReport* start){
    Extrem* initN = malloc(sizeof(Extrem));
    initN->worst = malloc(sizeof(yearCrashReport));
    initN->best = malloc(sizeof(yearCrashReport));
    initN->worst->year = START_YEAR;
    initN->best->year = START_YEAR;
    initN->worst->number = start->unharmed;
    initN->best->number = start->unharmed;
    return initN;
}


yearBonus* initBonus(YearDataBucket* bucket){
    yearBonus* initial = malloc(sizeof(yearBonus));
    SeverityReport initRep = get_severity_report(bucket, START_YEAR);
    initial->Acc = initAcc(bucket);
    initial->Death = initDeath(&initRep);
    initial->SlightlyH = initSlight(&initRep);
    initial->SeverelyH = initSever(&initRep);
    initial->Unharmed = initUn(&initRep);
    return initial;
}