#include "age_data.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "display/display.h"
#include "main.h"
#include "load.h"
#include "age_data_display.h"


// TO THINK ABOUT
// 1. PAR GENRE / TYPE
// Filtre : [GENRE]: CONDUCTEUR PASSAGER ....
//          [TYPE] : H/F/A


// private definitions

static int16_t user_age(CarCrashCSVRow row);
static void append_row_to_counts(AgeDataNode* node, CarCrashCSVRow row);



// public implementation

int main_age_data(FILE *file) {
    AgeDataNode *list = age_data_load(file);
    
    Display display;
    
    display_open(&display);
    age_data_display(list);
    display_close(&display);

    age_data_free(list);

    return EXIT_SUCCESS; 
}


AgeDataNode *age_data_create_node(int16_t age) {
    AgeDataNode *node = calloc(1, sizeof(AgeDataNode));
    if (node == NULL) {
        fprintf(stderr, "age_data_create_node: erreur d'allocation.\n");
        exit(EXIT_FAILURE);
    }

    node->age = age;
    return node;
}


AgeDataNode *age_data_load(FILE *file) {
    if (file == NULL) {
        fprintf(stderr, "<erreur> age_data_load: file est NULL.\n");
        exit(EXIT_FAILURE);
    }


    AgeDataNode *list = NULL;

    CarCrashCSVRow row;
    while (read_crash_row(file, &row)) {
        int16_t age = user_age(row);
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

        append_row_to_counts(found, row);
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

// private implementation


void append_row_to_counts(AgeDataNode* node, CarCrashCSVRow row) {
    if (node == NULL) {
        return;
    }

    GenderStatistics *info;

    switch (row.gender) {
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

    switch (row.user_type) {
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

int16_t user_age(CarCrashCSVRow row) {
    if (row.year == 0 || row.birth_year == 0) return -1;
    
    int64_t age = (int64_t)row.year - (int64_t)row.birth_year;
    
    if (age < INT16_MIN || age > INT16_MAX) {
        return -1;
    }

    return (int16_t)age;
}