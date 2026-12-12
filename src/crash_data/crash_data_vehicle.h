#pragma once

#include <stdint.h>
#include "crash_data_injured.h"
#include "load.h"


/**
 * Linked list of vehicles.
 * 
 * @note Fields sorted by size.
 */
typedef struct VehiclesLinkedNode_s {
    struct VehiclesLinkedNode_s *next;
    
    InjuredLinkedNode *victims;
    char *vehicle_id;
    TravelPurpose purpose;
} VehiclesLinkedNode;

/**
 * Adds a vehicle and returns it.
 * The returned value is both the new list's head and the added vehicle.
 */
VehiclesLinkedNode *add_vehicle(VehiclesLinkedNode *list, const char *vehicle_id, TravelPurpose purpose);

/**
 * Finds a vehicle by its vehicle_id in the linked list.
 * 
 * @returns NULL if not found.
 */
VehiclesLinkedNode *find_vehicle(VehiclesLinkedNode *list, const char *vehicle_id);

void free_crash_vehicle_list(VehiclesLinkedNode *list);