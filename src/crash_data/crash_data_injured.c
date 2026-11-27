#include "crash_data_injured.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

InjuredLinkedNode *add_injured(InjuredLinkedNode *list, uint8_t user_type, uint8_t gender, uint8_t age, uint8_t location, uint8_t severity) {
    InjuredLinkedNode *injured_node = malloc(sizeof(InjuredLinkedNode));
    // panic : alloc failure
    if (injured_node == NULL) {
        fprintf(stderr, "ALLOCATION FAIL at : %s:%d\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }

    // insert in linked list
    injured_node->next = list;

    injured_node->type = user_type;
    injured_node->gender = gender;
    injured_node->age = age;
    injured_node->location = location;
    injured_node->severity = severity;

    return injured_node;
}

void free_injured_list(InjuredLinkedNode *list) {
    InjuredLinkedNode *iter = list;
    while (iter != NULL) {
        InjuredLinkedNode *tmp = iter->next;
        free(iter);
        iter = tmp;
    }
}