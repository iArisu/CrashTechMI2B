#include <assert.h>

#include "main.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>


#include "display/display.h"
#include "age_data/age_data_list.h"
#include "display/modals/ask_choice.h"

#include "display/modals/modal.h"
#include "display/modals/show_message.h"
#include "display/term.h"



/* ========= PRIVATE DEFINITIONS ========= */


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

typedef struct BarElement_s {
    const char *color;
    GenderQuery gender;
    UserPositionQuery position;
    int bar_size;
} BarElement;


static void age_display(AgeDataNode *list);
static void age_graph_render(void *graph_settings, const struct winsize *win_size, FILE *fmt);



/* ========= PUBLIC IMPLEMENTATION ========= */

int main_age_data(FILE *file) {
    AgeDataNode *list = age_data_load(file);

    if (list == NULL) {
        fprintf(stderr, "AGE_DATA: données non chargées.\n");
        exit(EXIT_FAILURE);
    }
    
    Display display;
    display_open(&display);

    age_display(list);

    display_close(&display);
    age_data_free(list);

    return EXIT_SUCCESS; 
}


/* ========= PRIVATE IMPLEMENTATION ========= */

static ModalResult age_ask_mode(StatisticsMode *mode) {
    assert(mode != NULL);

    size_t chosen;
    if (ask_choice(
        &(ModalProperties) {
            .title = "AGE_DATA",
            .question = "Comment souhaitez-vous consulter les statistiques ?",
            .ok = "Suivant",
            .exit = "Quitter",
            .sticky = "<...> par âge"
        },
        (char*[]) {
            "Types de personnes",
            "     Par genre    ",
            NULL
        },
        0,
        &chosen
    ) != ACTION_OK) {
        return ACTION_EXIT;
    }

    *mode = (chosen == 0)
        ? BY_USER_TYPE
        : BY_USER_GENDER;
    return ACTION_OK;
}

static ModalResult age_ask_should_filter(bool *should_filter) {
    assert(should_filter != NULL);

    size_t chosen;
    if (ask_choice(
        &(ModalProperties) {
            .title = "AGE_DATA",
            .question = "Souhaitez-vous appliquer des filtres ?",
            .ok = "Suivant",
            .exit = "Quitter",
        },
        (char*[]) {
            "Oui",
            "Non",
            NULL
        },
        0,
        &chosen
    ) != ACTION_OK) {
        return ACTION_EXIT;
    }

    *should_filter = chosen == 0 ? true : false;
    return ACTION_OK;
}

static ModalResult age_ask_filters(GenderQuery *gender, UserPositionQuery *position) {
    assert(gender != NULL);
    assert(position != NULL);

    size_t chosen;
    if (ask_choice(
        &(ModalProperties) {
            .title = "AGE_DATA",
            .question = "Filtre par genre",
            .ok = "Suivant",
            .exit = "Quitter",
        },
        (char*[]) {
            "Homme",
            "Femme",
            "Autre",
            "Tous",
            NULL
        },
        3,
        &chosen
    ) != ACTION_OK) {
        return ACTION_EXIT;
    }

    *gender = chosen == 0 ? GENDER_MALE :
            chosen == 1 ? GENDER_FEMALE :
            chosen == 2 ? GENDER_OTHER :
            GENDER_ALL;


    if (ask_choice(
        &(ModalProperties) { .title = "AGE_DATA", .question = "Filtre par position", .ok = "Suivant", .exit = "Quitter", },
        (char*[]) {
            "Conducteur",
            "Passager",
            "Piéton",
            "Tous",
            NULL
        },
        3,
        &chosen
    ) != ACTION_OK) {
        return ACTION_EXIT;
    }

    switch (chosen) {
        case 0: *position = POS_DRIVER;     break;
        case 1: *position = POS_PASSENGER;  break;
        case 2: *position = POS_PEDESTRIAN; break;

        default:
        case 3: *position = POS_ALL;        break;
    }

    return ACTION_OK;
}

static void age_display(AgeDataNode *list) {
    while (1) {
        StatisticsMode mode;
        if (age_ask_mode(&mode) != ACTION_OK) {
            break;
        }

        bool filter;
        if (age_ask_should_filter(&filter) != ACTION_OK) {
            break;
        }

        GenderQuery gender = GENDER_ALL;
        UserPositionQuery position = POS_ALL;

        if (filter) {
            if (age_ask_filters(&gender, &position) != ACTION_OK) {
                break;
            }
        }

        if (show_message_dynamic(
            &(ModalProperties) {
                .title = "AGE_DATA",
                .ok = "Retour",
                .exit = "Suivant",
                .sticky = mode == BY_USER_GENDER
                    ? COLOR_MALE " Hommes " RESET "   " COLOR_FEMALE " Femmes " RESET "   "  COLOR_OTHER " Autre " RESET "\n\n"
                    : ( COLOR_DRIVER " Conducteurs " RESET "   "
                        COLOR_PASSENGER " Passagers " RESET "   "
                        COLOR_PEDESTRIAN " Piétons " RESET "\n\n")
            },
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

void age_graph_render(void *graph_settings, const struct winsize *win_size, FILE *fmt) {
    const GraphSettings *graph = graph_settings;

    AgeDataNode *list = graph->list;
    const StatisticsMode mode = graph->mode;
    const GenderQuery gender = graph->gender;
    const UserPositionQuery position = graph->type;

    const int bar_size = win_size->ws_col > 60 ? win_size->ws_col - 50 : 10;


    int max_count = INT32_MIN;

    // find max
    AgeDataNode *iter = list;
    while (iter != NULL)
    {
        const int count = mode == BY_USER_TYPE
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


            const int sum_count = mode == BY_USER_TYPE
                ? age_data_compute_stat(iter, gender, POS_ALL)
                : age_data_compute_stat(iter, GENDER_ALL, position);

            float sum_ratio = 0.0f;

            // compute exact segment widths so padding + segments == (int)bar_size
            int total_bar_len = 0;

            for (int i = 0; i < 3; i++) {
                BarElement *element = &elements[i];

                if ((mode == BY_USER_TYPE && (position == POS_ALL || position == element->position)) ||
                    (mode == BY_USER_GENDER && (gender == GENDER_ALL || gender == element->gender))) {
                    const float count = (float)age_data_compute_stat(iter, element->gender, element->position);

                    // fixed-width percentages
                    const float bar_ratio = (max_count > 0) ? (count / (float)max_count) : 0.0f;
                    const float ratio = (sum_count > 0) ? (count / (float)sum_count) : 0.0f;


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

            const int left_pad  = pad_len / 2;
            //int right_pad = pad_len - left_pad;

            fprintf(fmt, "%*s", left_pad, "");

            for (int i = 0; i < 3; i++) {
                const BarElement *element = &elements[i];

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
