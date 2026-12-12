#include "age_data_list.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "load.h"



/* ========= PRIVATE DEFINITIONS ========= */

static AgeDataNode *age_data_create_node(int16_t age);
static int16_t user_age(const CarCrashCSVRow *row);
static void append_row_to_counts(AgeDataNode* node, const CarCrashCSVRow *row);

/**
 * Counts the number of persons matching the filter, in a 
 * given genre of a given year.
 */
static int age_data_count(const GenderStatistics *stats, StatFilter filter);




/* ========= PUBLIC IMPLEMENTATION ========= */

AgeDataNode *age_data_load(FILE *file, int *failed) {
    if (file == NULL) {
        fprintf(stderr, "age_data_load: Erreur, file est NULL.\n");
        exit(EXIT_FAILURE);
    }


    AgeDataNode *list = NULL;

    if (failed != NULL) {
        *failed = 0;
    }

    CarCrashCSVRow row;
    while (read_crash_row(file, &row, failed)) {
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

    if (ferror(file) || !feof(file)) {
        fprintf(stderr, "age_data_load: Erreur de chargement de la liste depuis le CSV (FILE * cassé).\n");
        exit(EXIT_FAILURE);
    }

    fclose(file);

    
    if (list == NULL) {
        fprintf(stderr, "age_data_load: Erreur, aucun accident chargé depuis le CSV dans la liste.\n");
        exit(EXIT_FAILURE);
    }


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



int age_data_count_number(const AgeDataNode *node, const StatFilter filter) {
    int count = 0;

    if (node != NULL) {
        if (filter.gender & GENDER_MALE)   count += age_data_count(&node->stats_male, filter);
        if (filter.gender & GENDER_FEMALE) count += age_data_count(&node->stats_female, filter);
        if (filter.gender & GENDER_OTHER)  count += age_data_count(&node->stats_other, filter);
    }

    return count;
}


/* ========= PRIVATE IMPLEMENTATION ========= */

static AgeDataNode *age_data_create_node(const int16_t age) {
    errno = 0;
    AgeDataNode *node = calloc(1, sizeof(AgeDataNode));
    if (node == NULL) {
        // Panic: we just had an allocation failure.
        // Show meaningful error messages and exit.

        fprintf(stderr, "age_data_create_node: erreur d'allocation.\n");

        // malloc supports libc's error code
        if (errno != 0) {
            fprintf(stderr, "Motif libc: %s\n", strerror(errno));
        }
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
        case USER_GENDER_MALE:   info = &node->stats_male;   break;
        case USER_GENDER_FEMALE: info = &node->stats_female; break;
        case USER_GENDER_OTHER:  info = &node->stats_other;  break;

        default: return; // safeguard
    }

    switch (row->user_type) {
        case USER_TYPE_DRIVER:      info->driver_count++;     break;
        case USER_TYPE_PASSENGER:   info->passenger_count++;  break;
        case USER_TYPE_PEDESTRIAN:  info->pedestrian_count++; break;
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



static int age_data_count(const GenderStatistics *stats, const StatFilter filter) {
    int count = 0;

    if (stats != NULL) {
        if (filter.location & POS_DRIVER)     count += stats->driver_count;
        if (filter.location & POS_PASSENGER)  count += stats->passenger_count;
        if (filter.location & POS_PEDESTRIAN) count += stats->pedestrian_count;
    }
    return count;
}