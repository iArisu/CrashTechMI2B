#include "load.h"
#include "main.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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



static inline uint64_t derive_node_key(const BulkLoadedCarCrashCSVRow *_row);
static inline uint64_t derive_node_key2(uint32_t _year, uint32_t _collision_id);

static void insert_record(CrashDataMode *mode, const BulkLoadedCarCrashCSVRow *_row);

static void avl_free(CrashDataAVL *avl);
static CrashDataAVL *avl_rotate_left(CrashDataAVL *a);
static CrashDataAVL *avl_rotate_right(CrashDataAVL *a);
static CrashDataAVL *avl_double_rotate_right(CrashDataAVL *a);
static CrashDataAVL *avl_double_rotate_left(CrashDataAVL *a);
static CrashDataAVL *avl_equilibrate(CrashDataAVL *a);

static CrashDataAVL *avl_find(CrashDataAVL *const _tree, uint64_t const key);
static CrashDataAVL *avl_insert_and_find(CrashDataAVL *_tree, uint64_t key, int8_t *h, CrashDataAVL **_target_node);


static inline const char *gender_to_string(uint8_t const _gender) {
    switch (_gender) {
        case 1: return "Homme";
        case 2: return "Femme";
        default: return "Autre";
    }
}

static inline const char *severity_to_string(uint8_t const _severity) {
    switch (_severity) {
        case 1: return "indemne";
        case 2: return "tué";
        case 3: return "blessé grave";
        default: return "blessé léger";
    }
}

int main_crashdata(FILE *file) {
    CrashDataMode mode;
    mode.avl = NULL;

    bulk_load_carcrashes_csv(
        file, 
        1, 
        &mode, 
        (blk_carcrashes_csv_callback_fn)&insert_record);

    const uint32_t year = 2013, collision_id = 5986;
    const uint64_t key = derive_node_key2(year, collision_id);
    CrashDataAVL *node = avl_find(mode.avl, key);
    if (node == NULL) {
        printf("Aucun accident n'a eu lieu en %u, id: %u\n", year, collision_id);
    } else {
        printf("[Accident] Année %u, identifiant: %u\n", year, collision_id);
        printf("Véhicules impliqués:\n");
        VehiclesLinkedNode *iter = node->vehicles;
        while (iter != NULL) {
            printf(" → Véhicule %d\n", iter->vehicle_id);
            {
                InjuredLinkedNode *iter_injured = iter->victims;
                while (iter_injured != NULL) {
                    printf("    ↪ Blessé %d ans (%s), sévérité: %s\n", iter_injured->age, 
                        gender_to_string(iter_injured->gender),
                        severity_to_string(iter_injured->severity)
                    );
                    iter_injured = iter_injured->next;
                }
            }
            iter = iter->next;
        }
    }

    avl_free(mode.avl);
    return EXIT_SUCCESS;
}


static inline uint64_t derive_node_key(const BulkLoadedCarCrashCSVRow *restrict const _row) {
    if (_row == NULL) return 0;
    return derive_node_key2(_row->year, _row->collision_id);
}

static inline uint64_t derive_node_key2(uint32_t const _year, uint32_t const _collision_id) {
    return (((uint64_t)_year) << 32) | ((uint64_t)_collision_id);
}


static void insert_record(CrashDataMode *const _mode, const BulkLoadedCarCrashCSVRow *const _row) {
    if (_mode == NULL || _row == NULL) return; // impossible

    CrashDataAVL *target_node = NULL;
    uint64_t const row_key = derive_node_key(_row);
    int8_t tmp = 0;
    _mode->avl = avl_insert_and_find(_mode->avl, row_key, &tmp, &target_node);

    if (target_node == NULL) {
        // panic : critical failure
        exit(1002);
    }

    /*{
        CrashDataAVL **iter = &(_mode->avl);

        while ((*iter) != NULL) {
            if (row_key == (*iter)->key) {
                target_node = (*iter);
                break;
            }

            if (row_key < (*iter)->key) {
                iter = &((*iter)->left);
            } else {
                iter = &((*iter)->right);
            }
        }
        
        if (target_node == NULL) {
            target_node = (*iter) = calloc(1, sizeof(CrashDataAVL));
            if ((*iter) == NULL) {
                // panic : alloc failure
                exit(1001);
            }

            (*iter)->key = derive_node_key(_row);
        }

        // TODO: equilibrium of the AVL
    }*/

    VehiclesLinkedNode *vehicle_node = NULL;
    {
        VehiclesLinkedNode *iter = target_node->vehicles;
        while (iter != NULL) {
            if (iter->vehicle_id == _row->vehicle_id) {
                vehicle_node = iter;
                break;
            }
            iter = iter->next;
        }

        if (vehicle_node == NULL) {
            vehicle_node = malloc(sizeof(VehiclesLinkedNode));
            // panic : alloc failure
            if (vehicle_node == NULL) exit(1002);

            // insert in linked list
            vehicle_node->next = target_node->vehicles;
            target_node->vehicles = vehicle_node;

            vehicle_node->vehicle_id = _row->vehicle_id;
            vehicle_node->purpose = _row->purpose;
            vehicle_node->victims = NULL;
        }
    }

    {
        InjuredLinkedNode *const injured_node = malloc(sizeof(InjuredLinkedNode));
        // panic : alloc failure
        if (injured_node == NULL) exit(1003);

        // insert in linked list
        injured_node->next = vehicle_node->victims;
        vehicle_node->victims = injured_node;

        injured_node->type = _row->user_type;
        injured_node->gender = _row->gender;
        injured_node->age = (uint8_t)(_row->year - _row->birth_year);
        injured_node->severity = _row->severity;

        // TODO: check uniqueness of the victims?
    }
}



static void avl_free(CrashDataAVL *avl) {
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

static CrashDataAVL *avl_rotate_left(CrashDataAVL *a) {
	if (a == NULL) return NULL;
	if (a->right == NULL) return NULL;
	CrashDataAVL *nov = a->right;
	a->right = nov->left;
	nov->left = a;

    int8_t ea = a->equilibrium, eb = nov->equilibrium;
    a->equilibrium -= (1 + (eb > 0 ? eb : 0));
    nov->equilibrium = ((eb > 0 && ea -1 < eb) ? ea-1 :
        (eb < 0 && ea -1 < 0) ? ea+eb-1 :
        eb) - 1;
	return nov;
}

static CrashDataAVL *avl_rotate_right(CrashDataAVL *a) {
	if (a == NULL) return NULL;
	if (a->left == NULL) return NULL;
	CrashDataAVL *nov = a->left;
	a->left = nov->right;
	nov->right = a;
	int8_t ea = a->equilibrium, eb = nov->equilibrium;
	a->equilibrium -= (eb < 0 ? eb : 0) - 1;
	nov->equilibrium =((eb < 0 && ea+1 > eb) ? ea+1 :
		(eb > 0 && ea > -1) ? ea+eb+1 :
                eb) + 1;
	return nov;
}

static CrashDataAVL *avl_double_rotate_right(CrashDataAVL *a) {
	a->left = avl_rotate_left(a->left);
	return avl_rotate_right(a);
}

static CrashDataAVL *avl_double_rotate_left(CrashDataAVL *a) {
	a->right = avl_rotate_right(a->right);
    return avl_rotate_left(a);
}

static CrashDataAVL *avl_equilibrate(CrashDataAVL *a) {
	if (!a) return a;
    if (-1 <= a->equilibrium && a->equilibrium <= 1) return a;
    
	if (a->equilibrium <= -2) {
		if (a->left->equilibrium <= 0) {
			a = avl_rotate_right(a);
		} else {
			a = avl_double_rotate_right(a);
		}
	} else if (a->equilibrium >= 2) {
		if (a->right->equilibrium >= 0) {
            a = avl_rotate_left(a);
        } else {
            a = avl_double_rotate_left(a);
        }
	}

	return a;
}

static CrashDataAVL *avl_insert_and_find(CrashDataAVL *const _tree, uint64_t const key, int8_t *const h, CrashDataAVL **const _found) {
	if (_tree == NULL)
    {
		*h = 1;
        CrashDataAVL *const node = malloc(sizeof(CrashDataAVL));

        // panic : alloc failure
        if (node == NULL) exit(1001);

        node->key = key;
        node->equilibrium = 0;
        node->left = NULL;
        node->right = NULL;
        node->vehicles = NULL;
        *_found = node;

		return node;
	}

    CrashDataAVL *root = _tree;

    if (key == root->key)
    {
        *_found = root;
        *h = 0;
    }

    if (key < root->key)
    {
		root->left = avl_insert_and_find(root->left, key, h, _found);
		*h = -*h;
	}
    else if (key > root->key)
    {
		root->right = avl_insert_and_find(root->right, key, h, _found);
	}

	if (*h != 0)
    {
		root->equilibrium += *h;
		root = avl_equilibrate(root);
		*h = (root->equilibrium == 0) ? 0 : 1;
	}

	return root;
}

static CrashDataAVL *avl_find(CrashDataAVL *const _tree, uint64_t const key) {
	if (_tree == NULL)
    {
		return NULL;
	}

    if (key == _tree->key)
    {
        return _tree;
    }
    else if (key < _tree->key)
    {
        return avl_find(_tree->left, key);
    }
    else
    {
        return avl_find(_tree->right, key);
    }
}