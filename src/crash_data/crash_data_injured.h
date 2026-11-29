#pragma once

#include <stdint.h>


/**
 * Linked list of injured persons.
 */
typedef struct InjuredLinkedNode_s {
    struct InjuredLinkedNode_s *next;
    
    int8_t type;
    int8_t gender;
    int16_t age; // < 0 => -1, unknown
    int8_t severity;
    int8_t location;
} InjuredLinkedNode;


InjuredLinkedNode *add_injured(
    InjuredLinkedNode *list, 
    int8_t user_type, 
    int8_t gender, 
    int16_t age,
    int8_t location,
    int8_t severity
);


void free_injured_list(InjuredLinkedNode *list);