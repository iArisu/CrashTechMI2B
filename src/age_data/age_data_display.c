#include "age_data_display.h"
#include "age_data_count.h"
#include "age_data.h"

#include "display/display.h"
#include "display/modals/ask_choice.h"
#include "display/modals/modal.h"
#include "display/modals/show_message.h"
#include "display/term.h"

#include <stddef.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>


typedef struct GraphSettings_s {
    AgeDataNode *list;
    size_t statistics_choice;
    GenderQuery gender;
    int (*age_data_count_fn)(AgeDataNode *node, GenderQuery gender);
} GraphSettings;

void age_graph_render(ModalContext *ctx, void *graph_settings, FILE *stream);

void age_data_display(AgeDataNode *list) {
    if (list == NULL) {
        fprintf(stderr, "age_data_display: données non chargées.\n"); 
        exit(EXIT_FAILURE);
    }

    Display display = display_open();

    ModalResult result;
    while (1) {
        result = ask_choice(
            &MODAL("AGE_DATA", "Suivant", "Quitter"), 
            "Comment souhaitez-vous consulter les statistiques selon l'âge ?", 
            (const char *const *) (char*[]) {
                "Par types de personnes",
                "      Par genres      ",
            },
            2,
            NULL,
            0
        );

        if (result.action == ACTION_EXIT) {
            break;
        }
        
        size_t statistics_choice = result.payload.ask_choice;



        result = ask_choice(
            &MODAL("AGE_DATA", "Suivant", "Quitter"), 
            "Souhaitez-vous appliquer des filtres ?", 
            (const char *const *) (char*[]) {
                "Oui",
                "Non",
            },
            2,
            NULL,
            0
        );

        if (result.action == ACTION_EXIT) {
            break;
        }

        bool filter = result.payload.ask_choice == 0 ? true : false;
        GenderQuery gender = GENDER_ALL;
        int position = -1; // ALL

        if (filter) {
            result = ask_choice(
                &MODAL("AGE_DATA", "Suivant", "Quitter"), 
                "Filtre par genre", 
                (const char *const *) (char*[]) {
                    "Homme",
                    "Femme",
                    "Autre",
                    "Tous"
                },
                4,
                NULL,
                3
            );

            if (result.action == ACTION_EXIT) {
                break;
            }

            gender = result.payload.ask_choice == 0 ? GENDER_MALE :
                    result.payload.ask_choice == 1 ? GENDER_FEMALE :
                    result.payload.ask_choice == 2 ? GENDER_OTHER :
                    GENDER_ALL;


            result = ask_choice(
                &MODAL("AGE_DATA", "Suivant", "Quitter"), 
                "Filtre par position", 
                (const char *const *) (char*[]) {
                    "Conducteur",
                    "Passager",
                    "Piéton",
                    "Tous"
                },
                4,
                NULL,
                3
            );

            if (result.action == ACTION_EXIT) {
                break;
            }

            position = (int)result.payload.ask_choice;
        }

        int (*age_data_count_fn)(AgeDataNode *node, GenderQuery gender) = NULL;
        switch (position) {
            case 0:
                age_data_count_fn = &age_data_driver_count;
                break;

            case 1:
                age_data_count_fn = &age_data_passenger_count;
                break;

            case 2:
                age_data_count_fn = &age_data_pedestrian_count;
                break;   

            case 3:
            default:
                age_data_count_fn = &age_data_total_count;
                break;
        }

        result = show_message(
            &MODAL_STICKY(
                "AGE_DATA", 
                "Retour", 
                "Quitter", 
                COLOR_MALE " Hommes " RESET "   " COLOR_FEMALE " Femmes " RESET "   "  COLOR_OTHER " Autre " RESET "\n\n"
            ),
            &(GraphSettings) {
                list, statistics_choice, gender, age_data_count_fn
            },
            &age_graph_render
        );

        if (result.action == ACTION_EXIT) {
            break;
        }
    }

    display_close(&display);
}

void age_graph_render(ModalContext *ctx, void *settings, FILE *fmtstream) {
    GraphSettings *graph = (GraphSettings *)settings;
    
    size_t statistics_choice = graph->statistics_choice;
    AgeDataNode *list = graph->list;
    int (*age_data_count_fn)(AgeDataNode *node, GenderQuery gender) = graph->age_data_count_fn;
    GenderQuery gender = graph->gender;

    if (statistics_choice == 0) { // by kind of passenger

    } else { // by gender
        int max_count = INT32_MIN;
        float bar_size = ctx->win_size.ws_col - 50;

        // find max
        AgeDataNode *iter = list;
        while (iter != NULL) {
            int count_male = age_data_count_fn(iter, GENDER_MALE);
            int count_female = age_data_count_fn(iter, GENDER_FEMALE);
            int count_other = age_data_count_fn(iter, GENDER_OTHER);
            
            int count = gender == GENDER_MALE   ? count_male   : 
                        gender == GENDER_FEMALE ? count_female :
                        gender == GENDER_OTHER  ? count_other  :
                        count_male + count_female + count_other;
                        
            if (count > max_count) {
                max_count = count;
            }

            iter = iter->next;
        }

        // print
        iter = list;
        while (iter != NULL) {
            int count_male   = age_data_count_fn(iter, GENDER_MALE);
            int count_female = age_data_count_fn(iter, GENDER_FEMALE);
            int count_other  = age_data_count_fn(iter, GENDER_OTHER);

            float ratio_m = (max_count > 0) ? ((float)count_male   / (float)max_count) : 0.0f;
            float ratio_f = (max_count > 0) ? ((float)count_female / (float)max_count) : 0.0f;
            float ratio_o = (max_count > 0) ? ((float)count_other  / (float)max_count) : 0.0f;
            float sum_ratio = 0.0f;

            // 1. Fixed-width percentages (e.g., " 45.20% " = always 8 chars)
            if (gender == GENDER_ALL || gender == GENDER_MALE) {
                sum_ratio += ratio_m;
                fprintf(fmtstream, COLOR_MALE "%6.2f%% " RESET, ratio_m * 100.0f);
            }
            if (gender == GENDER_ALL || gender == GENDER_FEMALE) {
                sum_ratio += ratio_f;
                fprintf(fmtstream, COLOR_FEMALE "%6.2f%% " RESET, ratio_f * 100.0f);
            }
            if (gender == GENDER_ALL || gender == GENDER_OTHER) {
                sum_ratio += ratio_o;
                fprintf(fmtstream, COLOR_OTHER "%6.2f%% " RESET, ratio_o * 100.0f);
            }

            // 2. Fixed-width age & total percentage (e.g., " 24 ans ( 62.50%)  ")
            fprintf(fmtstream, "%3d ans (%6.2f%%)  ", iter->age, sum_ratio * 100.0f);

            // 3. Compute exact segment widths so padding + segments == (int)bar_size
            int len_m = (gender == GENDER_ALL || gender == GENDER_MALE)   ? (int)(bar_size * ratio_m) : 0;
            int len_f = (gender == GENDER_ALL || gender == GENDER_FEMALE) ? (int)(bar_size * ratio_f) : 0;
            int len_o = (gender == GENDER_ALL || gender == GENDER_OTHER)  ? (int)(bar_size * ratio_o) : 0;

            int total_bar_len = len_m + len_f + len_o;
            int pad_len = (int)bar_size - total_bar_len;
            if (pad_len < 0) pad_len = 0;

            int left_pad  = pad_len / 2;
            int right_pad = pad_len - left_pad;

            // 4. Right-align the bar against a fixed column
            fprintf(fmtstream, "%*s", left_pad, "");

            if (len_m > 0) fprintf(fmtstream, COLOR_MALE   "%*s" RESET, len_m, "");
            if (len_f > 0) fprintf(fmtstream, COLOR_FEMALE "%*s" RESET, len_f, "");
            if (len_o > 0) fprintf(fmtstream, COLOR_OTHER  "%*s" RESET, len_o, "");

            fprintf(fmtstream, "%*s", right_pad, "");
            fprintf(fmtstream, RESET "\n");

            iter = iter->next;
        }
    }
}