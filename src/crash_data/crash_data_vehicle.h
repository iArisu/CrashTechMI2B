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
    VehicleId vehicle_id;
    TravelPurpose purpose;
} VehiclesLinkedNode;

/**
 * Adds a vehicle and returns it.
 * The returned value is both the new list's head and the added vehicle.
 */
VehiclesLinkedNode *add_vehicle(VehiclesLinkedNode *list, const VehicleId vehicle_id, int8_t purpose);

/**
 * Finds (or adds) a vehicle and returns it.
 */
VehiclesLinkedNode *find_vehicle(VehiclesLinkedNode *list, const VehicleId vehicle_id, int8_t purpose);
void free_crash_vehicle_list(VehiclesLinkedNode *list);