#include "crash_data_injured.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils/xmalloc.h"



/* ========= PUBLIC IMPLEMENTAITON ========= */

InjuredLinkedNode *add_injured(
    InjuredLinkedNode *list,
    int16_t age,
    UserType user_type, 
    UserGender gender, 
    UserLocation location,
    CrashSeverity severity
) {
    InjuredLinkedNode *node = xmalloc(sizeof(InjuredLinkedNode));

    // insert in linked list
    node->next = list;

    node->age = age;
    node->type = user_type;
    node->gender = gender;
    node->location = location;
    node->severity = severity;

    return node;
}

void free_injured_list(InjuredLinkedNode *list) {
    InjuredLinkedNode *iter = list;
    while (iter != NULL) {
        InjuredLinkedNode *tmp = iter->next;
        free(iter);
        iter = tmp;
    }
}