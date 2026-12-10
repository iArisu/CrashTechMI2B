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
    const AgeDataNode *list;
    StatisticsMode mode;
    GenderQuery gender_filter;
    UserPositionQuery position_filter;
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

static bool age_ask_mode(StatisticsMode *mode) {
    assert(mode != NULL);

    size_t chosen;
    if (ask_choice(
        &(ModalProperties) {
            .title = "AGE_DATA",
            .question = "Comment souhaitez-vous consulter les statistiques ?",
            DEFAULT_BUTTONS,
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
        return false;
    }

    *mode = (chosen == 0)
        ? BY_USER_TYPE
        : BY_USER_GENDER;
    return true;
}

static bool age_ask_should_filter(bool *should_filter) {
    assert(should_filter != NULL);

    size_t chosen;
    if (ask_choice(
        &(ModalProperties) {
            .title = "AGE_DATA",
            .question = "Souhaitez-vous appliquer des filtres ?",
            DEFAULT_BUTTONS,
        },
        (char*[]) {
            "Oui",
            "Non",
            NULL
        },
        0,
        &chosen
    ) != ACTION_OK) {
        return false;
    }

    *should_filter = chosen == 0 ? true : false;
    return true;
}

static bool age_ask_filters(GenderQuery *gender, UserPositionQuery *position) {
    assert(gender != NULL);
    assert(position != NULL);


    bool choiceg[3] = { true, true, true };
    if (ask_choice_multiple(
        &(ModalProperties) {
            .title = "AGE_DATA",
            .question = "Filtre par genre",
            DEFAULT_BUTTONS,
        },
        (char*[]) {
            "Homme",
            "Femme",
            "Autre",
            NULL
        },
        choiceg
    ) != ACTION_OK) {
        return false;
    }

    *gender = 
        (choiceg[0] ? GENDER_MALE   : GENDER_NONE) |
        (choiceg[1] ? GENDER_FEMALE : GENDER_NONE) |
        (choiceg[2] ? GENDER_OTHER  : GENDER_NONE);


    bool choicep[3] = { true, true, true };
    if (ask_choice_multiple(
        &(ModalProperties) {
            .title = "AGE_DATA",
            .question = "Filtre par position",
            DEFAULT_BUTTONS,
        },
        (char*[]) {
            "Conducteur",
            "Passager   ",
            "Piéton   ",
            NULL
        },
        choicep
    ) != ACTION_OK) {
        return false;
    }

    *position = 
        (choicep[0] ? POS_DRIVER     : POS_NONE) |
        (choicep[1] ? POS_PASSENGER  : POS_NONE) |
        (choicep[2] ? POS_PEDESTRIAN : POS_NONE);

    return true;
}

static void age_display(AgeDataNode *list) {
    while (1) {
        StatisticsMode mode;
        bool filter;
        GenderQuery gender = GENDER_ALL;
        UserPositionQuery position = POS_ALL;

        if (!age_ask_mode(&mode)) break;
        if (!age_ask_should_filter(&filter)) break;
        if (filter && !age_ask_filters(&gender, &position)) break;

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
                .gender_filter = gender,
                .position_filter = position
            },
            &age_graph_render
        ) != ACTION_OK) {
            break;
        }
    }
}

void age_graph_render(void *graph_settings, const struct winsize *win_size, FILE *fmt) {
    const GraphSettings *graph = graph_settings;

    const AgeDataNode *list = graph->list;
    const StatisticsMode mode = graph->mode;
    const GenderQuery gender_filter = graph->gender_filter;
    const UserPositionQuery position_filter = graph->position_filter;

    const int bar_size = win_size->ws_col > 60 ? win_size->ws_col - 50 : 10;

    // should bars be full width even though we have filters?

    int max_count = INT32_MIN;

    // find max
    const AgeDataNode *iter = list;
    while (iter != NULL)
    {
        /*const int count = mode == BY_USER_TYPE
            ? age_data_compute_stat(iter, gender, POS_ALL)
            : age_data_compute_stat(iter, GENDER_ALL, position);*/
        const int count = age_data_compute_stat(iter, gender_filter, position_filter);

        if (count > max_count) {
            max_count = count;
        }

        iter = iter->next;
    }

    // print
    BarElement *elements = mode == BY_USER_TYPE
        ? (BarElement[3]){
            { .color = COLOR_DRIVER,     .gender = gender_filter, .position = POS_DRIVER     },
            { .color = COLOR_PASSENGER,  .gender = gender_filter, .position = POS_PASSENGER  },
            { .color = COLOR_PEDESTRIAN, .gender = gender_filter, .position = POS_PEDESTRIAN },
        }
        : (BarElement[3]){
            { .color = COLOR_MALE,   .gender = GENDER_MALE,   .position = position_filter },
            { .color = COLOR_FEMALE, .gender = GENDER_FEMALE, .position = position_filter },
            { .color = COLOR_OTHER,  .gender = GENDER_OTHER,  .position = position_filter },
        };

    iter = list;
    while (iter != NULL) {
        const int sum_count = age_data_compute_stat(iter, gender_filter, position_filter);
            /*mode == BY_USER_TYPE
            ? age_data_compute_stat(iter, gender, POS_ALL)
            : age_data_compute_stat(iter, GENDER_ALL, position)*/;

        float sum_ratio = 0.0f;

        // compute exact segment widths so padding + segments == (int)bar_size
        int total_bar_len = 0;

        for (int i = 0; i < 3; i++) {
            BarElement *element = &elements[i];

            if ((position_filter & element->position) == element->position
                && (gender_filter & element->gender) == element->gender) {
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

        fprintf(fmt, RESET "\n");
        iter = iter->next;
    }
}
