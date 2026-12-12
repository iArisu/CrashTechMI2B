#include "init_bonus.h"
#include "year_data.h"
#include "year_data/statistics_year.h"

#include <stdlib.h>


Extrem *allocate_extremum() {
    Extrem *extrem = malloc(sizeof(Extrem));
    if (extrem == NULL) {
        fprintf(stderr, "allocate_extremum: Erreur d'allocation mémoire pour Extrem\n");
        exit(EXIT_FAILURE);
    }

    extrem->worst = malloc(sizeof(yearCrashReport));
    extrem->best = malloc(sizeof(yearCrashReport));

    if (extrem->worst == NULL || extrem->best == NULL) {
        fprintf(stderr, "allocate_extremum: Erreur d'allocation mémoire pour yearCrashReport\n");

        if (extrem->worst != NULL) free(extrem->worst);
        if (extrem->best != NULL) free(extrem->best);
        free(extrem);
        exit(EXIT_FAILURE);
    }

    return extrem;
}


Extrem* initAcc(YearDataBucket* bucket){
    Extrem* initAcc = allocate_extremum();

    initAcc->worst->year = START_YEAR;
    initAcc->best->year = START_YEAR;
    initAcc->worst->number = count_crashes(bucket, START_YEAR);
    initAcc->best->number = count_crashes(bucket, START_YEAR);
    return initAcc;
}

Extrem* initDeath(SeverityReport* start){
    Extrem* initDeath = allocate_extremum();
    initDeath->worst->year = START_YEAR;
    initDeath->best->year = START_YEAR;
    initDeath->worst->number = start->killed;
    initDeath->best->number = start->killed;
    return initDeath;
}

Extrem* initSlight(SeverityReport* start){
    Extrem* initSl = allocate_extremum();
    initSl->worst->year = START_YEAR;
    initSl->best->year = START_YEAR;
    initSl->worst->number = start->slightly_injured;
    initSl->best->number = start->slightly_injured;
    return initSl;
}

Extrem* initSever(SeverityReport* start){
    Extrem* initSv = allocate_extremum();
    
    initSv->worst->year = START_YEAR;
    initSv->best->year = START_YEAR;
    initSv->worst->number = start->seriously_injured;
    initSv->best->number = start->seriously_injured;
    return initSv;
}

Extrem* initUn(SeverityReport* start){
    Extrem* initN = allocate_extremum();

    initN->worst->year = START_YEAR;
    initN->best->year = START_YEAR;
    initN->worst->number = start->unharmed;
    initN->best->number = start->unharmed;
    return initN;
}


yearBonus* initBonus(YearDataBucket* bucket){
    yearBonus* initial = malloc(sizeof(yearBonus));
    
    if (initial == NULL) {
        fprintf(stderr, "initBonus: Erreur d'allocation mémoire pour yearBonus\n");
        exit(EXIT_FAILURE);
    }

    SeverityReport initRep = get_severity_report(bucket, START_YEAR);
    initial->Acc = initAcc(bucket);
    initial->Death = initDeath(&initRep);
    initial->SlightlyH = initSlight(&initRep);
    initial->SeverelyH = initSever(&initRep);
    initial->Unharmed = initUn(&initRep);
    return initial;
}