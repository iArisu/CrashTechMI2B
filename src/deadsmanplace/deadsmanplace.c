#include "main.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "dmp_count.h"

#include "crash_data/crash_data_avl.h"
#include "display/display.h"
#include "display/modals/modal.h"
#include "display/modals/show_message.h"
#include "display/modals/ask_choice.h"
#include "display/modals/ask_int.h"


#define MODE_GLOBAL 0
#define MODE_YEAR 1

typedef struct RenderData_s {
    bool year_exists;

    size_t deaths;
    size_t deaths_deadsplace;

    int8_t mode;
    int16_t year;
} RenderData;

ModalResult ask_user_mode_and_year(int8_t *mode_out, int16_t *year_out);
void count_deadsplace_render(void *render_data, FILE *fmt);


int main_deadsmanplace(FILE *file) {
    CrashDataAVL *avl = avl_load_data(file);
    Display display;
    
    display_open(&display);


    RenderData data = {
        .mode = MODE_GLOBAL, // default
        .year = 0
    };
    
    while (1) {
        if (ask_user_mode_and_year(
            &data.mode,
            &data.year
        ) == ACTION_EXIT) {
            break;
        }
        
        if (data.mode == MODE_GLOBAL) {
            count_deadsplace_recursive(
                avl, 
                false, 
                0, 
                &data.deaths, 
                &data.deaths_deadsplace
            );
        } else {
            data.year_exists = avl_year_exists(avl, data.year);
            if (data.year_exists) {
                count_deadsplace_recursive(
                    avl, 
                    true, 
                    data.year, 
                    &data.deaths, 
                    &data.deaths_deadsplace
                );
            }
        }
        
        if (show_message_static(
            &MODAL("PLACE_DU_MORT", NULL, "Retour", "Quitter"), 
            &data,
            &count_deadsplace_render
        ) != ACTION_EXIT) {
            break;
        }
    }

    avl_free(avl);
    display_close(&display);
    return EXIT_SUCCESS;
}


ModalResult ask_user_mode_and_year(
    int8_t *mode_out, 
    int16_t *year_out
) {
    size_t choice;
    if (ask_choice(
        &MODAL("PLACE_DU_MORT", "Type de pourcentage ?", "Suivant", "Quitter"),
        (char *[]) {
            "      Global     ",
            " Choisir l'année "
        },
        2,
        (size_t)(mode_out ? *mode_out : 0),
        &choice
    ) != ACTION_OK) {
        return ACTION_EXIT;
    }


    if (mode_out != NULL) {
        *mode_out = (int8_t)choice;
    }

    if (choice == MODE_GLOBAL) { // global
        return ACTION_OK;
    }

    int64_t year;

    // can be merged with a single return
    if (ask_int(
        &MODAL("PLACE_DU_MORT", "Année à étudier ?", "Suivant", "Quitter"),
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


void count_deadsplace_render(void *render_data, FILE *fmt) {
    RenderData *data = render_data;

    bool year_exists = data->year_exists;
    int8_t mode = data->mode;
    int16_t year = data->year;
    
    size_t deaths = data->deaths;
    size_t deaths_deadsplace = data->deaths_deadsplace;
    
    
    if (mode == MODE_GLOBAL) {
        if (deaths == 0) {
            fprintf(fmt, "Aucun tué à la place du mort.\n");
        } else {
            fprintf(fmt, "La moyenne des tués à la place du mort est: %.2f%%\n",
                (double)((long double)deaths_deadsplace / (long double)deaths) * 100);
        }
    } else if (year_exists) {
        if (deaths == 0) {
            fprintf(fmt, "Aucun tué en %u à la place du mort.\n", year);
        } else {
            fprintf(fmt, "La moyenne des tués à la place du mort en %u est: %.2f%%\n",
                year,
                (double)((long double)deaths_deadsplace / (long double)deaths) * 100);
        }
    } else {
        fprintf(fmt, "L'année %u n'existe pas.\n", year);
    }
}