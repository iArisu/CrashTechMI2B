#include <stdlib.h>
#include <stdio.h>
#include "print_Bonus.h"


void year_data_bonus_render(void *instance, FILE *fmt) {
    yearBonus* data = instance;
    fprintf(fmt, "Les pires et meilleures années entre %d et %d :\n", START_YEAR, END_YEAR);
    fprintf(fmt, "\n");
    fprintf(fmt, "\n");
    fprintf(fmt, "Nombres d'accidents :\n");
    fprintf(fmt, "%6d  ☆ Pire année : %d accidents.\n", data->Acc->worst->year, data->Acc->worst->number);
    fprintf(fmt, "%6d  ☆ Meilleure année : %d accidents.\n", data->Acc->best->year, data->Acc->best->number);
    fprintf(fmt, "\n");
    fprintf(fmt, "Mortalité :\n");
    fprintf(fmt, "%6d  ☆ Pire année : %d décès.\n", data->Death->worst->year, data->Death->worst->number);
    fprintf(fmt, "%6d  ☆ Meilleure année : %d décès.\n", data->Death->best->year, data->Death->best->number);
    fprintf(fmt, "\n");
    fprintf(fmt, "Blessés graves :\n");
    fprintf(fmt, "%6d  ☆ Pire année : %d blessés graves.\n", data->SeverelyH->worst->year, data->SeverelyH->worst->number);
    fprintf(fmt, "%6d  ☆ Meilleure année : %d blessés graves.\n", data->SeverelyH->best->year, data->SeverelyH->best->number);
    fprintf(fmt, "\n");
    fprintf(fmt, "Blessés légers :\n");
    fprintf(fmt, "%6d  ☆ Pire année : %d sont légèrement blessés.\n", data->SlightlyH->worst->year, data->SlightlyH->worst->number);
    fprintf(fmt, "%6d  ☆ Meilleure année : %d sont légèrement blessés.\n", data->SlightlyH->best->year, data->SlightlyH->best->number);
    fprintf(fmt, "\n");
    fprintf(fmt, "Indemnes :\n");
    fprintf(fmt, "%6d  ☆ Pire année : %d en sortent indemnes.\n", data->Unharmed->worst->year, data->Unharmed->worst->number);
    fprintf(fmt, "%6d  ☆ Meilleure année : %d en sorte indemnes.\n", data->Unharmed->best->year, data->Unharmed->best->number);
}
