#include <stdlib.h>
#include "print_Bonus.h"


void print_Bonus(void* result, FILE* fl3) {
    yearBonus* data = result;
        printf( fl3, "Les pires et meilleures années entre %d et %d :\n", START_YEAR, START_YEAR+NUM_YEARS-1);
        printf( fl3, "\n");
        printf( fl3, "\n");
        printf( fl3, "Nombres d'accidents :\n");
        printf( fl3, "%6d  ☆ Pire année : %d accidents.\n", data->Acc->worst->year, data->Acc->worst->number);
        printf( fl3, "%6d  ☆ Meilleure année : %d accidents.\n", data->Acc->best->year, data->Acc->best->number);
        printf( fl3, "\n");
        printf( fl3, "Mortalité :\n");
        printf( fl3, "%6d  ☆ Pire année : %d décès.\n", data->Death->worst->year, data->Deat->worst->number);
        printf( fl3,"%6d  ☆ Meilleure année : %d décès.\n", data->Death->best->year, data->Death->best->number);
        printf( fl3, "\n");
        printf( fl3, "Blessés graves :\n");
        printf( fl3, "%6d  ☆ Pire année : %d blessés graves.\n", data->SeverelyH->worst->year, data->SeverelyH->worst->number);
        printf( fl3, "%6d  ☆ Meilleure année : %d blessés graves.\n", data->SeverelyH->best->year, data->SeverelyH->best->number);
        printf( fl3, "\n");
        printf( fl3, "Blessés légers :\n");
        printf( fl3, "%6d  ☆ Pire année : %d sont légèrement blessés.\n", data->SlightlyH->worst->year, data->SlightlyH->worst->number);
        printf( fl3, "%6d  ☆ Meilleure année : %d sont légèrement blessés.\n", data->SlightlyH->best->year, data->SlightlyH->best->number);
        printf( fl3, "\n");
        printf( fl3, "Indemnes :\n");
        printf( fl3, "%6d  ☆ Pire année : %d en sortent indemnes.\n", data->Unharmed->worst->year, data->Unharmed->worst->number);
        printf( fl3, "%6d  ☆ Meilleure année : %d en sorte indemnes.\n", data->Unharmed->best->year, data->Unharmed->best->number);
}
