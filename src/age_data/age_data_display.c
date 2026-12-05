#include "age_data_display.h"
#include "age_data_count.h"
#include "age_data.h"

#include "display/modals/ask_choice.h"
#include "display/modals/modal.h"
#include "display/modals/show_message.h"
#include "display/term.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

static void age_graph_render(void *graph_settings, const struct winsize *win_size, FILE *fmt);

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
                .list = list,
                .mode = mode,
                .gender = gender,
                .type = position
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
    int bar_size;
} BarElement;

void age_graph_render(void *graph_settings, const struct winsize *win_size, FILE *fmt) {
    GraphSettings *graph = graph_settings;
    
    AgeDataNode *list = graph->list;
    StatisticsMode mode = graph->mode;
    GenderQuery gender = graph->gender;
    UserPositionQuery position = graph->type;

    int max_count = INT32_MIN;
    int bar_size = win_size->ws_col > 60 ? win_size->ws_col - 50 : 10;


    // find max
    AgeDataNode *iter = list;
    while (iter != NULL)
    {
        int count = mode == BY_USER_TYPE
            ? age_data_compute_stat(iter, gender, POS_ALL)
            : age_data_compute_stat(iter, GENDER_ALL, position);
                    
        if (count > max_count) {
            max_count = count;
        }

        iter = iter->next;
    }

    // print
    iter = list;
    while (iter != NULL) {
        BarElement elements[3];
        if (mode == BY_USER_TYPE || mode == BY_USER_GENDER) {
            if (mode == BY_USER_TYPE) {
                memcpy(elements, (BarElement[3]) {
                    { .color = COLOR_DRIVER,     .gender = gender, .position = POS_DRIVER,     },
                    { .color = COLOR_PASSENGER,  .gender = gender, .position = POS_PASSENGER,  },
                    { .color = COLOR_PEDESTRIAN, .gender = gender, .position = POS_PEDESTRIAN, },
                }, sizeof(BarElement[3]));
            } else {
                memcpy(elements, (BarElement[3]) {
                    { .color = COLOR_MALE,     .gender = GENDER_MALE,   .position = position },
                    { .color = COLOR_FEMALE,   .gender = GENDER_FEMALE, .position = position },
                    { .color = COLOR_OTHER,    .gender = GENDER_OTHER,  .position = position },
                }, sizeof(BarElement[3]));
            }


            int sum_count = mode == BY_USER_TYPE
                ? age_data_compute_stat(iter, gender, POS_ALL)
                : age_data_compute_stat(iter, GENDER_ALL, position);

            float sum_ratio = 0.0f;

            // compute exact segment widths so padding + segments == (int)bar_size
            int total_bar_len = 0;

            for (int i = 0; i < 3; i++) {
                BarElement *element = &elements[i];

                if ((mode == BY_USER_TYPE && (position == POS_ALL || position == element->position)) ||
                    (mode == BY_USER_GENDER && (gender == GENDER_ALL || gender == element->gender))) {
                    float count = (float)age_data_compute_stat(iter, element->gender, element->position);

                    // fixed-width percentages
                    float bar_ratio = (max_count > 0) ? (count / (float)max_count) : 0.0f;
                    float ratio = (sum_count > 0) ? (count / (float)sum_count) : 0.0f;


                    element->bar_size = (int)((float)bar_size * bar_ratio);
                    sum_ratio += ratio;
                    fprintf(fmt, "%s%6.2f%% " RESET, element->color, ratio * 100.0f);
                } else {
                    element->bar_size = 0;
                }

                total_bar_len += element->bar_size;
            }

            // fixed-width age & total percentage
            if (iter->age == -1) {
                fprintf(fmt, "Inconnu (%6.2f%%)  ", sum_ratio * 100.0f);
            } else {
                fprintf(fmt, "%3d ans (%6.2f%%)  ", iter->age, sum_ratio * 100.0f);
            }

            int pad_len = bar_size - total_bar_len;
            if (pad_len < 0) pad_len = 0;

            int left_pad  = pad_len / 2;
            //int right_pad = pad_len - left_pad;

            fprintf(fmt, "%*s", left_pad, "");

            for (int i = 0; i < 3; i++) {
                BarElement *element = &elements[i];

                if (element->bar_size > 0) {
                    fprintf(fmt, "%s%*s" RESET, element->color, element->bar_size, "");
                }
            }

            //fprintf(fmtstream, "%*s", right_pad, "");
        } else {
            // TODO: wut?
        }

        fprintf(fmt, RESET "\n");
        iter = iter->next;
    }
}
