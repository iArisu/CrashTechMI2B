#pragma once

typedef void AbstractLinkedList;

/**
 * Returns node->next.
 */
typedef AbstractLinkedList *(*linked_list_next_fn_t)(AbstractLinkedList *node);

/**
 * Sets node->next to next_value.
 */
typedef void (*linked_list_set_next_fn_t)(AbstractLinkedList *node, AbstractLinkedList *next_value);

/**
 * Return -1 to put left before, 1 to put right before, 0 if they are equal.
 */
typedef int (*linked_list_compare_fn_t)(const AbstractLinkedList *left, const AbstractLinkedList *right);


/**
 * Merge sorts a generic singly-linked list.
 * This sort doesn't enforce struct layout (pointers can be tagged etc.).
 */
AbstractLinkedList *merge_sort(
    AbstractLinkedList *head,
    linked_list_next_fn_t next_fn,
    linked_list_set_next_fn_t set_next_fn,
    linked_list_compare_fn_t compare_fn
);

