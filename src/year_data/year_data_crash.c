#include <stdio.h>
#include <stdlib.h>

#include "load.h"
#include "constants.h"
#include "year_data_crash.h"



// private definitions

YDCrashNode *create_crash_node(CarCrashCSVRow row);
YDCrashNode *insert_crash(YDCrashNode *list, CarCrashCSVRow row);
void free_crash_list(YDCrashNode *list);

YDCrashNode *merge_sort(YDCrashNode *head);



// public implementation

YDCrashNode **load_crashes_by_year(FILE *file) {
    if (file == NULL) {
        exit(44);
    }

    // Array of N=NUM_YEARS linked-lists (by pointer : YearDataCrash *)
    // index is 'year - START_YEAR', bound checked
    YDCrashNode **year_buckets = malloc(NUM_YEARS * sizeof(YDCrashNode *));
    if (year_buckets == NULL) {
        exit(47);
    }

    for (int i = 0; i < NUM_YEARS; i++) {
        year_buckets[i] = NULL;
    }
    
    CarCrashCSVRow row;
    while (read_crash_row(file, &row)) {
        int index = row.year - START_YEAR;
        if (index < 0 || index >= NUM_YEARS) {
            exit(8654);
        }

        year_buckets[index] = insert_crash(year_buckets[index], row);
    }

    if (ferror(file) || !feof(file)) {
        exit(48);
    }

    for (int i = 0; i < NUM_YEARS; i++) {
        year_buckets[i] = merge_sort(year_buckets[i]);
    }

    fclose(file);
    return year_buckets;
}

void free_crashes_by_year(YDCrashNode **bucket) {
    if (bucket == NULL) return;
    for (int i = 0; i < NUM_YEARS; i++) {
        free_crash_list(bucket[i]);
    }

    free(bucket);
}


// private implementation

YDCrashNode *create_crash_node(CarCrashCSVRow row) {
    YDCrashNode *new = malloc(sizeof(YDCrashNode));
    if (new != NULL) {
        new->collision_id = row.collision_id;
        new->severity = row.severity;
        new->next = NULL;    
    }

    return new;
}


YDCrashNode *merge_sort_split(YDCrashNode *head) {
    YDCrashNode *fast = head;
    YDCrashNode *slow = head;

    // move the fast pointer two steps and slow 
    // pointer only one until fast reaches the end
    while (fast != NULL && fast->next != NULL) {
        fast = fast->next->next;
        if (fast != NULL) {
            slow = slow->next;
        }
    }

    // split the list into two halves
    YDCrashNode *tmp = slow->next;
    slow->next = NULL;
    return tmp;
}

YDCrashNode *merge_sort_merge(YDCrashNode *first, YDCrashNode *second) {
    YDCrashNode dummy = { .next = NULL };
    YDCrashNode *tail = &dummy;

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

YDCrashNode *merge_sort(YDCrashNode *head) {
    if (head == NULL || head->next == NULL)
        return head;

    // split the list into two halves
    YDCrashNode *second = merge_sort_split(head);

    // recursively sort each half
    head = merge_sort(head);
    second = merge_sort(second);

    // merge the two sorted halves
    return merge_sort_merge(head, second);
}

YDCrashNode *insert_crash(YDCrashNode *list, CarCrashCSVRow row) {
    YDCrashNode *new = create_crash_node(row);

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


void free_crash_list(YDCrashNode *list) {
    if (list == NULL) return;
    YDCrashNode *iter = list;

    while (iter != NULL) {
        YDCrashNode *tmp = iter;
        iter = iter->next;
        free(tmp);
    }
}