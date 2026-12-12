#include "main.h"

#include <assert.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>



#include "age_data/age_data_list.h"

#include "display/ansi_codes.h"
#include "display/display.h"
#include "display/modals/modal.h"
#include "display/modals/lines_failed_to_load.h"
#include "display/modals/ask_choice.h"
#include "display/modals/show_message.h"




/* ========= PRIVATE DEFINITIONS ========= */

#define COLOR_FEMALE     BG_PINK
#define COLOR_MALE       BG_BLUE
#define COLOR_OTHER      BG_WHITE

#define COLOR_DRIVER     BG_RED
#define COLOR_PASSENGER  BG_DEEP_BLUE
#define COLOR_PEDESTRIAN BG_GREEN


/**
 * Represents the user-choosed statistics mode.
 */
typedef enum StatisticsMode_e {
    BY_USER_LOCATION,   // by user location and age
    BY_USER_GENDER,     // by user gender   and age
} StatisticsMode;

typedef struct RenderData_s {
    const AgeDataNode *list;
    StatisticsMode mode;
    StatFilter filter;
} RenderData;

typedef struct RenderBarElement_s {
    const char *color;
    int bar_size;
    StatFilter selector;
} RenderBarElement;


/**
 * Callback function to render the age-pyramid.
 */
static void age_graph_render(void *graph_settings, const struct winsize *win_size, FILE *fmt);

static bool age_ask_filters(StatFilter *filter);
static bool age_ask_mode(StatisticsMode *mode);
static bool age_ask_should_filter(bool *should_filter);

/* ========= PUBLIC IMPLEMENTATION ========= */

int main_age_data(FILE *file) {
    int failed = 0;
    AgeDataNode *list = age_data_load(file, &failed); // list is non-null
    
    Display display;
    display_open(&display);

    if (failed > 0) {
        display_lines_failed(failed);
    }

    RenderData data = {
        .list = list,
    };
    for (;;) {
        bool filter;

        if (!age_ask_mode(&data.mode)) break;
        if (!age_ask_should_filter(&filter)) break;

        if (filter) {
            if (!age_ask_filters(&data.filter)) {
                break;
            }
        } else {
            data.filter.gender = GENDER_ALL;
            data.filter.location = POS_ALL;
        }

        if (show_message_dynamic(
            &(ModalProperties) {
                .title = "AGE_DATA",
                .ok = "Retour",
                .exit = "Suivant",
                .sticky = data.mode == BY_USER_GENDER
                    ? ( COLOR_MALE   " Hommes " ANSI_RESET "   " 
                        COLOR_FEMALE " Femmes " ANSI_RESET "   "
                        COLOR_OTHER  " Autre "  ANSI_RESET "\n\n" )
                    : ( COLOR_DRIVER     " Conducteurs " ANSI_RESET "   "
                        COLOR_PASSENGER  " Passagers "   ANSI_RESET "   "
                        COLOR_PEDESTRIAN " Piétons "     ANSI_RESET "\n\n")
            },
            &data,
            &age_graph_render
        ) != ACTION_OK) {
            break;
        }
    }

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
        ? BY_USER_LOCATION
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

static bool age_ask_filters(StatFilter *filter) {
    assert(filter != NULL);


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

    filter->gender = 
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
            "Passager  ",
            "Piéton   ",
            NULL
        },
        choicep
    ) != ACTION_OK) {
        return false;
    }

    filter->location = 
        (choicep[0] ? POS_DRIVER     : POS_NONE) |
        (choicep[1] ? POS_PASSENGER  : POS_NONE) |
        (choicep[2] ? POS_PEDESTRIAN : POS_NONE);

    return true;
}


static void age_graph_render(void *graph_settings, const struct winsize *win_size, FILE *fmt) {
    const RenderData *graph = graph_settings;

    const AgeDataNode *list = graph->list;
    const StatisticsMode stat_mode = graph->mode;
    const StatFilter filter = graph->filter;

    const int bar_size = win_size->ws_col > 60 ? win_size->ws_col - 50 : 10;

    // should bars be full width even though we have filters?

    int max_count = INT32_MIN;

    // find max
    const AgeDataNode *iter = list;
    while (iter != NULL)
    {
        /*const int count = mode == BY_USER_LOCATION
            ? age_data_count_number(iter, gender, POS_ALL)
            : age_data_count_number(iter, GENDER_ALL, position);*/
        const int count = age_data_count_number(iter, filter);

        if (count > max_count) {
            max_count = count;
        }

        iter = iter->next;
    }

    // print
    RenderBarElement *elements = stat_mode == BY_USER_LOCATION
        ? (RenderBarElement[3]){
            { .color = COLOR_DRIVER,     .selector = { .gender = filter.gender, .location = POS_DRIVER } },
            { .color = COLOR_PASSENGER,  .selector = { .gender = filter.gender, .location = POS_PASSENGER  } },
            { .color = COLOR_PEDESTRIAN, .selector = { .gender = filter.gender, .location = POS_PEDESTRIAN } },
        }
        : (RenderBarElement[3]){
            { .color = COLOR_MALE,   .selector = { .gender = GENDER_MALE,   .location = filter.location } },
            { .color = COLOR_FEMALE, .selector = { .gender = GENDER_FEMALE, .location = filter.location } },
            { .color = COLOR_OTHER,  .selector = { .gender = GENDER_OTHER,  .location = filter.location } },
        };

    iter = list;
    while (iter != NULL) {
        const int sum_count = age_data_count_number(iter, filter);

        float sum_ratio = 0.0f;

        // compute exact segment widths so padding + segments == (int)bar_size
        int total_bar_len = 0;

        for (int i = 0; i < 3; i++) {
            RenderBarElement *element = &elements[i];

            if ((element->selector.location & filter.location) && (element->selector.gender & filter.gender)) {
                const float count = (float)age_data_count_number(iter, element->selector);

                // fixed-width percentages
                const float bar_ratio = (max_count > 0) ? (count / (float)max_count) : 0.0f;
                const float ratio = (sum_count > 0) ? (count / (float)sum_count) : 0.0f;


                element->bar_size = (int)((float)bar_size * bar_ratio);
                sum_ratio += ratio;
                fprintf(fmt, "%s%6.2f%% " ANSI_RESET, element->color, ratio * 100.0f);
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

        fprintf(fmt, "%*s", left_pad, "");

        for (int i = 0; i < 3; i++) {
            const RenderBarElement *element = &elements[i];

            if (element->bar_size > 0) {
                fprintf(fmt, "%s%*s" ANSI_RESET, element->color, element->bar_size, "");
            }
        }

        fprintf(fmt, ANSI_RESET "\n");
        iter = iter->next;
    }
}
