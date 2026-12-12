#include "crash_data_avl.h"
#include "crash_data_vehicle.h"
#include "utils/util.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>


uint64_t derive_node_key(int16_t year, uint32_t collision_id) {
    return (((uint64_t)year) << 32) | ((uint64_t)collision_id);
}



CrashDataAVL *avl_load_data(FILE *file, int *failed) {
    if (file == NULL) {
        fprintf(stderr, "avl_load_data: Erreur, file est NULL.\n");
        exit(EXIT_FAILURE);
    }

    CrashDataAVL *avl = NULL;

    if (failed != NULL) {
        *failed = 0;
    }

    CarCrashCSVRow row;
    while (read_crash_row(file, &row, failed)) {
        avl = avl_insert(avl, &row);
    }
    
    if (ferror(file) || !feof(file)) {
        fprintf(stderr, "avl_load_data: Erreur de chargement de l'AVL (FILE* cassé).\n");
        exit(EXIT_FAILURE);
    }

    fclose(file);
    

    if (avl == NULL) {
        fprintf(stderr, "avl_load_data: Erreur, aucun accident chargé depuis le CSV dans l'AVL.\n");
        exit(EXIT_FAILURE);
    }

    return avl;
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
    if (h == NULL) return avl;

    if (avl == NULL) {
        errno = 0;
        CrashDataAVL *new = malloc(sizeof(CrashDataAVL));
        if (!new) {
            // Panic: we just had an allocation failure.
            // Show meaningful error messages and exit.

            fprintf(stderr, "avl_find_or_create_node: erreur d'allocation.\n");

            // malloc supports libc's error code
            if (errno != 0) {
                fprintf(stderr, "Motif libc: %s\n", strerror(errno));
            }
            exit(EXIT_FAILURE);
        }

        new->eq = 0;
        new->key = key & 0x0000FFFFFFFFFFFFULL; // silences -Wconversion, 48 bits only
        new->left = NULL;
        new->right = NULL;
        new->vehicles = NULL;
        *h = 1;

        if (found != NULL) {
            *found = new;
        }
        return new;
    }

    if (key == avl->key) {
        // already exists
        if (found != NULL) {
            *found = avl;
        }
        *h = 0; // cancel equilibrium recomputation
    } else {
        if (key < avl->key) {
            avl->left = avl_find_or_create_node(avl->left, h, key, found);
            avl->eq -= *h;
        } else {
            avl->right = avl_find_or_create_node(avl->right, h, key, found);
            avl->eq += *h;
        }

        if (*h != 0) {
            avl = avl_equilibrate(avl);
            *h = (avl->eq == 0) ? 0 : 1;
        }
    }

    return avl;
}

CrashDataAVL *avl_rotate_left(CrashDataAVL *a) {
    if (a == NULL) return a;
    if (a->right == NULL) return a;

    CrashDataAVL *p = a->right;
    a->right = p->left;
    p->left = a;

    // equilibrium recomputation
    a->eq += (int8_t)(- maxi8(0, p->eq) - 1);
    p->eq += (int8_t)(mini8(0, a->eq) - 1);
    
    return p;
}

CrashDataAVL *avl_rotate_right(CrashDataAVL *a) {
    if (a == NULL) return a;
    if (a->left == NULL) return a;
    
    CrashDataAVL *p = a->left;
    a->left = p->right;
    p->right = a;

    // equilibrium recomputation
    a->eq += (int8_t)(- mini8(0, p->eq) + 1);
    p->eq += (int8_t)(maxi8(0, a->eq) + 1);
    
    return p;
}

CrashDataAVL *avl_double_rotate_right(CrashDataAVL *a) {
if (a == NULL) return a;
    a->left = avl_rotate_left(a->left);
    return avl_rotate_right(a);
}

CrashDataAVL *avl_double_rotate_left(CrashDataAVL *a) {
    if (a == NULL) return a;

    a->right = avl_rotate_right(a->right);
    return avl_rotate_left(a);
}

CrashDataAVL *avl_equilibrate(CrashDataAVL *a) {
    if (a == NULL) return a;

    if (abs(a->eq) <= 1) return a;
    if (a->eq > 1) {
        if (a->right->eq < 0) {
            a = avl_double_rotate_left(a);
        } else {
            a = avl_rotate_left(a);
        }
    } else {
        if (a->left->eq > 0) {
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
        fprintf(stderr, "avl_insert: avl_find_or_create_node à retourné NULL.\n");
        exit(EXIT_FAILURE);
    }

    VehiclesLinkedNode *vehicle = find_vehicle(
        collision->vehicles, 
        row->vehicle_id, 
        row->purpose
    );

    if (vehicle == NULL) {
        vehicle = (collision->vehicles = add_vehicle(
            collision->vehicles, 
            row->vehicle_id, 
            row->purpose
        ));
    }

    int64_t age = (row->year > 0 && row->birth_year > 0) ? 
        (int64_t)row->year - (int64_t)row->birth_year : -1;

    if (age < 0 || age > UINT8_MAX) {
        age = -1; // define overflow
    }

    vehicle->victims = add_injured(
        vehicle->victims,
        (int16_t)age,
        row->user_type,
        row->gender, 
        row->location,
        row->severity
    );

    return avl;
}

bool avl_year_exists(CrashDataAVL *avl, int16_t year) {
    if (avl == NULL) return false;

    int16_t node_year = (int16_t)(avl->key >> 32);
    if (year == node_year) return true;

    if (year > node_year) return avl_year_exists(avl->right, year);
    return avl_year_exists(avl->left, year);
}

void avl_free(CrashDataAVL *avl) {
    if (avl == NULL) return;
    free_crash_vehicle_list(avl->vehicles);
    avl_free(avl->left);
    avl_free(avl->right);
    free(avl);
}