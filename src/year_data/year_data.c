#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "main.h"

#include "display/display.h"
#include "display/modals/modal.h"
#include "display/modals/ask_uint32.h"
#include "display/modals/show_message.h"

#include "stYEAR.h"
#include "year_data.h"
#include "year_data_crash.h"



void displaySev(FILE *out, SeverityReport severity, int crash_count, int year) {
    fprintf(out, " En %d, il y a eu %d accidents et %d victimes.   \n", year, crash_count, severity.total_count);
    fprintf(out, "   ↣ %6d sont indemnes.                                \n", severity.unharmed);
    fprintf(out, "   ↣ %6d sont tués par l'accident.                   \n", severity.killed);
    fprintf(out, "   ↣ %6d sont des bléssés grave.                    \n", severity.slightly_injured);
    fprintf(out, "   ↣ %6d sont légèrement bléssés.                 \n", severity.seriously_injured);
}

int main_yeardata(FILE *file) {
    YDCrashNode **bucket = load_crashes_by_year(file);
    if (bucket == NULL) {
        fprintf(stderr, "Erreur lors du chargement des données\n");
        return EXIT_FAILURE;
    }

    Display display = display_open();

    int loop = 1;
    while (loop) {
        int back = 0;

        uint32_t year;
        DisplayResult result = ask_uint32(
            &MODAL("Année","ok", "quitter"),
            "Pour quelle année souhaitez-vous regarder les statistiques ?", 
            "Année invalide",
            &year
        );

        if (result == DISPLAY_EXIT) {
            break;
        }

        if (result == DISPLAY_FAILURE) {
            fprintf(stderr, "Une erreur est survenue\n");
            break;
        }

        if (year < 2005 || year > 2024) {
            // todo: error message
            continue;
        }

        int crash_count = count_crashes(bucket, (int)year);
        SeverityReport severity = get_severity_report(bucket, (int)year);


        // Display
        size_t bufsize;
        char *buf = NULL;
        FILE *fmtstream = open_memstream(&buf, &bufsize);
        
        displaySev(fmtstream, severity, crash_count, year);
        if (fclose(fmtstream) != 0) {
            free(buf);
            display_close(&display);
            return EXIT_FAILURE;
        }

        result = show_message(
            &MODAL("YEAR_DATA", "Retour", "Quitter"), 
            buf
        );

        free(buf);

        if (result == DISPLAY_EXIT) {
            break;
        }

        if (result == DISPLAY_FAILURE) {
            fprintf(stderr, "Display failure trying to show user the output of year_data.\n");
            display_close(&display);
            return EXIT_FAILURE;
        }
    }

    display_close(&display);

    return EXIT_SUCCESS;
}