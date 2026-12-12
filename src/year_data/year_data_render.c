#include "year_data_render.h"

#include <stdio.h>

#include "year_bonus.h"
#include "year_data_crash.h"
#include "year_statistics.h"



void render_year_data(const void *render_data, FILE *fmt) {
    const SeverityReport *data = render_data;

    if (data->total_unique_collisions <= 0) {
        fprintf(fmt, "Il n'y a pas eu d'accidents routiers en %d.\n", data->year);
    } else {
        fprintf(fmt, "En %d, il y a eu %d accidents et %d victimes.\n", 
            data->year, 
            data->total_unique_collisions, 
            data->total_count
        );

        fprintf(fmt, "%6d en sortent indemnes.\n", data->unharmed);
        fprintf(fmt, "%6d sont tués par l'accident.\n", data->killed);
        fprintf(fmt, "%6d sont des blessés graves.\n", data->severely_injured);
        fprintf(fmt, "%6d sont légèrement blessés.\n", data->slightly_injured);
    }
}

void year_data_bonus_render(const void *render_data, FILE *fmt) {
    const YearBonus *data = render_data;

    fprintf(fmt, "Les pires et meilleures années entre %d et %d :\n", START_YEAR, END_YEAR);
    fprintf(fmt, "\n");
    fprintf(fmt, "\n");
    fprintf(fmt, "Nombres d'accidents :\n");
    fprintf(fmt, "%6d  ☆ Pire année : %d accidents.\n", data->crashes.highest_year.year, data->crashes.highest_year.number);
    fprintf(fmt, "%6d  ☆ Meilleure année : %d accidents.\n", data->crashes.lowest_year.year, data->crashes.lowest_year.number);
    fprintf(fmt, "\n");
    fprintf(fmt, "Mortalité :\n");
    fprintf(fmt, "%6d  ☆ Pire année : %d décès.\n", data->deaths.highest_year.year, data->deaths.highest_year.number);
    fprintf(fmt, "%6d  ☆ Meilleure année : %d décès.\n", data->deaths.lowest_year.year, data->deaths.lowest_year.number);
    fprintf(fmt, "\n");
    fprintf(fmt, "Blessés graves :\n");
    fprintf(fmt, "%6d  ☆ Pire année : %d blessés graves.\n", data->severely_injured.highest_year.year, data->severely_injured.highest_year.number);
    fprintf(fmt, "%6d  ☆ Meilleure année : %d blessés graves.\n", data->severely_injured.lowest_year.year, data->severely_injured.lowest_year.number);
    fprintf(fmt, "\n");
    fprintf(fmt, "Blessés légers :\n");
    fprintf(fmt, "%6d  ☆ Pire année : %d sont légèrement blessés.\n", data->slightly_injured.highest_year.year, data->slightly_injured.highest_year.number);
    fprintf(fmt, "%6d  ☆ Meilleure année : %d sont légèrement blessés.\n", data->slightly_injured.lowest_year.year, data->slightly_injured.lowest_year.number);
    fprintf(fmt, "\n");
    fprintf(fmt, "Indemnes :\n");
    fprintf(fmt, "%6d  ☆ Pire année : %d en sortent indemnes.\n", data->unharmed.lowest_year.year, data->unharmed.lowest_year.number);
    fprintf(fmt, "%6d  ☆ Meilleure année : %d en sortent indemnes.\n", data->unharmed.highest_year.year, data->unharmed.highest_year.number);
}
