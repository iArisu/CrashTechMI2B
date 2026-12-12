#include "age_data_render.h"

#include <stdio.h>
#include <stdlib.h>

#include "display/display.h"




#define COLOR_FEMALE     BG_PINK
#define COLOR_MALE       BG_BLUE
#define COLOR_OTHER      BG_WHITE

#define COLOR_DRIVER     BG_RED
#define COLOR_PASSENGER  BG_DEEP_BLUE
#define COLOR_PEDESTRIAN BG_GREEN


typedef struct RenderBarElement_s {
    const char *color;
    int bar_size;
    StatFilter selector;
} RenderBarElement;


static void age_graph_render(void *render_data, const struct winsize *win_size, FILE *fmt);

/**
 * AgeDataNode Helper.
 * 
 * Sum counts across a bucket of nodes sharing the same age group.
 * The bucket is defined by the start node and the end node (exclusive).
 * The filter is applied to count only the relevant gender/location combinations.
 */
static int bucket_count_number(const AgeDataNode *start, const AgeDataNode *end, StatFilter filter);

/**
 * AgeDataNode Helper.
 * 
 * Allows to split an AgeDataNode list into buckets of nodes sharing the same age group.
 * The bucket is defined by the start node and the end node (exclusive).
 * The step defines the size of the age group (e.g., step=5 means 0-4, 5-9, 10-14, etc.).
 * The function returns the first node of the next bucket, or NULL if there are no more nodes.
 * If the current node's age is negative (unknown), it is treated as its own bucket and the function returns the next node.
 * If the step is 1 or less, each node is treated as its own bucket and the function returns the next node.
 */
static const AgeDataNode *next_age_bucket(const AgeDataNode *iter, size_t step);


ModalResult age_data_show_graph(RenderData *data) {
    if (data == NULL || data->list == NULL) {
        fprintf(stderr, "age_data_show_graph: data or data->list is NULL.\n");
        exit(EXIT_FAILURE);
    }

    return show_message_dynamic(
        &(ModalProperties) {
            .title = "AGE_DATA",
            .ok = "Retour",
            .exit = "Quitter",
            .sticky = data->mode == BY_USER_GENDER
                ? ( COLOR_MALE   " Hommes " ANSI_RESET "   " 
                    COLOR_FEMALE " Femmes " ANSI_RESET "   "
                    COLOR_OTHER  " Autre "  ANSI_RESET "\n\n" )
                : ( COLOR_DRIVER     " Conducteurs " ANSI_RESET "   "
                    COLOR_PASSENGER  " Passagers "   ANSI_RESET "   "
                    COLOR_PEDESTRIAN " Piétons "     ANSI_RESET "\n\n")
        },
        data,
        &age_graph_render
    );
}


static void age_graph_render(void *graph_settings, const struct winsize *win_size, FILE *fmt) {
    const RenderData *graph = graph_settings;

    const AgeDataNode *list = graph->list;
    const StatisticsMode stat_mode = graph->mode;
    const StatFilter filter = graph->filter;
    const size_t step = graph->step;

    const int bar_size = win_size->ws_col > 60 ? win_size->ws_col - 50 : 10;

    // should bars be full width even though we have filters?

    int max_count = INT32_MIN;

    // find max
    const AgeDataNode *iter = list;
    while (iter != NULL) {
        const int count = bucket_count_number(iter, next_age_bucket(iter, step), filter);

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
        const AgeDataNode *next_bucket = next_age_bucket(iter, step);

        const int sum_count = bucket_count_number(iter, next_bucket, filter);

        float sum_ratio = 0.0f;

        // compute exact segment widths so padding + segments == (int)bar_size
        int total_bar_len = 0;

        for (int i = 0; i < 3; i++) {
            RenderBarElement *element = &elements[i];

            if ((element->selector.location & filter.location) && (element->selector.gender & filter.gender)) {
                const float count = (float)bucket_count_number(iter, next_bucket, element->selector);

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
            if (step > 1) {
                fprintf(fmt, "Inconnu     (%6d)  ", sum_count);
            } else {
                fprintf(fmt, "Inconnu (%6d)  ", sum_count);
            }
        } else {
            if (step > 1) {
                const int range_start = (iter->age / (int)step) * (int)step;
                int range_end   = (range_start + (int)step - 1);
                if (next_bucket == NULL) {
                    // compute the real ending age of the last bucket, which may be smaller than the step size
                    const AgeDataNode *last_node = iter;
                    while (last_node->next != NULL) {
                        last_node = last_node->next;
                    }
                    range_end = last_node->age;
                }
                fprintf(fmt, "%3d-%3d ans (%6d)  ", range_start, range_end, sum_count);
            } else {
                fprintf(fmt, "%3d ans (%6d)  ", iter->age, sum_count);
            }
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
        iter = next_bucket;
    }
}


static int bucket_count_number(const AgeDataNode *start, const AgeDataNode *end, StatFilter filter) {
    int total = 0;
    for (const AgeDataNode *n = start; n != end; n = n->next) {
        total += age_data_count_number(n, filter);
    }
    return total;
}

static const AgeDataNode *next_age_bucket(const AgeDataNode *iter, size_t step) {
    if (iter == NULL) return NULL;

    // Keep "Inconnu" (-1) as its own bucket
    if (iter->age < 0 || step <= 1) {
        return iter->next;
    }

    const int bucket_start = (iter->age / (int)step) * (int)step;
    const int bucket_end   = bucket_start + (int)step;

    const AgeDataNode *curr = iter->next;
    while (curr != NULL && curr->age >= 0 && curr->age < bucket_end) {
        curr = curr->next;
    }
    return curr;
}