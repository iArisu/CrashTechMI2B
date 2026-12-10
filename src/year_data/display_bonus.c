#include "display_bonus.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>


#include "display/display.h"
#include "init_bonus.h"
#include "year_bonus.h"

//a rajouter
// fprintf(fmt, "Mortalité\n");
// fprintf(fmt, "Pire année : %d , %d morts.\n", year1, nb_deaths1);
// fprintf(fmt, "Meilleure années : %d , %d morts.\n", year2, nb_deaths2);
// fprintf(fmt, "Blessés graves\n");
// fprintf(fmt, "Pire année : %d , %d personnes gravement blessées.\n", year1, nb_sever1);
// fprintf(fmt, "Meilleure années : %d , %d personnes gravement blessées.\n", year2, nb_sever2);
// fprintf(fmt, "Blessures légères\n");
// fprintf(fmt, "Pire année : %d , %d sont légèrement blessés.\n", year1, nb_slight1);
// fprintf(fmt, "Meilleure années : %d , %d sont légèrement blessés.\n", year2, nb_slight2);
// fprintf(fmt, "Non blessé\n");
// fprintf(fmt, "Pire année : %d , %d personnes gravement blessées.\n", year1, nb_sever1);
// fprintf(fmt, "Meilleure années : %d , %d personnes gravement blessées.\n", year2, nb_sever2);

void bonusRender(void *instance, FILE *fmt) {
    assert(instance != NULL);
    assert(fmt != NULL);

    yearBonus *data = instance;
    int16_t year1 = data->Acc->worst->year;
    int16_t year2 = data->Acc->best->year;
    int16_t nb_crashes1 = data->Acc->worst->number;
    int16_t nb_crashes2 = data->Acc->best->number;
    fprintf(fmt, "Nombres d'accidents\n");
    fprintf(fmt, "Pire année : %d , %d accidents.\n", year1, nb_crashes1);
    fprintf(fmt, "Meilleure années : %d , %d accidents.\n", year2, nb_crashes2);
}

void display_Bonus(YearDataBucket* bucket){
    yearBonus* bonus = createBonus(bucket);

    Display display;
    display_open(&display);

    // ....

    display_close(&display);
}