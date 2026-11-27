#pragma once

#include <stdint.h>


/**
 * Linked list of injured persons.
 */
typedef struct InjuredLinkedNode_s {
    uint8_t type;
    uint8_t gender;
    uint8_t age;
    uint8_t severity;
    uint8_t location;
    struct InjuredLinkedNode_s *next;
} InjuredLinkedNode;


InjuredLinkedNode *add_injured(
    InjuredLinkedNode *list, 
    uint8_t user_type, 
    uint8_t gender, 
    uint8_t age,
    uint8_t location,
    uint8_t severity
);


void free_injured_list(InjuredLinkedNode *list);