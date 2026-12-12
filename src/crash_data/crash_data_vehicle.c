#include "crash_data_vehicle.h"
#include "load.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>



/* ========= PUBLIC IMPLEMENTAITON ========= */


VehiclesLinkedNode *add_vehicle(VehiclesLinkedNode *list, const char *vehicle_id, TravelPurpose purpose) {
    if (vehicle_id == NULL) {
        fprintf(stderr, "add_vehicle: vehicle_id est NULL.\n");
        exit(EXIT_FAILURE);
    }

    VehiclesLinkedNode *vehicle = malloc(sizeof(VehiclesLinkedNode));
    if (vehicle == NULL) {
        fprintf(stderr, "add_vehicle: erreur d'allocation.\n");
        exit(EXIT_FAILURE);
    }

    // insert in linked list
    vehicle->next = list;
    vehicle->vehicle_id = strdup(vehicle_id);
    
    if (vehicle->vehicle_id == NULL) {
        fprintf(stderr, "add_vehicle: erreur d'allocation pour vehicle_id.\n");
        exit(EXIT_FAILURE);
    }

    vehicle->purpose = purpose;
    vehicle->victims = NULL;

    return vehicle;
}

VehiclesLinkedNode *find_vehicle(VehiclesLinkedNode *list, const char *vehicle_id) {
    VehiclesLinkedNode *iter = list;
    while (iter != NULL) {
        if (strcmp(iter->vehicle_id, vehicle_id) == 0) {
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
        free(iter->vehicle_id);
        
        VehiclesLinkedNode *tmp = iter->next;
        free(iter);
        iter = tmp;
    }
}