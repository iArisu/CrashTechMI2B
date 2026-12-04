#include "age_data_display.h"
#include "age_data_count.h"
#include "age_data.h"

#include "display/modals/ask_choice.h"
#include "display/modals/modal.h"
#include "display/modals/show_message.h"
#include "display/term.h"

#include <stddef.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>



#define COLOR_FEMALE "\033[48;5;213m"  // Pink BG
#define COLOR_MALE   "\033[48;5;39m"   // Blue BG
#define COLOR_OTHER  "\033[48;5;250m"   // White BG

#define COLOR_DRIVER     "\033[48;5;205m"  // Red BG
#define COLOR_PASSENGER  "\033[48;5;75m"   // Deep Blue BG
#define COLOR_PEDESTRIAN "\033[48;5;149m"   // Gree BG

typedef enum StatisticsMode_e {
    BY_USER_TYPE,
    BY_USER_GENDER
} StatisticsMode;

typedef struct GraphSettings_s {
    AgeDataNode *list;
    StatisticsMode mode;
    GenderQuery gender;
    UserPositionQuery type;
} GraphSettings;

void age_graph_render(struct winsize win_size, void *graph_settings, FILE *stream);

void age_data_display(AgeDataNode *list) {
    if (list == NULL) {
        fprintf(stderr, "age_data_display: données non chargées.\n"); 
        exit(EXIT_FAILURE);
    }

    while (1) {
        size_t choosed;
        if (ask_choice(
            &MODAL_STICKY("AGE_DATA", "Comment souhaitez-vous consulter les statistiques ?", "Suivant", "Quitter", "<...> par âge"),  
            (char*[]) {
                "Types de personnes",
                "     Par genre    ",
            },
            2,
            0,
            &choosed
        ) != ACTION_OK) {
            break;
        }

        StatisticsMode mode = (choosed == 0)
            ? BY_USER_TYPE
            : BY_USER_GENDER;

        if (ask_choice(
            &MODAL("AGE_DATA", "Souhaitez-vous appliquer des filtres ?", "Suivant", "Quitter"),  
            (char*[]) {
                "Oui",
                "Non",
            },
            2,
            0,
            &choosed
        ) != ACTION_OK) {
            break;
        }

        bool filter = choosed == 0 ? true : false;
        GenderQuery gender = GENDER_ALL;
        UserPositionQuery position = POS_ALL;

        if (filter) {
            if (ask_choice(
                &MODAL("AGE_DATA", "Filtre par genre", "Suivant", "Quitter"), 
                (char*[]) {
                    "Homme",
                    "Femme",
                    "Autre",
                    "Tous"
                },
                4,
                3,
                &choosed
            ) != ACTION_OK) {
                break;
            }

            gender = choosed == 0 ? GENDER_MALE :
                    choosed == 1 ? GENDER_FEMALE :
                    choosed == 2 ? GENDER_OTHER :
                    GENDER_ALL;


            if (ask_choice(
                &MODAL("AGE_DATA", "Filtre par position", "Suivant", "Quitter"), 
                (char*[]) {
                    "Conducteur",
                    "Passager",
                    "Piéton",
                    "Tous"
                },
                4,
                3,
                &choosed
            ) != ACTION_OK) {
                break;
            }

            switch (choosed) {
                case 0: position = POS_DRIVER;     break;
                case 1: position = POS_PASSENGER;  break;
                case 2: position = POS_PEDESTRIAN; break;

                default:
                case 3: position = POS_ALL;        break;
            }
        }

        if (show_message_dynamic(
            &MODAL_STICKY(
                "AGE_DATA",
                NULL,
                "Retour", 
                "Quitter", 
                mode == BY_USER_GENDER
                    ? COLOR_MALE " Hommes " RESET "   " COLOR_FEMALE " Femmes " RESET "   "  COLOR_OTHER " Autre " RESET "\n\n"
                    : (
                        COLOR_DRIVER " Conducteurs " RESET "   " 
                        COLOR_PASSENGER " Passagers " RESET "   " 
                        COLOR_PEDESTRIAN " Piétons " RESET "\n\n")
            ),
            &(GraphSettings) {
                list, mode, gender, position
            },
            &age_graph_render
        ) != ACTION_OK) {
            break;
        }
    }
}

typedef struct BarElement_s {
    const char *color;
    GenderQuery gender;
    UserPositionQuery position;
} BarElement;

void age_graph_render(struct winsize win_size, void *settings, FILE *fmtstream) {
    GraphSettings *graph = (GraphSettings *)settings;
    
    AgeDataNode *list = graph->list;
    StatisticsMode mode = graph->mode;
    GenderQuery gender = graph->gender;
    UserPositionQuery position = graph->type;

    int max_count = INT32_MIN;
    int bar_size = win_size.ws_col > 60 ? win_size.ws_col - 50 : 10;


    // find max
    AgeDataNode *iter = list;
    while (iter != NULL) {
        int count = mode == BY_USER_TYPE
            ? age_data_compute_stat(iter, gender, POS_ALL)
            : age_data_compute_stat(iter, GENDER_ALL, position);
                    
        if (count > max_count) {
            max_count = count;
        }

        iter = iter->next;
    }

    int sum_count;

    // print
    iter = list;
    while (iter != NULL) {
        if (mode == BY_USER_TYPE) {
            BarElement elements[3] = {
                { .color = COLOR_DRIVER,     .position = POS_DRIVER,     .gender = gender       },
                { .color = COLOR_PASSENGER,  .position = POS_PASSENGER,  .gender = gender       },
                { .color = COLOR_PEDESTRIAN, .position = POS_PEDESTRIAN, .gender = gender       },
            };

            float bar_ratios[3] = { 0.0f };

            int sum_count = 0;
            float sum_ratio = 0.0f;

            // fixed-width percentages
            if (position == POS_ALL || position == POS_DRIVER) {
                float count = (float)age_data_compute_stat(iter, gender, POS_DRIVER);
                bar_ratios[0] = (max_count > 0) ? (count / (float)max_count) : 0.0f;
                float ratio_drv = (sum_count > 0) ? (count / (float)sum_count) : 0.0f;
                sum_ratio += ratio_drv;
                fprintf(fmtstream, COLOR_DRIVER "%6.2f%% " RESET, ratio_drv * 100.0f);
            }
            if (position == POS_ALL || position == POS_PASSENGER) {
                float count = (float)age_data_compute_stat(iter, gender, POS_PASSENGER);
                bar_ratios[1] = (max_count > 0) ? (count  / (float)max_count) : 0.0f;
                float ratio_pas = (sum_count > 0) ? (count  / (float)sum_count) : 0.0f;
                sum_ratio += ratio_pas;
                fprintf(fmtstream, COLOR_PASSENGER "%6.2f%% " RESET, ratio_pas * 100.0f);
            }
            if (position == POS_ALL || position == POS_PEDESTRIAN) {
                int count  = age_data_compute_stat(iter, gender, POS_PEDESTRIAN);
                bar_ratios[2] = (max_count > 0) ? ((float)count / (float)max_count) : 0.0f;
                float ratio_ped = (sum_count > 0) ? ((float)count / (float)sum_count) : 0.0f;
                sum_ratio += ratio_ped;
                fprintf(fmtstream, COLOR_PEDESTRIAN "%6.2f%% " RESET, ratio_ped * 100.0f);
            }

            // fixed-width age & total percentage
            if (iter->age == -1) {
                fprintf(fmtstream, "Inconnu (%6.2f%%)  ", sum_ratio * 100.0f);
            } else {
                fprintf(fmtstream, "%3d ans (%6.2f%%)  ", iter->age, sum_ratio * 100.0f);
            }

            int lenghtes[3] = {0};

            // compute exact segment widths so padding + segments == (int)bar_size
            int len_drv = (position == POS_ALL || position == POS_DRIVER)     ? (int)((float)bar_size * bar_ratios[0]) : 0;
            int len_pas = (position == POS_ALL || position == POS_PASSENGER)  ? (int)((float)bar_size * bar_ratios[1]) : 0;
            int len_ped = (position == POS_ALL || position == POS_PEDESTRIAN) ? (int)((float)bar_size * bar_ratios[2]) : 0;

            int total_bar_len = len_drv + len_pas + len_ped;
            int pad_len = (int)bar_size - total_bar_len;
            if (pad_len < 0) pad_len = 0;

            int left_pad  = pad_len / 2;
            //int right_pad = pad_len - left_pad;

            fprintf(fmtstream, "%*s", left_pad, "");

            if (len_drv > 0) fprintf(fmtstream, COLOR_DRIVER   "%*s" RESET, len_drv, "");
            if (len_ped > 0) fprintf(fmtstream, COLOR_PASSENGER  "%*s" RESET, len_ped, "");
            if (len_pas > 0) fprintf(fmtstream, COLOR_PEDESTRIAN "%*s" RESET, len_pas, "");

            //fprintf(fmtstream, "%*s", right_pad, "");
        } else if (mode == BY_USER_GENDER) {
            BarElement elements[3] = {
                { .color = COLOR_MALE },
                { .color = COLOR_OTHER },
                { .color = COLOR_FEMALE },
            };
            
            int sum_count = age_data_compute_stat(iter, GENDER_ALL, position);

            int count_male   = age_data_compute_stat(iter, GENDER_MALE, position);
            int count_female = age_data_compute_stat(iter, GENDER_FEMALE, position);
            int count_other  = age_data_compute_stat(iter, GENDER_OTHER, position);

            float bar_ratio_m = (max_count > 0) ? ((float)count_male   / (float)max_count) : 0.0f;
            float bar_ratio_f = (max_count > 0) ? ((float)count_female / (float)max_count) : 0.0f;
            float bar_ratio_o = (max_count > 0) ? ((float)count_other  / (float)max_count) : 0.0f;

            float ratio_m = (sum_count > 0) ? ((float)count_male     / (float)sum_count) : 0.0f;
            float ratio_f = (sum_count > 0) ? ((float)count_female   / (float)sum_count) : 0.0f;
            float ratio_o = (sum_count > 0) ? ((float)count_other    / (float)sum_count) : 0.0f;


            float sum_ratio = 0.0f;

            // fixed-width percentages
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

            // fixed-width age & total percentage
            if (iter->age == -1) {
                fprintf(fmtstream, "Inconnu (%6.2f%%)  ", sum_ratio * 100.0f);
            } else {
                fprintf(fmtstream, "%3d ans (%6.2f%%)  ", iter->age, sum_ratio * 100.0f);
            }

            // compute exact segment widths so padding + segments == (int)bar_size
            int len_m = (gender == GENDER_ALL || gender == GENDER_MALE)   ? (int)((float)bar_size * bar_ratio_m) : 0;
            int len_f = (gender == GENDER_ALL || gender == GENDER_FEMALE) ? (int)((float)bar_size * bar_ratio_f) : 0;
            int len_o = (gender == GENDER_ALL || gender == GENDER_OTHER)  ? (int)((float)bar_size * bar_ratio_o) : 0;

            int total_bar_len = len_m + len_f + len_o;
            int pad_len = (int)bar_size - total_bar_len;
            if (pad_len < 0) pad_len = 0;

            int left_pad  = pad_len / 2;
            //int right_pad = pad_len - left_pad;

            fprintf(fmtstream, "%*s", left_pad, "");

            if (len_m > 0) fprintf(fmtstream, COLOR_MALE   "%*s" RESET, len_m, "");
            if (len_o > 0) fprintf(fmtstream, COLOR_OTHER  "%*s" RESET, len_o, "");
            if (len_f > 0) fprintf(fmtstream, COLOR_FEMALE "%*s" RESET, len_f, "");

            //fprintf(fmtstream, "%*s", right_pad, "");
        } else {
            // TODO: wut?
        }

        fprintf(fmtstream, RESET "\n");
        iter = iter->next;
    }
}
