#include "main.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "display/display.h"
#include "display/modals/modal.h"
#include "display/modals/ask_int.h"
#include "display/modals/lines_failed_to_load.h"
#include "display/modals/show_message.h"

#include "year_statistics.h"
#include "year_data_crash.h"
#include "year_bonus.h"

#include "year_data_render.h"




/* ========= PUBLIC IMPLEMENTATION ========= */

int main_year_data(FILE *file) {
    int failed = 0;
    YearDataBucket *bucket = load_crashes_by_year(file, &failed); // bucket is non-null
    YearBonus* display_bonus = bonus_initialize(bucket);

    Display display;
    display_open(&display);

    if (failed > 0) {
        display_lines_failed(failed);
    }

    bool loop_bonus = true;

    for (;;) {
        int64_t year;

        if (loop_bonus) {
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

            loop_bonus = false;
        }

        if (ask_int(
            &(ModalProperties) {
                .title = "YEAR_DATA", 
                .question = "Pour quelle année souhaitez-vous regarder les statistiques ?", 
                DEFAULT_BUTTONS
            },
            "Année invalide, elle doit être comprise entre 2005 et 2024",
            START_YEAR,
            END_YEAR,
            &year
        ) == ACTION_EXIT) {
            break;
        }

        SeverityReport *severity = get_severity_report(bucket, (int16_t)year);

        

        if (show_message_static(
            &(ModalProperties) {
                .title = "YEAR_DATA", 
                DEFAULT_BUTTONS
            },
            severity,
            &render_year_data
        ) == ACTION_EXIT) {
            free_severity_report(severity);
            break;
        }

        free_severity_report(severity);
    }

    free_crashes_by_year(bucket);
    free_bonus(display_bonus);
    display_close(&display);

    return EXIT_SUCCESS;
}