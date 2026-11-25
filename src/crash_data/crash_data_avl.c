#include "crash_data_avl.h"
#include "crash_data_vehicle.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>




int8_t max(int8_t a, int8_t b);
int8_t min(int8_t a, int8_t b);




uint64_t derive_node_key(uint32_t year, uint32_t collision_id) {
    return (((uint64_t)year) << 32) | ((uint64_t)collision_id);
}

CrashDataAVL *avl_find(CrashDataAVL *avl, uint64_t key) {
    if (avl == NULL) return NULL;

    CrashDataAVL *iter = avl;
    while (iter != NULL) {
        if (key == iter->key) {
            return iter;
        }

        if (key < iter->key) {
            iter = iter->left;
        } else {
            iter = iter->right;
        }
    }

    return NULL;
}

CrashDataAVL *avl_find_or_create_node(CrashDataAVL *avl, int8_t *h, uint64_t key, CrashDataAVL **found) {
    if (avl == NULL) {
        avl = malloc(sizeof(CrashDataAVL));
        if (!avl) {
            exit(999);
        }

        avl->equilibrium = 0;
        avl->key = key;
        avl->left = NULL;
        avl->right = NULL;
        avl->vehicles = NULL;
        *h = 1;
        *found = avl;
        return avl;
    }

    if (key == avl->key) {
        // already exists
        *found = avl;
        *h = 0; // cancel equilibrium recomputation
    } else {
        if (key < avl->key) {
            avl->left = avl_find_or_create_node(avl->left, h, key, found);
            avl->equilibrium -= *h;
        } else {
            avl->right = avl_find_or_create_node(avl->right, h, key, found);
            avl->equilibrium += *h;
        }

        if (*h != 0) {
            avl = avl_equilibrate(avl);
            *h = (int8_t)abs(avl->equilibrium);
        }
    }

    return avl;
}

CrashDataAVL *avl_rotate_left(CrashDataAVL *a) {
    CrashDataAVL *p = a->right;
    a->right = p->left;
    p->left = a;

    int8_t ea = a->equilibrium;
    int8_t ep = p->equilibrium;

    // equilibrium recomputation
    a->equilibrium += (int8_t)(- max(0, ep) - 1);
    ea = a->equilibrium;
    p->equilibrium += (int8_t)(min(0, ea) - 1);
    
    return p;
}

CrashDataAVL *avl_rotate_right(CrashDataAVL *a) {
    CrashDataAVL *p = a->left;
    a->left = p->right;
    p->right = a;

    int8_t ea = a->equilibrium;
    int8_t ep = p->equilibrium;

    // equilibrium recomputation
    a->equilibrium += (int8_t)(- min(0, ep) + 1);
    ea = a->equilibrium;
    p->equilibrium += (int8_t)(max(0, ea) + 1);
    
    return p;
}

CrashDataAVL *avl_double_rotate_right(CrashDataAVL *a) {
    a->left = avl_rotate_left(a->left);
    return avl_rotate_right(a);
}

CrashDataAVL *avl_double_rotate_left(CrashDataAVL *a) {
    a->right = avl_rotate_right(a->right);
    return avl_rotate_left(a);
}

CrashDataAVL *avl_equilibrate(CrashDataAVL *a) {
    if (abs(a->equilibrium) <= 1) return a;
    if (a->equilibrium > 1) {
        if (a->right->equilibrium < 0) {
            a = avl_double_rotate_left(a);
        } else {
            a = avl_rotate_left(a);
        }
    } else {
        if (a->left->equilibrium > 0) {
            a = avl_double_rotate_right(a);
        } else {
            a = avl_rotate_right(a);
        }
    }

    return a;
}





CrashDataAVL *avl_insert(CrashDataAVL *avl, CarCrashCSVRow *row) {
    if (row == NULL) return avl;

    CrashDataAVL *collision = NULL;
    int8_t tmp = 0;
    avl = avl_find_or_create_node(
        avl, 
        &tmp,
        derive_node_key(row->year, row->collision_id), 
        &collision
    );

    if (collision == NULL) {
        // panic : critical failure
        exit(1002);
    }

    VehiclesLinkedNode *vehicle = find_vehicle(
        collision->vehicles, 
        row->vehicle_id, 
        row->purpose
    );

    if (!vehicle) {
        vehicle = (collision->vehicles = add_vehicle(
            collision->vehicles, 
            row->vehicle_id, 
            row->purpose
        ));
    }

    vehicle->victims = add_injured(
        vehicle->victims,
        row->user_type, 
        row->gender, 
        (uint8_t)(row->year - row->birth_year), 
        row->severity
    );

    return avl;
}

void free_crash_avl(CrashDataAVL *avl) {
    if (avl == NULL) return;
    free_crash_vehicle_list(avl->vehicles);
    free_crash_avl(avl->left);
    free_crash_avl(avl->right);
    free(avl);
}




int8_t max(int8_t a, int8_t b) {
    return a > b ? a : b;
}

int8_t min(int8_t a, int8_t b) {
    return a > b ? b : a;
}
