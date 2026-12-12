#include "main.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "display/display.h"
#include "display/modals/modal.h"
#include "display/modals/ask_int.h"
#include "display/modals/show_message.h"

#include "statistics_year.h"
#include "year_data_crash.h"
#include "init_bonus.h"
#include "year_bonus.h"
#include "print_Bonus.h"


typedef struct RenderData_s {
    SeverityReport severity;
    int crash_count;
    int16_t year;
} RenderData;

void render_year_data(void *render_data, FILE *fmt);


int main_year_data(FILE *file) {
    YearDataBucket *bucket = load_crashes_by_year(file);
    if (bucket == NULL) {
        perror("load_crashes_by_year");
        fprintf(stderr, "Erreur lors du chargement des données\n");
        return EXIT_FAILURE;
    }

    Display display;
    display_open(&display);

    int loop = 1;
    while (loop) {
        int64_t year;

        if (ask_int(
            &(ModalProperties) {
                .title = "YEAR_DATA", 
                .question = "Pour quelle année souhaitez-vous regarder les statistiques ?", 
                DEFAULT_BUTTONS
            },
            "Année invalide, elle doit être comprise entre 2005 et 2024",
            2005,
            2024,
            &year
        ) == ACTION_EXIT) {
            break;
        }

        int crash_count = count_crashes(bucket, (int16_t)year);
        SeverityReport severity = get_severity_report(bucket, (int16_t)year);

        if (show_message_static(
            &(ModalProperties) {
                .title = "YEAR_DATA", 
                DEFAULT_BUTTONS
            },
            &(RenderData) {
                .severity = severity,
                .crash_count = crash_count,
                .year = (int16_t)year,
            },
            &render_year_data
        ) == ACTION_EXIT) {
            break;
        }
        yearBonus* display_bonus = createBonus(bucket);
        if (show_message_static(
            &(ModalProperties) {
                .title = "YEAR_DATA", 
                DEFAULT_BUTTONS
            },
            display_bonus,
            &year_data_bonus_render
        ) == ACTION_EXIT) {
            break;
        }
    }

    free_crashes_by_year(bucket);
    display_close(&display);

    return EXIT_SUCCESS;
}

void render_year_data(void *render_data, FILE *fmt) {
    RenderData *data = render_data;
    
    SeverityReport severity = data->severity;
    int crash_count = data->crash_count;
    int16_t year = data->year;

    if (crash_count == 0) {
        fprintf(fmt, "Il n'y a pas eu d'accidents routiers en %d.\n", year);
    } else {
        fprintf(fmt, "En %d, il y a eu %d accidents et %d victimes.\n", year, crash_count, severity.total_count);
        fprintf(fmt, "%6d en sortent indemnes.\n", severity.unharmed);
        fprintf(fmt, "%6d sont tués par l'accident.\n", severity.killed);
        fprintf(fmt, "%6d sont des bléssés grave.\n", severity.seriously_injured);
        fprintf(fmt, "%6d sont légèrement bléssés.\n", severity.slightly_injured);
    }
}