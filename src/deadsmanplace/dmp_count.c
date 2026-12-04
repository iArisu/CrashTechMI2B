#include "dmp_count.h"


void count_deadsplace_recursive(CrashDataAVL *node, bool match_year, int16_t year, size_t *deaths_out, size_t *deaths_deadsplace_out) {
    if (node == NULL) return;
    
    size_t sum_deaths = 0;
    size_t sum_deaths_deadsman = 0;

    if (node != NULL) {
        size_t deaths, deaths_deadsplace;

        int16_t node_year = (int16_t)(node->key >> 32);

        if (!match_year || node_year == year) {
            count_deadsplace(node, &deaths, &deaths_deadsplace);
            sum_deaths += deaths;
            sum_deaths_deadsman += deaths_deadsplace;
        }

        // optimisation done against the priciple of AVL:
        //      [32bits|32bits] = [YEAR|COLLISION ID] 
        //
        // 1. If we are not filtering years, or the seeked year 
        // is strcitly lower or equal to the desired year, only 
        // the left branch should be visited
        //
        // 2. Same principle for right branch.
        // 
        // 3. In the event of equality, still need to traverse both 
        // branches.

        if (node->left && (!match_year || year <= node_year)) {
            count_deadsplace_recursive(
                node->left, 
                match_year, 
                year, 
                &deaths, 
                &deaths_deadsplace
            );
            sum_deaths += deaths;
            sum_deaths_deadsman += deaths_deadsplace;
        }

        if (node->right && (!match_year || year >= node_year)) {
            count_deadsplace_recursive(
                node->right, 
                match_year, 
                year, 
                &deaths, 
                &deaths_deadsplace
            );
            sum_deaths += deaths;
            sum_deaths_deadsman += deaths_deadsplace;
        }   
    }

    if (deaths_out != NULL) *deaths_out = sum_deaths;
    if (deaths_deadsplace_out != NULL) *deaths_deadsplace_out = sum_deaths_deadsman;
}

void count_deadsplace(CrashDataAVL *node, size_t *deaths_out, size_t *deaths_place_du_mort_out) {
    size_t deaths = 0;
    size_t deaths_place_du_mort = 0;

    if (node != NULL) {
        VehiclesLinkedNode *iter_vhc = node->vehicles;
        while (iter_vhc != NULL) {
            InjuredLinkedNode *iter_inj = iter_vhc->victims;
            while (iter_inj != NULL) {
                if (iter_inj->severity == 2) { // 2 is death
                    deaths++;
                    if (iter_inj->location == 2) { // front-row passenger
                        deaths_place_du_mort++;
                    }
                }
                iter_inj = iter_inj->next;
            }
            iter_vhc = iter_vhc->next;
        }
    }

    if (deaths_out != NULL) *deaths_out = deaths;
    if (deaths_place_du_mort_out != NULL) *deaths_place_du_mort_out = deaths_place_du_mort;
}
