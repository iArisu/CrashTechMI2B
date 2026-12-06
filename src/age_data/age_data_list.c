#include "age_data_list.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "load.h"



/* ========= PRIVATE DEFINITIONS ========= */

static AgeDataNode *age_data_create_node(int16_t age);
static int16_t user_age(const CarCrashCSVRow *row);
static void append_row_to_counts(AgeDataNode* node, const CarCrashCSVRow *row);

/**
 * Counts the number of persons matching UserPositionQuery in GenderStatistics.
 */
static int age_data_count(const GenderStatistics *stats, UserPositionQuery type);




/* ========= PUBLIC IMPLEMENTATION ========= */

AgeDataNode *age_data_load(FILE *file) {
    if (file == NULL) {
        fprintf(stderr, "<erreur> age_data_load: file est NULL.\n");
        exit(EXIT_FAILURE);
    }


    AgeDataNode *list = NULL;

    CarCrashCSVRow row;
    while (read_crash_row(file, &row)) {
        const int16_t age = user_age(&row);
        AgeDataNode *found = age_data_find_age(list, age);

        if (found == NULL) {
            AgeDataNode *new = age_data_create_node(age);
            if (list == NULL || list->age > age) { // ascending order
                new->next = list;
                list = new;
            } else {
                AgeDataNode *iter = list;
                while (iter != NULL && iter->next != NULL) {
                    if (iter->next->age > age) {
                        break;
                    }
                    iter = iter->next;
                }
                new->next = iter->next;
                iter->next = new;
            }

            found = new;
        }

        if (found != NULL) {
            append_row_to_counts(found, &row);
        }
    }


    if (list == NULL) {
        fprintf(stderr, "<erreur> age_data_load: erreur de chargement de la liste depuis le CSV.\n");
        exit(EXIT_FAILURE);
    }

    if (ferror(file) || !feof(file)) {
        fprintf(stderr, "<erreur> age_data_load: erreur de chargement de la liste depuis le CSV (FILE * cassé).\n");
        exit(EXIT_FAILURE);
    }

    fclose(file);

    return list;
}

void age_data_free(AgeDataNode *list) {
    AgeDataNode *iter = list;
    while (iter != NULL) {
        AgeDataNode *tmp = iter;
        iter = iter->next;
        free(tmp);
    }
}


AgeDataNode *age_data_find_age(AgeDataNode *list, const int16_t age) {
    AgeDataNode *iter = list;

    while (iter != NULL && iter->age <= age) {
        if (iter->age == age) {
            return iter;
        }

        iter = iter->next;
    }

    return NULL;
}



int age_data_compute_stat(const AgeDataNode *node, const GenderQuery gender, const UserPositionQuery type) {
    if (node == NULL) return -1;

    switch (gender) {
    case GENDER_MALE:
    case GENDER_FEMALE:
    case GENDER_OTHER:
        return age_data_count(&node->stats[gender], type);

    case GENDER_ALL:
        return age_data_count(&node->stats[GENDER_MALE], type) +
            age_data_count(&node->stats[GENDER_FEMALE], type) +
            age_data_count(&node->stats[GENDER_OTHER], type);
    default:
        return -1;
    }
}


/* ========= PRIVATE IMPLEMENTATION ========= */

static AgeDataNode *age_data_create_node(const int16_t age) {
    AgeDataNode *node = calloc(1, sizeof(AgeDataNode));
    if (node == NULL) {
        fprintf(stderr, "age_data_create_node: erreur d'allocation.\n");
        exit(EXIT_FAILURE);
    }

    node->age = age;
    return node;
}


static void append_row_to_counts(AgeDataNode* node, const CarCrashCSVRow *row) {
    assert(node != NULL);
    assert(row != NULL);

    GenderStatistics *info;

    switch (row->gender) {
    case 1:
        info = &node->stats[GENDER_MALE];
        break;
    case 2:
        info = &node->stats[GENDER_FEMALE];
        break;

    case 3:
    default:
        info = &node->stats[GENDER_OTHER];
        break;
    }

    switch (row->user_type) {
    case 1:
        info->counts[POS_DRIVER]++;
        break;
    case 2:
        info->counts[POS_PASSENGER]++;
        break;

    case 3:
    default:
        info->counts[POS_PEDESTRIAN]++;
        break;
    }
}

static int16_t user_age(const CarCrashCSVRow *row) {
    assert(row != NULL);

    if (row->year == 0 || row->birth_year == 0) return -1;

    const int64_t age = (int64_t)row->year - (int64_t)row->birth_year;

    if (age < INT16_MIN || age > INT16_MAX) {
        return -1;
    }

    return (int16_t)age;
}



static int age_data_count(const GenderStatistics *stats, const UserPositionQuery type) {
    assert(stats != NULL);

    switch (type) {
    case POS_DRIVER:
    case POS_PASSENGER:
    case POS_PEDESTRIAN:
        return stats->counts[type];
    case POS_ALL:
        return stats->counts[POS_DRIVER] +
            stats->counts[POS_PASSENGER] +
            stats->counts[POS_PEDESTRIAN];
    default:
        return -1;
    }
}