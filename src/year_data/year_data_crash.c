#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "load.h"
#include "constants.h"
#include "year_data_crash.h"



// private definitions

YearDataCrashNode *create_crash_node(CarCrashCSVRow row);
YearDataCrashNode *insert_crash(YearDataCrashNode *list, CarCrashCSVRow row);
void free_crash_list(YearDataCrashNode *list);

YearDataCrashNode *merge_sort(YearDataCrashNode *head);
YearDataCrashNode *merge_sort_split(YearDataCrashNode *head);
YearDataCrashNode *merge_sort_merge(YearDataCrashNode *first, YearDataCrashNode *second);



// public implementation

YearDataBucket *load_crashes_by_year(FILE *file) {
    if (file == NULL) {
        exit(44);
    }

    YearDataBucket *bucket = calloc(1, sizeof(YearDataBucket));
    if (bucket == NULL) {
        exit(47);
    }
    
    CarCrashCSVRow row;
    while (read_crash_row(file, &row)) {
        int index = (int)row.year - START_YEAR;
        if (index < 0 || index >= NUM_YEARS) {
            // throw error?
            continue;
        }

        bucket->years[index] = insert_crash(bucket->years[index], row);
    }

    if (ferror(file) || !feof(file)) {
        exit(48);
    }

    for (int i = 0; i < NUM_YEARS; i++) {
        bucket->years[i] = merge_sort(bucket->years[i]);
    }

    fclose(file);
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



// private implementation

YearDataCrashNode *create_crash_node(CarCrashCSVRow row) {
    YearDataCrashNode *new = malloc(sizeof(YearDataCrashNode));
    if (new != NULL) {
        new->collision_id = row.collision_id;
        new->severity = row.severity;
        new->next = NULL;    
    }

    return new;
}


YearDataCrashNode *merge_sort_split(YearDataCrashNode *head) {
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

YearDataCrashNode *merge_sort_merge(YearDataCrashNode *first, YearDataCrashNode *second) {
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

YearDataCrashNode *merge_sort(YearDataCrashNode *head) {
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

YearDataCrashNode *insert_crash(YearDataCrashNode *list, CarCrashCSVRow row) {
    YearDataCrashNode *new = create_crash_node(row);

    if (new == NULL) {
        exit(490);
    }

    new->next = list;
    return new;

    /*

    if (list == NULL || list->collision_id < row.collision_id) {
        new->next = list;
        return new;
    }

    YDCrashNode *iter = list;
    while (iter->next != NULL && (iter->next->collision_id >= row.collision_id)) {
        iter = iter->next;
    }

    // we have: iter->next < row < iter
    // let's insert row between iter->next and iter:
    
    new->next = iter->next;
    iter->next = new;

    return list;*/
}


void free_crash_list(YearDataCrashNode *list) {
    if (list == NULL) return;
    YearDataCrashNode *iter = list;

    while (iter != NULL) {
        YearDataCrashNode *tmp = iter;
        iter = iter->next;
        free(tmp);
    }
}