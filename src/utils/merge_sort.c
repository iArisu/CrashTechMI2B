#include "merge_sort.h"

#include <stddef.h>


/* ========= PRIVATE DEFINITIONS ========= */

static AbstractLinkedList *merge_sort_split(
    AbstractLinkedList *head,
    linked_list_next_fn_t next_fn,
    linked_list_set_next_fn_t set_next_fn
);

static AbstractLinkedList *merge_sort_merge(
    AbstractLinkedList *first,
    AbstractLinkedList *second,
    linked_list_next_fn_t next_fn,
    linked_list_set_next_fn_t set_next_fn,
    linked_list_compare_fn_t compare_fn
);




/* ========= PUBLIC IMPLEMENTATION ========= */

AbstractLinkedList *merge_sort(
    AbstractLinkedList *head,
    const linked_list_next_fn_t next_fn,
    const linked_list_set_next_fn_t set_next_fn,
    const linked_list_compare_fn_t compare_fn
) {
    if (next_fn == NULL) return head;
    if (set_next_fn == NULL) return head;
    if (compare_fn == NULL) return head;

    if (head == NULL) return head;
    if (next_fn(head) == NULL) return head;

    // split the list into two halves
    AbstractLinkedList *second = merge_sort_split(head,
        next_fn,
        set_next_fn
    );

    // recursively sort each half
    head = merge_sort(head,
        next_fn,
        set_next_fn,
        compare_fn
    );

    second = merge_sort(second,
        next_fn,
        set_next_fn,
        compare_fn
    );

    // merge the two sorted halves
    return merge_sort_merge(head, second,
        next_fn,
        set_next_fn,
        compare_fn
    );
}



/* ========= PRIVATE IMPLEMENTATION ========= */

static AbstractLinkedList *merge_sort_split(
    AbstractLinkedList *head,
    const linked_list_next_fn_t next_fn,
    const linked_list_set_next_fn_t set_next_fn
) {
    if (head == NULL) return NULL;
    AbstractLinkedList *fast = head;
    AbstractLinkedList *slow = head;

    // move the fast pointer two steps and slow 
    // pointer only one until fast reaches the end
    while (fast != NULL && next_fn(fast) != NULL) {
        fast = next_fn(next_fn(fast));
        if (fast != NULL) {
            slow = next_fn(slow);
        }
    }

    // split the list into two halves
    AbstractLinkedList *tmp = next_fn(slow);
    set_next_fn(slow, NULL);
    return tmp;
}

static AbstractLinkedList *merge_sort_merge(
    AbstractLinkedList *first,
    AbstractLinkedList *second,
    const linked_list_next_fn_t next_fn,
    const linked_list_set_next_fn_t set_next_fn,
    const linked_list_compare_fn_t compare_fn
) {
    AbstractLinkedList *head = NULL;
    AbstractLinkedList *tail = NULL;

    // if a list is empty, return the other
    if (first == NULL) return second;
    if (second == NULL) return first;

    while (first != NULL && second != NULL) {
        if (compare_fn(first, second) <= 0) {
            // first goes first
            if (head == NULL) {
                head = tail = first;
            } else {
                set_next_fn(tail, first);
                tail = first;
            }
            first = next_fn(first);
        } else {
            // > 0, second goes first
            if (head == NULL) {
                head = tail = second;
            } else {
                set_next_fn(tail, second);
                tail = second;
            }
            second = next_fn(second);
        }
    }

    // attach whichever list still has remaining nodes
    set_next_fn(tail, first != NULL ? first : second);

    return head;
}