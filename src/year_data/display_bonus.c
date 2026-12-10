#include "display_bonus.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>


#include "display/display.h"
#include "init_bonus.h"
#include "year_bonus.h"



typedef struct RenderData_s {
    int16_t year, nb_crashes;
} RenderData;

void bonusRender(void *instance, FILE *fmt) {
    assert(instance != NULL);
    assert(fmt != NULL);

    RenderData *data = instance;
    int16_t year = data->year;
    int16_t nb_crashes = data->nb_crashes;
    fprintf(fmt, "%d est l'année comptant le plus d'accidents avec un nombre s'élevant à %d accidents.\n", year, nb_crashes);
    fprintf(fmt, "%d est l'année comptant le moins d'accidents avec un total de %d accidents.\n", year, nb_crashes);
}

void display_Bonus(YearDataBucket* bucket){
    yearBonus* bonus = createBonus(bucket);

    Display display;
    display_open(&display);

    // ....

    display_close(&display);
}