#include "crash_data/crash_data_avl.h"
#include "crash_data/crash_data_injured.h"
#include "crash_data/crash_data_vehicle.h"
#include "display/display.h"
#include "display/modals/show_message.h"
#include "display/modals/ask_choice.h"
#include "display/modals/ask_uint32.h"
#include "main.h"
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>


#define MODE_GLOBAL 0
#define MODE_YEAR 1

DisplayResult ask_user_mode_and_year(Display *display, int8_t *mode_out, uint32_t *year_out);

void count_deadsplace_recursive(CrashDataAVL *node, bool match_year, uint32_t year, size_t *deaths_out, size_t *deaths_deadsplace_out);
void count_deadsplace(CrashDataAVL *node, size_t *deaths_out, size_t *deaths_deadsplace_out);

int main_placedumort(FILE *file) {
    // Instagram trick: load Ahead of Time
    pthread_t background_load_tid;
    if (pthread_create(&background_load_tid, NULL, (void *(*)(void *))&avl_load_data, file) != 0) {
        perror("Failed to create thread");
        return EXIT_FAILURE;
    }

    Display display = { .is_open = false };
    if (!open_display(&display)) {
        fprintf(stderr, "Failed to open display\n");
        exit(EXIT_FAILURE);
    }

    CrashDataAVL *avl = NULL;

    // 0: global, 1: per year
    int8_t mode = MODE_GLOBAL; // default
    uint32_t year;

    while (1) {
        DisplayResult result;
        
        result = ask_user_mode_and_year(
            &display, 
            &mode, 
            &year
        );

        if (result != DISPLAY_OK) {
            if (result == DISPLAY_FAILURE) {
                fprintf(stderr, "Display failure trying to ask user choice for place_du_mort.\n");
                return EXIT_FAILURE;
            }

            if (result == DISPLAY_EXIT) {
                break;
            }
        }

        if (avl == NULL) {
            // block main thread to load AVL
            if (pthread_join(background_load_tid, (void **)&avl) != 0) {
                perror("Failed to join thread");
                return EXIT_FAILURE;
            }

            if (avl == NULL) {
                fprintf(stderr, "Failed to load AVL from CSV\n");
                return EXIT_FAILURE;
            }
            
            if (ferror(file) || !feof(file)) {
                fprintf(stderr, "Failed to load AVL from CSV (FILE *broken)\n");
                return EXIT_FAILURE;
            }

            fclose(file);
        }

        size_t deaths, deaths_deadsplace;

        size_t bufsize;
        char *buf = NULL;
        FILE *fmtstream = open_memstream(&buf, &bufsize);

        if (mode == MODE_GLOBAL || avl_year_exists(avl, year)) {
            if (mode == MODE_GLOBAL) {
                count_deadsplace_recursive(avl, false, 0, &deaths, &deaths_deadsplace);
                if (deaths == 0) {
                    fprintf(fmtstream, "Aucun tué à la place du mort.\n");
                } else {
                    fprintf(fmtstream, "La moyenne des tués à la place du mort est: %.2f%%\n",
                        (double)((long double)deaths_deadsplace / (long double)deaths) * 100);
                }
            } else {
                count_deadsplace_recursive(avl, true, year, &deaths, &deaths_deadsplace);
                if (deaths == 0) {
                    fprintf(fmtstream, "Aucun tué en %u à la place du mort.\n", year);
                } else {
                    fprintf(fmtstream, "La moyenne des tués à la place du mort en %u est: %.2f%%\n",
                        year,
                        (double)((long double)deaths_deadsplace / (long double)deaths) * 100);
                }
            }
        } else {
            fprintf(fmtstream, "L'année %u n'existe pas.\n", year);
        }

        if (fclose(fmtstream) != 0) {
            free(buf);
            close_display(&display);
            return EXIT_FAILURE;
        }

        result = show_message(
            &display, 
            &MODAL("PLACE_DU_MORT", "Retour", "Quitter"), 
            buf
        );

        free(buf);

        if (result == DISPLAY_EXIT) {
            break;
        }

        if (result == DISPLAY_FAILURE) {
            fprintf(stderr, "Display failure trying to show user the output of place_du_mort.\n");
            close_display(&display);
            return EXIT_FAILURE;
        }
    }

    if (avl == NULL) {
        free_crash_avl(avl);
    }

    close_display(&display);
    return EXIT_SUCCESS;
}

void count_deadsplace_recursive(CrashDataAVL *node, bool match_year, uint32_t year, size_t *deaths_out, size_t *deaths_deadsplace_out) {
    if (node == NULL) return;
    
    size_t sum_deaths = 0;
    size_t sum_deaths_deadsman = 0;

    if (node != NULL) {
        size_t deaths, deaths_deadsplace;

        uint32_t node_year = (uint32_t)(node->key >> 32);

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


DisplayResult ask_user_mode_and_year(
    Display *display, 
    int8_t *mode_out, 
    uint32_t *year_out
) {
    if (display == NULL || mode_out == NULL || year_out == NULL) return DISPLAY_FAILURE;

    DisplayResult result;

    size_t choix;
    result = ask_choice(
        display,
        &MODAL("PLACE_DU_MORT", "Suivant", "Quitter"),
        "Type de pourcentage ?",
        (const char *const *)(char *[]) {
            "      Global     ",
            " Choisir l'année "
        },
        2,
        NULL,
        (size_t)*mode_out,
        &choix
    );

    if (result != DISPLAY_OK) {
        return result;
    }

    *mode_out = (int8_t) choix;

    if (choix == 0) { // global
        return DISPLAY_OK;
    }

    result = ask_uint32(
        display,
        &MODAL("PLACE_DU_MORT", "Suivant", "Quitter"),
        "Année à étudier ?",
        "Année invalide",
        year_out
    );

    // can be merged with a single return
    if (result != DISPLAY_OK) {
        return result;
    }

    return DISPLAY_OK;
}