#include "main.h"

#include <assert.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>



#include "age_data/age_data_render.h"
#include "age_data/age_data_list.h"

#include "display/ansi_codes.h"
#include "display/display.h"
#include "display/modals/modal.h"
#include "display/modals/lines_failed_to_load.h"
#include "display/modals/ask_choice.h"
#include "display/modals/show_message.h"




/* ========= PRIVATE DEFINITIONS ========= */






/**
 * Callback function to render the age-pyramid.
 */
static void age_graph_render(void *graph_settings, const struct winsize *win_size, FILE *fmt);

static bool age_ask_mode(StatisticsMode *mode);
static bool age_ask_step(size_t *step);
static bool age_ask_should_filter(bool *should_filter);
static bool age_ask_filters(StatFilter *filter);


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
        .step = 1,
    };
    for (;;) {
        bool filter;

        if (!age_ask_mode(&data.mode)) break;
        if (!age_ask_step(&data.step)) break;
        if (!age_ask_should_filter(&filter)) break;

        if (filter) {
            if (!age_ask_filters(&data.filter)) {
                break;
            }
        } else {
            data.filter.gender = GENDER_ALL;
            data.filter.location = POS_ALL;
        }

        age_data_show_graph(&data);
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

static bool age_ask_step(size_t *step) {
    assert(step != NULL);

    size_t chosen;
    if (ask_choice(
        &(ModalProperties) {
            .title = "AGE_DATA",
            .question = "Combien d'années par barre ?",
            DEFAULT_BUTTONS,
        },
        (char*[]) {
            "1 an",
            "2 ans",
            "5 ans",
            NULL
        },
        0,
        &chosen
    ) != ACTION_OK) {
        return false;
    }

    *step = (chosen == 0) ? 1 : (chosen == 1) ? 2 : 5;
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

