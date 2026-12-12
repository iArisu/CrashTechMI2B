#include "crash_data_vehicle.h"
#include "load.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

VehiclesLinkedNode *add_vehicle(VehiclesLinkedNode *list, const VehicleId vehicle_id, int8_t purpose) {
    if (vehicle_id == NULL) {
        fprintf(stderr, "add_vehicle: vehicle_id est NULL.\n");
        exit(EXIT_FAILURE);
    }

    errno = 0;
    VehiclesLinkedNode *vehicle = malloc(sizeof(VehiclesLinkedNode));
    if (vehicle == NULL) {
        // Panic: we just had an allocation failure.
        // Show meaningful error messages and exit.

        fprintf(stderr, "add_vehicle: erreur d'allocation.\n");

        // malloc supports libc's error code
        if (errno != 0) {
            fprintf(stderr, "Motif libc: %s\n", strerror(errno));
        }
        exit(EXIT_FAILURE);
    }

    // insert in linked list
    vehicle->next = list;
    memcpy(vehicle->vehicle_id, vehicle_id, sizeof(VehicleId));
    vehicle->purpose = purpose;
    vehicle->victims = NULL;

    return vehicle;
}

VehiclesLinkedNode *find_vehicle(VehiclesLinkedNode *list, const VehicleId vehicle_id, int8_t purpose) {
    VehiclesLinkedNode *iter = list;
    while (iter != NULL) {
        // Note: vehicle_id is supposed to be unique, yet we might aswell still compare purposes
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