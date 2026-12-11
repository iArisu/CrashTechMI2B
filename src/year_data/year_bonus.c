#include "init_bonus.h"
#include "year_bonus.h"
#include "year_data/statistics_year.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

yearBonus* bonusAcc(YearDataBucket* bucket, int16_t y1,yearBonus* bonus) {
    // find the year with the most crashs
    if(count_crashes(bucket, y1) > bonus->Acc->worst->number){
        bonus->Acc->worst->year = y1;
        bonus->Acc->worst->number = count_crashes(bucket, y1);
    }
    // find the year with the least crashs
    else if(count_crashes(bucket, y1) < bonus->Acc->best->number){
        bonus->Acc->best->year = y1;
        bonus->Acc->best->number = count_crashes(bucket, y1);
    }
    return bonus;
}

yearBonus* bonusDeath(YearDataBucket* bucket, int16_t y1, yearBonus* bonus){
    SeverityReport current = get_severity_report(bucket, y1);
    // find the year with the most deaths
    if (current.killed > bonus->Death->worst->number){
        bonus->Death->worst->year = y1;
        bonus->Death->worst->number = current.killed;
    }
    // find the year with the least deaths
    else if(current.killed < bonus->Death->worst->number){
        bonus->Death->best->year = y1;
        bonus->Death->best->number = current.killed;
    }
    return bonus;
}

yearBonus* bonusUnharmed(YearDataBucket* bucket, int16_t y2, yearBonus* bonus){
    SeverityReport current = get_severity_report(bucket, y2);
    // find the year with the smallest number of unharmed
    if (current.unharmed < bonus->Unharmed->worst->number){
        bonus->Unharmed->worst->year = y2;
        bonus->Unharmed->worst->number = current.unharmed;
    }
    // find the year with the biggest number of unharmed
    else if(current.unharmed > bonus->Unharmed->worst->number){
        bonus->Unharmed->best->year = y2;
        bonus->Unharmed->best->number = current.unharmed;
    }
    return bonus;
}

yearBonus* bonusSlight(YearDataBucket* bucket, int16_t y3, yearBonus* bonus){
    SeverityReport current = get_severity_report(bucket, y3);
    // find the year with the biggest number of slightly harmed person
    if (current.slightly_injured > bonus->SlightlyH->worst->number){
        bonus->SlightlyH->worst->year = y3;
        bonus->SlightlyH->worst->number = current.slightly_injured;
    }
    // find the year with the smallest number of slightly harmed person
    else if(current.slightly_injured < bonus->SlightlyH->worst->number){
        bonus->SlightlyH->best->year = y3;
        bonus->SlightlyH->best->number = current.slightly_injured;
    }
    return bonus;
}

yearBonus* bonusSeverely(YearDataBucket* bucket, int16_t y4, yearBonus* bonus){
    SeverityReport current = get_severity_report(bucket, y4);
    // find the year with the biggest number of severely injured person
    if (current.seriously_injured > bonus->SeverelyH->worst->year){
        bonus->SeverelyH->worst->year = y4;
        bonus->SeverelyH->worst->number = current.seriously_injured;
    }
    // find the year with the smallest of severely injured person
    else if(current.seriously_injured < bonus->SlightlyH->worst->year){
        bonus->SeverelyH->best->year = y4;
        bonus->SeverelyH->best->number = current.seriously_injured;
    }
    return bonus;
}


yearBonus* createBonus(YearDataBucket *bucket) {
    yearBonus* Bonus = malloc(sizeof(yearBonus));
    if (Bonus == NULL){
        printf("ERREUR\n");
        exit(EXIT_FAILURE);
    }
    Bonus = initBonus(bucket);
    //search the worst and best year
    for(int16_t i = 1; i < NUM_YEARS; i++) {
        Bonus = bonusAcc(bucket, START_YEAR+i, Bonus);
        Bonus = bonusDeath(bucket, START_YEAR+i, Bonus);
        Bonus = bonusUnharmed(bucket, START_YEAR+i, Bonus);
        Bonus = bonusSlight(bucket, START_YEAR+i, Bonus);
        Bonus = bonusSeverely(bucket, START_YEAR+i, Bonus);
    }
    return Bonus;
}
