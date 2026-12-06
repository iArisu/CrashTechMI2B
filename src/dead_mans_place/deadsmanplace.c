#include "main.h"

#include <stdio.h>
#include <stdlib.h>

#include "dmp_count.h"

#include "crash_data/crash_data_avl.h"
#include "display/display.h"
#include "display/modals/modal.h"
#include "display/modals/show_message.h"
#include "display/modals/ask_choice.h"
#include "display/modals/ask_int.h"



typedef enum DMPMode_s {
    DMP_MODE_GLOBAL = 0,
    DMP_MODE_YEAR = 1,
} DMPMode;

typedef struct RenderData_s {
    bool year_exists;

    size_t deaths;
    size_t deaths_dead_place;

    DMPMode mode;
    int16_t year;
} RenderData;

static ModalResult ask_user_mode_and_year(DMPMode *mode_out, int16_t *year_out);
static void count_dead_mans_place_render(void *render_data, FILE *fmt);


int main_dead_mans_place(FILE *file) {
    CrashDataAVL *avl = avl_load_data(file);
    Display display;
    
    display_open(&display);


    RenderData data = {
        .mode = DMP_MODE_GLOBAL, // default
        .year = 0
    };
    
    while (1) {
        if (ask_user_mode_and_year(
            &data.mode,
            &data.year
        ) == ACTION_EXIT) {
            break;
        }
        
        if (data.mode == DMP_MODE_GLOBAL) {
            count_deadsplace_recursive(
                avl, 
                false, 
                0, 
                &data.deaths, 
                &data.deaths_dead_place
            );
        } else {
            data.year_exists = avl_year_exists(avl, data.year);
            if (data.year_exists) {
                count_deadsplace_recursive(
                    avl, 
                    true, 
                    data.year, 
                    &data.deaths, 
                    &data.deaths_dead_place
                );
            }
        }
        
        if (show_message_static(
            &(ModalProperties){
                .title = "PLACE_DU_MORT",
                .ok = "Retour",
                .exit = "Quitter"
            },
            &data,
            &count_dead_mans_place_render
        ) != ACTION_EXIT) {
            break;
        }
    }

    avl_free(avl);
    display_close(&display);
    return EXIT_SUCCESS;
}


ModalResult ask_user_mode_and_year(
    DMPMode *mode_out,
    int16_t *year_out
) {
    size_t choice;
    if (ask_choice(
        &(ModalProperties) {
            .title = "PLACE_DU_MORT",
            .question = "Type de pourcentage ?",
            .ok = "Suivant",
            .exit = "Quitter"
        },
        (char *[]) {
            "      Global     ",
            " Choisir l'année ",
            NULL
        },
        (size_t)(mode_out ? *mode_out : 0),
        &choice
    ) != ACTION_OK) {
        return ACTION_EXIT;
    }


    if (mode_out != NULL) {
        *mode_out = choice == 0 ? DMP_MODE_GLOBAL : DMP_MODE_YEAR;
    }

    if (choice == DMP_MODE_GLOBAL) { // global
        return ACTION_OK;
    }

    int64_t year;

    // can be merged with a single return
    if (ask_int(
        &(ModalProperties) { .title = "PLACE_DU_MORT", .question = "Année à étudier ?", .ok = "Suivant", .exit = "Quitter", },
        "Année invalide, elle doit être comprise entre 2005 et 2024",
        2005,
        2024,
        &year
    ) != ACTION_OK) {
        return ACTION_EXIT;
    }

    if (year_out != NULL) {
        *year_out = (int16_t)year;
    }

    return ACTION_OK;
}


void count_dead_mans_place_render(void *render_data, FILE *fmt) {
    const RenderData *data = render_data;

    const bool year_exists = data->year_exists;
    const DMPMode mode = data->mode;
    const int16_t year = data->year;

    const size_t deaths = data->deaths;
    const size_t deaths_dead_place = data->deaths_dead_place;

    const double ratio = deaths > 0
        ? (double)((long double)deaths_dead_place / (long double)deaths) * 100.0
        : 0;
    
    if (mode == DMP_MODE_GLOBAL) {
        if (deaths == 0) {
            fprintf(fmt, "Aucun tué à la place du mort.\n");
        } else {
            fprintf(fmt, "La moyenne des tués à la place du mort est: %.2f%%\n", ratio);
        }
    } else if (year_exists) {
        if (deaths == 0) {
            fprintf(fmt, "Aucun tué en %u à la place du mort.\n", year);
        } else {
            fprintf(fmt, "La moyenne des tués à la place du mort en %u est: %.2f%%\n", year, ratio);
        }
    } else {
        fprintf(fmt, "L'année %u n'existe pas.\n", year);
    }
}