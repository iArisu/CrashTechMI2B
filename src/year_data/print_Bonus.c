#include <stdlib.h>
#include "print_Bonus.h"


void print_Bonus(void* result, FILE* fl3) {
    yearBonus* data = result;
    fprintf( fl3, "Les pires et meilleures années entre %d et %d :\n", START_YEAR, START_YEAR+NUM_YEARS-1);
    fprintf( fl3, "\n");
    fprintf( fl3, "\n");
    fprintf( fl3, "Nombres d'accidents :\n");
    fprintf( fl3, "%6d  ☆ Pire année : %d accidents.\n", data->Acc->worst->year, data->Acc->worst->number);
    fprintf( fl3, "%6d  ☆ Meilleure année : %d accidents.\n", data->Acc->best->year, data->Acc->best->number);
    fprintf( fl3, "\n");
    fprintf( fl3, "Mortalité :\n");
    fprintf( fl3, "%6d  ☆ Pire année : %d décès.\n", data->Death->worst->year, data->Death->worst->number);
    fprintf( fl3,"%6d  ☆ Meilleure année : %d décès.\n", data->Death->best->year, data->Death->best->number);
    fprintf( fl3, "\n");
    fprintf( fl3, "Blessés graves :\n");
    fprintf( fl3, "%6d  ☆ Pire année : %d blessés graves.\n", data->SeverelyH->worst->year, data->SeverelyH->worst->number);
    fprintf( fl3, "%6d  ☆ Meilleure année : %d blessés graves.\n", data->SeverelyH->best->year, data->SeverelyH->best->number);
    fprintf( fl3, "\n");
    fprintf( fl3, "Blessés légers :\n");
    fprintf( fl3, "%6d  ☆ Pire année : %d sont légèrement blessés.\n", data->SlightlyH->worst->year, data->SlightlyH->worst->number);
    fprintf( fl3, "%6d  ☆ Meilleure année : %d sont légèrement blessés.\n", data->SlightlyH->best->year, data->SlightlyH->best->number);
    fprintf( fl3, "\n");
    fprintf( fl3, "Indemnes :\n");
    fprintf( fl3, "%6d  ☆ Pire année : %d en sortent indemnes.\n", data->Unharmed->worst->year, data->Unharmed->worst->number);
    fprintf( fl3, "%6d  ☆ Meilleure année : %d en sorte indemnes.\n", data->Unharmed->best->year, data->Unharmed->best->number);
}
