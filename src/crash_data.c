#include "load.h"
#include "main.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/**
 * Linked list of injured persons.
 */
typedef struct InjuredLinkedNode_s {
    int32_t type;
    int32_t gender;
    int32_t age;
    int32_t severity;
    struct InjuredLinkedNode_s *next;
} InjuredLinkedNode;

/**
 * Linked list of vehicles.
 */
typedef struct VehiclesLinkedNode_s {
    int32_t vehicle_id;
    int32_t purpose;
    struct VehiclesLinkedNode_s *next;
    InjuredLinkedNode *victims;
} VehiclesLinkedNode;


/**
 * AVL
 */
typedef struct CrashDataAVL_s {
    uint64_t key; // (year << 32) | collision_id
    int32_t equilibrium;
    struct CrashDataAVL_s *left, *right;
    VehiclesLinkedNode *vehicles;
} CrashDataAVL;


typedef struct CrashDataMode_s {
    CrashDataAVL *avl;
} CrashDataMode;



static uint64_t derive_node_key(const BulkLoadedCarCrashCSVRow *const _row);
static void insert_record(CrashDataMode *const mode, const BulkLoadedCarCrashCSVRow *const _row);

static void avl_free(CrashDataAVL *avl);
static CrashDataAVL *avl_rotate_left(CrashDataAVL *a);
static CrashDataAVL *avl_rotate_right(CrashDataAVL *a);
static CrashDataAVL *avl_double_rotate_right(CrashDataAVL *a);
static CrashDataAVL *avl_double_rotate_left(CrashDataAVL *a);
static CrashDataAVL *avl_equilibrate(CrashDataAVL *a);
static CrashDataAVL *avl_insert(CrashDataAVL *_tree, uint64_t key, int *h, CrashDataAVL **_target_node);


int main_crashdata(FILE *file) {
    CrashDataMode mode;
    mode.avl = NULL;

    bulk_load_carcrashes_csv(
        file, 
        1, 
        &mode, 
        (blk_carcrashes_csv_callback_fn)&insert_record);

    avl_free(mode.avl);
    return EXIT_SUCCESS;
}


static uint64_t derive_node_key(const BulkLoadedCarCrashCSVRow *const _row) {
    if (_row == NULL) return 0;
    return (((uint64_t)_row->year) << 32) | ((uint64_t)_row->collision_id);
}

static void insert_record(CrashDataMode *const _mode, const BulkLoadedCarCrashCSVRow *const _row) {
    if (_mode == NULL || _row == NULL) return; // impossible

    CrashDataAVL *target_node = NULL;
    uint64_t const row_key = derive_node_key(_row);
    int tmp = 0;
    _mode->avl = avl_insert(_mode->avl, row_key, &tmp, &target_node);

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
            vehicle_node = calloc(1, sizeof(VehiclesLinkedNode));
            // panic : alloc failure
            if (vehicle_node == NULL) exit(1002);

            // insert in linked list
            vehicle_node->next = target_node->vehicles;
            target_node->vehicles = vehicle_node;

            vehicle_node->vehicle_id = _row->vehicle_id;
        }
    }

    {
        InjuredLinkedNode *const injured_node = calloc(1, sizeof(InjuredLinkedNode));
        // panic : alloc failure
        if (injured_node == NULL) exit(1003);

        // insert in linked list
        injured_node->next = vehicle_node->victims;
        vehicle_node->victims = injured_node;

        injured_node->type = _row->user_type;
        injured_node->gender = _row->gender;
        injured_node->age = _row->year - _row->birth_year;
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

    int ea = a->equilibrium, eb = nov->equilibrium;
    a->equilibrium -= 1 + (eb > 0 ? eb : 0);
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
	int ea = a->equilibrium, eb = nov->equilibrium;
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
	if (!a || (a->equilibrium <= 1 && a->equilibrium >= 1)) return a;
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

static CrashDataAVL *avl_insert(CrashDataAVL *_tree, uint64_t key, int *h, CrashDataAVL **_target_node) {
	if (_tree == NULL) {
		*h = 1;
        CrashDataAVL *node = calloc(1, sizeof(CrashDataAVL));
        if (node == NULL) {
            // panic : alloc failure
            exit(1001);
        }

        node->key = key;
        *_target_node = node;
		return node;
	}

	if (key < _tree->key) {
		_tree->left = avl_insert(_tree->left, key, h, _target_node);
		*h = -*h;
	} else if (key > _tree->key) {
		_tree->right = avl_insert(_tree->right, key, h, _target_node);
	} else {
		*h = 0;
        *_target_node = _tree;
	}

	if (*h != 0) {
		_tree->equilibrium += *h;
		_tree = avl_equilibrate(_tree);
		*h = (_tree->equilibrium == 0) ? 0 : 1;
	}

	return _tree;
}