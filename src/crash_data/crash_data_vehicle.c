#include "crash_data_vehicle.h"

#include <stdio.h>
#include <stdlib.h>

VehiclesLinkedNode *add_vehicle(VehiclesLinkedNode *list, uint8_t vehicle_id, int16_t purpose) {
    VehiclesLinkedNode *vehicle_node = malloc(sizeof(VehiclesLinkedNode));
    // panic : alloc failure
    if (vehicle_node == NULL) {
        fprintf(stderr, "ALLOCATION FAIL at : %s:%d\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }

    // insert in linked list
    vehicle_node->next = list;
    vehicle_node->vehicle_id = vehicle_id;
    vehicle_node->purpose = purpose;
    vehicle_node->victims = NULL;

    return vehicle_node;
}

VehiclesLinkedNode *find_vehicle(VehiclesLinkedNode *list, uint8_t vehicle_id, int16_t purpose) {
    VehiclesLinkedNode *iter = list;
    while (iter != NULL) {
        // note: vehicle_id is supposed unique, yet we might aswell still compare purposes
        if (iter->vehicle_id == vehicle_id && iter->purpose == purpose) {
            return iter;
        }
        iter = iter->next;
    }

    // not found
    return NULL;
}

void free_crash_vehicle_list(VehiclesLinkedNode *list) {
    VehiclesLinkedNode *iter = list;
    while (iter != NULL) {
        free_injured_list(iter->victims);
        VehiclesLinkedNode *tmp = iter->next;
        free(iter);
        iter = tmp;
    }
}