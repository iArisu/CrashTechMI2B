#include "age_data.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "main.h"
#include "load.h"
#include "age_data_display.h"


// private definitions

int8_t user_age(CarCrashCSVRow row);
void append_row_to_counts(AgeDataNode* chain, CarCrashCSVRow row);



// public implementation

int main_agedata(FILE *file) {
    AgeDataNode *list = age_data_load(file);

    if (list == NULL) {
        fprintf(stderr, "main_agedata: erreur de chargement de l'AVL depuis le CSV.\n");
        return EXIT_FAILURE;
    }
    
    if (ferror(file) || !feof(file)) {
        fprintf(stderr, "main_agedata erreur de chargement de l'AVL depuis le CSV (FILE * cassé).\n");
        return EXIT_FAILURE;
    }

    fclose(file);
    
    age_data_display(list);
    age_data_free(list);

    return EXIT_SUCCESS; 
}


AgeDataNode *age_data_create_node(int8_t age) {
    AgeDataNode *node = calloc(1, sizeof(AgeDataNode));
    if (node == NULL) {
        fprintf(stderr, "age_data_create_node: erreur d'allocation.\n");
        exit(EXIT_FAILURE);
    }

    node->age = age;
    return node;
}


AgeDataNode *age_data_load(FILE *file) {
    AgeDataNode *list = NULL;

    CarCrashCSVRow row;
    while (read_crash_row(file, &row)) {
        int8_t age = user_age(row);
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
            info = &node->males;
            break;
        case 2:
            info = &node->females;
            break;

        case 3:
        default:
            info = &node->others;
            break;
    }

    info->total_count++;
    switch (row.user_type) {
        case 1: 
            info->driver_count++;
            break;
        case 2:
            info->passenger_count++;
            break;

        case 3:
        default:
            info->pedestrian_count++;
            break;
    }
}

int8_t user_age(CarCrashCSVRow ligne) {
    if (ligne.birth_year == 0) return -1;
    if (ligne.year == 0) return -2;
    return (int8_t)(ligne.year - ligne.birth_year);
}