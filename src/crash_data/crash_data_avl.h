#pragma once

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "crash_data_vehicle.h"
#include "load.h"


/**
 * Represent's a CrashData's AVL node.
 * 
 * @note Field sorted by size.
 */
typedef struct CrashDataAVL_s {
    struct CrashDataAVL_s *left, *right;
    VehiclesLinkedNode *vehicles;

    // ========== DATA ==========
    /*  Original data layout:
            uint64_t key;
            int8_t eq;

        year is actually 16 bits, and collision_id 32 bits. Thus key is actually 
        only 48 bits, this actually loses 8 bytes.
        
        To save them up, we transform eq from int8_t to int64_t resized to 8 bits.

        We also integrate padding (to align) directly into the key field.
        Thus, key becomes 48 + 8 (pad) = 56.
    */
    
    int64_t eq: 8;
    uint64_t key : 56; // (year << 32) | collision_id
} CrashDataAVL;


uint64_t derive_node_key(int16_t year, uint32_t collision_id);

/**
 * Loads the AVL tree from a CSV file.
 * 
 * @param file The CSV file to load from.
 * @param failed The pointer to the number of failed rows (can be NULL, else must be 0 initially).
 * 
 * @warning This function will never return NULL, instead the program 
 * will be terminated.
 */
CrashDataAVL *avl_load_data(FILE *file, int *failed);

/**
 * Frees the AVL tree and all its associated data.
 */
void avl_free(CrashDataAVL *avl);


/**
 * Finds a node in the AVL tree by its key.
 */
CrashDataAVL *avl_find(CrashDataAVL *avl, uint64_t key);

/**
 * Checks if a year exists in the AVL tree.
 */
bool avl_year_exists(CrashDataAVL *avl, int16_t year);

