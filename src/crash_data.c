#include "display.h"
#include "load.h"
#include "main.h"
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>
#include <string.h>

/**
 * Linked list of injured persons.
 */
typedef struct InjuredLinkedNode_s {
    uint8_t type;
    uint8_t gender;
    uint8_t age;
    uint8_t severity;
    struct InjuredLinkedNode_s *next;
} InjuredLinkedNode;

/**
 * Linked list of vehicles.
 */
typedef struct VehiclesLinkedNode_s {
    uint8_t vehicle_id;
    uint8_t purpose;
    struct VehiclesLinkedNode_s *next;
    InjuredLinkedNode *victims;
} VehiclesLinkedNode;


/**
 * AVL
 */
typedef struct CrashDataAVL_s {
    uint64_t key; // (year << 32) | collision_id
    int8_t equilibrium;
    struct CrashDataAVL_s *left, *right;
    VehiclesLinkedNode *vehicles;
} CrashDataAVL;


typedef struct CrashDataMode_s {
    CrashDataAVL *avl;
} CrashDataMode;



uint64_t derive_node_key(CarCrashCSVRow *row);
uint64_t derive_node_key2(uint32_t year, uint32_t collision_id);

void insert_record(CrashDataMode *mode, CarCrashCSVRow *row);

void avl_free(CrashDataAVL *a);
CrashDataAVL *avl_rotate_left(CrashDataAVL *a);
CrashDataAVL *avl_rotate_right(CrashDataAVL *a);
CrashDataAVL *avl_double_rotate_right(CrashDataAVL *a);
CrashDataAVL *avl_double_rotate_left(CrashDataAVL *a);
CrashDataAVL *avl_equilibrate(CrashDataAVL *a);

CrashDataAVL *avl_find(CrashDataAVL *avl, uint64_t key);
CrashDataAVL *avl_insert_and_find(CrashDataAVL *avl, uint64_t key, int8_t *h, CrashDataAVL **out_target_node);
VehiclesLinkedNode *find_or_add_vehicle(CrashDataAVL *collision, uint8_t vehicle_id, uint8_t purpose);
void add_injured_to_vehicle(VehiclesLinkedNode *vehicle, uint8_t user_type, uint8_t gender, uint8_t age, uint8_t severity);

const char *gender_to_string(uint8_t _gender);
const char *severity_to_string(uint8_t _severity);


const char *gender_to_string(uint8_t _gender) {
    switch (_gender) {
        case 1: return "Homme";
        case 2: return "Femme";
        default: return "Autre";
    }
}

const char *severity_to_string(uint8_t _severity) {
    switch (_severity) {
        case 1: return "indemne";
        case 2: return "tué";
        case 3: return "blessé grave";
        default: return "blessé léger";
    }
}

bool parse_uint32(char *str, uint32_t *out) {
    if (str == NULL || *str == '\0') {
        return false;
    }

    size_t len = strlen(str);

    // refuse leading witespace and '-'
    if (((unsigned char )(*str - '0')) > 9) {
        return false;
    }

    char *endptr;
    errno = 0;

    // at least 64bits, uniform across arches / platforms
    unsigned long long val = strtoull(str, &endptr, 10);

    // check if the whole string is valid
    if ((uintptr_t)endptr != (uintptr_t)str + (uintptr_t)len) {
        return false;
    }

    // check for overflow beyond UINT32_MAX
    if ((errno == ERANGE && val == ULLONG_MAX) || val > UINT32_MAX) {
        return false;
    }

    // accept as valid
    if (out != NULL) {
        *out = (uint32_t)val;
    }
    return true;
}

int main_crashdata(FILE *file) {
    CrashDataMode mode;
    mode.avl = NULL;

    CarCrashCSVRow row;
    while (read_crash_row(file, &row)) {
        insert_record(&mode, &row);
    }
    
    if (!feof(file)) {
        return EXIT_FAILURE;
    }

    fclose(file);


    uint32_t year, collision_id;


    char *result;
    const char *error = NULL;
    while (1) {
        result = ask_id("CRASH_DATA", "Année de l'accident ?", error, 100);
        if (result == NULL) {
            return EXIT_FAILURE;
        }

        if (!parse_uint32(result, &year)) {
            free(result);
            error = "Année invalide";
        } else {
            free(result);
            break;
        }
    }

    error = NULL;
    while (1) {
        result = ask_id("CRASH_DATA", "Identifiant de la collision ?", error, 100);
        if (result == NULL) {
            return EXIT_FAILURE;
        }

        if (!parse_uint32(result, &collision_id)) {
            free(result);
            error = "Identifiant invalide";
        } else {
            free(result);
            break;
        }
    }

    uint64_t key = derive_node_key2(year, collision_id);
    CrashDataAVL *node = avl_find(mode.avl, key);
    if (node == NULL) {
        char *lines[] = {
            (char[512]){0}
        };
        sprintf(lines[0], "Aucun accident n'a eu lieu en %u, id: %u", year, collision_id);

        display("CRASH_DATA", lines, 1);
    } else {
        size_t nb_ligne = 2;
        VehiclesLinkedNode *iter = node->vehicles;
        while (iter != NULL) {
            InjuredLinkedNode *iter_injured = iter->victims;
            nb_ligne++;
            while (iter_injured != NULL) {
                nb_ligne++;
                iter_injured = iter_injured->next;
            }
            iter = iter->next;
        }

        char (*lines)[1024] = malloc(sizeof(*lines) * nb_ligne);
        char **ptrs = malloc(sizeof(char *) * nb_ligne);
        if (lines == NULL) {
            return EXIT_FAILURE;
        }
        if (ptrs == NULL) {
            return EXIT_FAILURE;
        }

        for (size_t i = 0; i < nb_ligne; i++) {
            ptrs[i] = (lines[i]);
        }

        sprintf(lines[0], "[Accident] Année %u, identifiant: %u", year, collision_id);
        sprintf(lines[1], "Véhicules impliqués:");

        size_t idx = 2;
        iter = node->vehicles;
        while (iter != NULL) {
            sprintf(lines[idx++], " → Véhicule %d\n", iter->vehicle_id);
            
            InjuredLinkedNode *iter_injured = iter->victims;
            while (iter_injured != NULL) {
                sprintf(lines[idx++], "    ↪ Blessé %d ans (%s), sévérité: %s\n", iter_injured->age, 
                    gender_to_string(iter_injured->gender),
                    severity_to_string(iter_injured->severity)
                );
                iter_injured = iter_injured->next;
            }

            iter = iter->next;
        }


        display("CRASH_DATA", ptrs, nb_ligne);
        free(lines);
        free(ptrs); 
    }

    avl_free(mode.avl);
    return EXIT_SUCCESS;
}


uint64_t derive_node_key(CarCrashCSVRow *row) {
    if (row == NULL) return 0;
    return derive_node_key2(row->year, row->collision_id);
}

uint64_t derive_node_key2(uint32_t year, uint32_t collision_id) {
    return (((uint64_t)year) << 32) | ((uint64_t)collision_id);
}


VehiclesLinkedNode *find_or_add_vehicle(CrashDataAVL *collision, uint8_t vehicle_id, uint8_t purpose) {
    VehiclesLinkedNode *iter = collision->vehicles;
    while (iter != NULL) {
        if (iter->vehicle_id == vehicle_id) {
            return iter;
        }
        iter = iter->next;
    }

    // not found, create it

    VehiclesLinkedNode *vehicle_node = malloc(sizeof(VehiclesLinkedNode));
    // panic : alloc failure
    if (vehicle_node == NULL) exit(1002);

    // insert in linked list
    vehicle_node->next = collision->vehicles;
    collision->vehicles = vehicle_node;

    vehicle_node->vehicle_id = vehicle_id;
    vehicle_node->purpose = purpose;
    vehicle_node->victims = NULL;
    return vehicle_node;
}

void add_injured_to_vehicle(VehiclesLinkedNode *vehicle, uint8_t user_type, uint8_t gender, uint8_t age, uint8_t severity) {
    InjuredLinkedNode *injured_node = malloc(sizeof(InjuredLinkedNode));
    // panic : alloc failure
    if (injured_node == NULL) exit(1003);

    // insert in linked list
    injured_node->next = vehicle->victims;
    vehicle->victims = injured_node;

    injured_node->type = user_type;
    injured_node->gender = gender;
    injured_node->age = age;
    injured_node->severity = severity;

    // TODO: check uniqueness of the victims?
}

void insert_record(CrashDataMode *mode, CarCrashCSVRow *row) {
    if (mode == NULL || row == NULL) return; // impossible

    CrashDataAVL *collision = NULL;
    int8_t tmp = 0;
    mode->avl = avl_insert_and_find(
        mode->avl, 
        derive_node_key(row), 
        &tmp, 
        &collision
    );

    if (collision == NULL) {
        // panic : critical failure
        exit(1002);
    }

    VehiclesLinkedNode *vehicle = find_or_add_vehicle(collision, row->vehicle_id, row->purpose);
    add_injured_to_vehicle(
        vehicle, 
        row->user_type, 
        row->gender, 
        (uint8_t)(row->year - row->birth_year), 
        row->severity
    );

}



void avl_free(CrashDataAVL *avl) {
    if (avl == NULL) return;
    {
        VehiclesLinkedNode *iter = avl->vehicles;
        while (iter != NULL) {
            InjuredLinkedNode *injured = iter->victims;
            while (injured != NULL) {
                InjuredLinkedNode *tmp = injured->next;
                free(injured);
                injured = tmp;
            }

            VehiclesLinkedNode *tmp = iter->next;
            free(iter);
            iter = tmp;
        }
    }
    avl_free(avl->left);
    avl_free(avl->right);
    free(avl);
}

CrashDataAVL *avl_rotate_left(CrashDataAVL *avl) {
	if (avl == NULL) return NULL;
	if (avl->right == NULL) return NULL;
	CrashDataAVL *nov = avl->right;
	avl->right = nov->left;
	nov->left = avl;

    int8_t ea = avl->equilibrium, eb = nov->equilibrium;
    avl->equilibrium -= (1 + (eb > 0 ? eb : 0));
    nov->equilibrium = ((eb > 0 && ea -1 < eb) ? ea-1 :
        (eb < 0 && ea -1 < 0) ? ea+eb-1 :
        eb) - 1;
	return nov;
}

CrashDataAVL *avl_rotate_right(CrashDataAVL *avl) {
	if (avl == NULL) return NULL;
	if (avl->left == NULL) return NULL;
	CrashDataAVL *nov = avl->left;
	avl->left = nov->right;
	nov->right = avl;
	int8_t ea = avl->equilibrium, eb = nov->equilibrium;
	avl->equilibrium -= (eb < 0 ? eb : 0) - 1;
	nov->equilibrium =((eb < 0 && ea+1 > eb) ? ea+1 :
		(eb > 0 && ea > -1) ? ea+eb+1 :
                eb) + 1;
	return nov;
}

CrashDataAVL *avl_double_rotate_right(CrashDataAVL *avl) {
	avl->left = avl_rotate_left(avl->left);
	return avl_rotate_right(avl);
}

CrashDataAVL *avl_double_rotate_left(CrashDataAVL *avl) {
	avl->right = avl_rotate_right(avl->right);
    return avl_rotate_left(avl);
}

CrashDataAVL *avl_equilibrate(CrashDataAVL *avl) {
	if (!avl) return avl;
    if (-1 <= avl->equilibrium && avl->equilibrium <= 1) return avl;
    
	if (avl->equilibrium <= -2) {
		if (avl->left->equilibrium <= 0) {
			avl = avl_rotate_right(avl);
		} else {
			avl = avl_double_rotate_right(avl);
		}
	} else if (avl->equilibrium >= 2) {
		if (avl->right->equilibrium >= 0) {
            avl = avl_rotate_left(avl);
        } else {
            avl = avl_double_rotate_left(avl);
        }
	}

	return avl;
}

CrashDataAVL *avl_insert_and_find(CrashDataAVL *avl, uint64_t key, int8_t *h, CrashDataAVL **out_found) {
	if (avl == NULL)
    {
		*h = 1;
        CrashDataAVL *node = malloc(sizeof(CrashDataAVL));

        // panic : alloc failure
        if (node == NULL) exit(1001);

        node->key = key;
        node->equilibrium = 0;
        node->left = NULL;
        node->right = NULL;
        node->vehicles = NULL;
        *out_found = node;

		return node;
	}

    CrashDataAVL *root = avl;

    if (key == root->key) {
        *out_found = root;
        *h = 0;
    }

    if (key < root->key) {
		root->left = avl_insert_and_find(root->left, key, h, out_found);
		*h = -*h;
	} else if (key > root->key) {
		root->right = avl_insert_and_find(root->right, key, h, out_found);
	}

	if (*h != 0) {
		root->equilibrium += *h;
		root = avl_equilibrate(root);
		*h = (root->equilibrium == 0) ? 0 : 1;
	}

	return root;
}

CrashDataAVL *avl_find(CrashDataAVL *avl, uint64_t key) {
	if (avl == NULL) {
		return NULL;
	}

    if (key < avl->key) {
        return avl_find(avl->left, key);
    } else if (key > avl->key) {
        return avl_find(avl->right, key);
    }

    return avl;
}