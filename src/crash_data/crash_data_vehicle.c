#include "crash_data_vehicle.h"
#include "load.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

VehiclesLinkedNode *add_vehicle(VehiclesLinkedNode *list, VehicleId vehicle_id, int8_t purpose) {
    if (vehicle_id == NULL) {
        fprintf(stderr, "add_vehicle: vehicle_id est NULL.\n");
        exit(EXIT_FAILURE);
    }

    VehiclesLinkedNode *vehicle_node = malloc(sizeof(VehiclesLinkedNode));
    // panic : alloc failure
    if (vehicle_node == NULL) {
        fprintf(stderr, "add_vehicle: erreur d'allocation.\n");
        exit(EXIT_FAILURE);
    }

    // insert in linked list
    vehicle_node->next = list;
    memcpy(vehicle_node->vehicle_id, vehicle_id, sizeof(VehicleId));
    vehicle_node->purpose = purpose;
    vehicle_node->victims = NULL;

    return vehicle_node;
}

VehiclesLinkedNode *find_vehicle(VehiclesLinkedNode *list, VehicleId vehicle_id, int8_t purpose) {
    VehiclesLinkedNode *iter = list;
    while (iter != NULL) {
        // note: vehicle_id is supposed unique, yet we might aswell still compare purposes
        if (strcmp(iter->vehicle_id, vehicle_id) == 0 && iter->purpose == purpose) {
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