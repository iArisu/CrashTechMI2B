#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "main.h"

#include "display/display.h"
#include "display/modals/modal.h"
#include "display/modals/ask_int.h"
#include "display/modals/show_message.h"

#include "statistics_year.h"
#include "year_data_crash.h"



void display_severity(FILE *fmt, SeverityReport severity, int crash_count, int16_t year);

int main_yeardata(FILE *file) {
    YearDataBucket *bucket = load_crashes_by_year(file);
    if (bucket == NULL) {
        perror("load_crashes_by_year");
        fprintf(stderr, "Erreur lors du chargement des données\n");
        return EXIT_FAILURE;
    }

    Display display = display_open();

    int loop = 1;
    while (loop) {
        ModalResult result = ask_int(
            &MODAL("Année","ok", "quitter"),
            "Pour quelle année souhaitez-vous regarder les statistiques ?", 
            "Année invalide, elle doit être comprise entre 2005 et 2024",
            2005,
            2024
        );

        if (result.action == ACTION_EXIT) {
            break;
        }

        int16_t year = (int16_t)result.payload.ask_int;


        int crash_count = count_crashes(bucket, year);
        SeverityReport severity = get_severity_report(bucket, year);


        // Display
        size_t bufsize;
        char *buf = NULL;
        FILE *fmtstream = open_memstream(&buf, &bufsize);
        
        display_severity(fmtstream, severity, crash_count, year);
        if (fclose(fmtstream) != 0) {
            free(buf);
            display_close(&display);
            return EXIT_FAILURE;
        }

        result = show_message_static(
            &MODAL("YEAR_DATA", "Retour", "Quitter"), 
            buf
        );

        free(buf);

        if (result.action == ACTION_EXIT) {
            break;
        }
    }

    free_crashes_by_year(bucket);
    display_close(&display);

    return EXIT_SUCCESS;
}

void display_severity(FILE *fmt, SeverityReport severity, int crash_count, int16_t year) {
    if (crash_count == 0) {
        fprintf(fmt, "Il n'y a pas eu d'accidents routiers en %d.\n", year);
    } else {
        fprintf(fmt, " En %d, il y a eu %d accidents et %d victimes.   \n", year, crash_count, severity.total_count);
        fprintf(fmt, "   ↣ %6d sont indemnes.                                \n", severity.unharmed);
        fprintf(fmt, "   ↣ %6d sont tués par l'accident.                   \n", severity.killed);
        fprintf(fmt, "   ↣ %6d sont des bléssés grave.                    \n", severity.seriously_injured);
        fprintf(fmt, "   ↣ %6d sont légèrement bléssés.                 \n", severity.slightly_injured);
    }
}