#include "init_bonus.h"
#include "year_bonus.h"
#include "display_bonus.h"
#include "year_data/statistics_year.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

void bonusRender(void*, FILE* f){
    fprintf(f, "%d est l'année comptant le plus d'accidents avec un nombre s'élevant à %d accidents.\n", );
    fprintf(f, "%d est l'année comptant le moins d'accidents avec un total de %d accidents.\n", );
}

void display_Bonus(YearDataBucket* bucket){
    Display display = display_open();

    yearBonus* display = createBonus(bucket);
}