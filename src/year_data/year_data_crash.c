#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "load.h"
#include "year_data.h"
#include "year_data_crash.h"



/* ========= PRIVATE DEFINITIONS ========= */

static YearDataCrashNode *create_crash_node(CarCrashCSVRow row);
static YearDataCrashNode *insert_crash(YearDataCrashNode *list, CarCrashCSVRow row);
static void free_crash_list(YearDataCrashNode *list);

static YearDataCrashNode *merge_sort(YearDataCrashNode *head);
static YearDataCrashNode *merge_sort_split(YearDataCrashNode *head);
static YearDataCrashNode *merge_sort_merge(YearDataCrashNode *first, YearDataCrashNode *second);



/* ========= PUBLIC IMPLEMENTATION ========= */

YearDataBucket *load_crashes_by_year(FILE *file, int *failed) {
    if (file == NULL) {
        fprintf(stderr, "load_crashes_by_year: file est NULL.\n");
        exit(EXIT_FAILURE);
    }

    YearDataBucket *bucket = calloc(1, sizeof(YearDataBucket));
    if (bucket == NULL) {
        fprintf(stderr, "load_crashes_by_year: erreur d'allocation.\n");
        exit(EXIT_FAILURE);
    }

    if (failed != NULL) {
        *failed = 0;
    }
    
    CarCrashCSVRow row;
    while (read_crash_row(file, &row, failed)) {
        int index = (int)row.year - START_YEAR;
        if (index < 0 || index >= NUM_YEARS) {
            free_crash_row(&row);
            continue;
        }

        bucket->years[index] = insert_crash(bucket->years[index], row);
        free_crash_row(&row);
    }

    if (ferror(file) || !feof(file)) {
        fprintf(stderr, "load_crashes_by_year: erreur lors du chargement des accidents (FILE * cassé).\n");
        exit(EXIT_FAILURE);
    }

    fclose(file);
    

    for (int i = 0; i < NUM_YEARS; i++) {
        bucket->years[i] = merge_sort(bucket->years[i]);
    }

    return bucket;
}

void free_crashes_by_year(YearDataBucket *bucket) {
    if (bucket == NULL) {
        return;
    }

    for (int i = 0; i < NUM_YEARS; i++) {
        free_crash_list(bucket->years[i]);
    }

    free(bucket);
}




/* ========= PRIVATE IMPLEMENTATION ========= */

static YearDataCrashNode *create_crash_node(CarCrashCSVRow row) {
    YearDataCrashNode *new = malloc(sizeof(YearDataCrashNode));
    if (new == NULL) {
        fprintf(stderr, "create_crash_node: erreur d'allocation.\n");
        exit(EXIT_FAILURE);
    }

    new->collision_id = row.collision_id;
    new->severity = row.severity;
    new->next = NULL;    

    return new;
}


static YearDataCrashNode *merge_sort_split(YearDataCrashNode *head) {
    if (head == NULL) return NULL;
    YearDataCrashNode *fast = head;
    YearDataCrashNode *slow = head;

    // move the fast pointer two steps and slow 
    // pointer only one until fast reaches the end
    while (fast != NULL && fast->next != NULL) {
        fast = fast->next->next;
        if (fast != NULL) {
            slow = slow->next;
        }
    }

    // split the list into two halves
    YearDataCrashNode *tmp = slow->next;
    slow->next = NULL;
    return tmp;
}

static YearDataCrashNode *merge_sort_merge(YearDataCrashNode *first, YearDataCrashNode *second) {
    YearDataCrashNode dummy = { .next = NULL };
    YearDataCrashNode *tail = &dummy;

    // if a list is empty, return the other
    if (first == NULL) return second;
    if (second == NULL) return first;

    while (first != NULL && second != NULL) {
        if (first->collision_id > second->collision_id) {
            tail->next = first;
            first = first->next;
        } else {
            tail->next = second;
            second = second->next;
        }
        tail = tail->next;
    }

    // attach whichever list still has remaining nodes
    tail->next = (first != NULL) ? first : second;

    return dummy.next;
}

static YearDataCrashNode *merge_sort(YearDataCrashNode *head) {
    if (head == NULL || head->next == NULL)
        return head;

    // split the list into two halves
    YearDataCrashNode *second = merge_sort_split(head);

    // recursively sort each half
    head = merge_sort(head);
    second = merge_sort(second);

    // merge the two sorted halves
    return merge_sort_merge(head, second);
}

static YearDataCrashNode *insert_crash(YearDataCrashNode *list, CarCrashCSVRow row) {
    YearDataCrashNode *new = create_crash_node(row);
    new->next = list;
    return new;
}


static void free_crash_list(YearDataCrashNode *list) {
    if (list == NULL) return;
    YearDataCrashNode *iter = list;

    while (iter != NULL) {
        YearDataCrashNode *tmp = iter;
        iter = iter->next;
        free(tmp);
    }
}