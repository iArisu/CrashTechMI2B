#pragma once

#include <stdint.h>
#include <stdbool.h>

#include "crash_data_vehicle.h"
#include "load.h"


/**
 * AVL
 */
typedef struct CrashDataAVL_s {
    uint64_t key; // (year << 32) | collision_id
    int8_t eq;
    struct CrashDataAVL_s *left, *right;
    VehiclesLinkedNode *vehicles;
} CrashDataAVL;


uint64_t derive_node_key(uint32_t year, uint32_t collision_id);


CrashDataAVL *avl_load_data(FILE *file);

CrashDataAVL *avl_find(CrashDataAVL *avl, uint64_t key);
CrashDataAVL *avl_find_or_create_node(CrashDataAVL *avl, int8_t *h, uint64_t key, CrashDataAVL **found);

CrashDataAVL *avl_insert(CrashDataAVL *avl, CarCrashCSVRow *row);
CrashDataAVL *avl_rotate_left(CrashDataAVL *a);
CrashDataAVL *avl_rotate_right(CrashDataAVL *a);
CrashDataAVL *avl_double_rotate_right(CrashDataAVL *a);
CrashDataAVL *avl_double_rotate_left(CrashDataAVL *a);
CrashDataAVL *avl_equilibrate(CrashDataAVL *a);

CrashDataAVL *avl_insert(CrashDataAVL *avl, CarCrashCSVRow *row);

bool avl_year_exists(CrashDataAVL *avl, uint32_t year);

void free_crash_avl(CrashDataAVL *avl);