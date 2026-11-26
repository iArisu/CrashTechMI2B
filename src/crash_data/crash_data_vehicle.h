#pragma once

#include <stdint.h>
#include "crash_data_injured.h"


/**
 * Linked list of vehicles.
 */
typedef struct VehiclesLinkedNode_s {
    uint8_t vehicle_id;
    int16_t purpose;
    struct VehiclesLinkedNode_s *next;
    InjuredLinkedNode *victims;
} VehiclesLinkedNode;

/**
 * Adds a vehicle and returns it.
 * The returned value is both the new list's head and the added vehicle.
 */
VehiclesLinkedNode *add_vehicle(VehiclesLinkedNode *list, uint8_t vehicle_id, int16_t purpose);

/**
 * Finds (or adds) a vehicle and returns it.
 */
VehiclesLinkedNode *find_vehicle(VehiclesLinkedNode *list, uint8_t vehicle_id, int16_t purpose);
void free_crash_vehicle_list(VehiclesLinkedNode *list);