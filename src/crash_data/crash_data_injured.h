#pragma once

#include <stdint.h>
#include "load.h"

/**
 * Linked list of injured persons.
 * 
 * @note Fields sorted by size (and by CSV order).
 */
typedef struct InjuredLinkedNode_s {
    struct InjuredLinkedNode_s *next;

    int16_t age; // < 0 => -1, unknown
    UserType type;
    UserGender gender;
    UserLocation location;
    CrashSeverity severity;
} InjuredLinkedNode;


InjuredLinkedNode *add_injured(
    InjuredLinkedNode *list,
    int16_t age,
    UserType user_type, 
    UserGender gender, 
    UserLocation location,
    CrashSeverity severity
);


void free_injured_list(InjuredLinkedNode *list);