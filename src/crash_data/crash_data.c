#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <pthread.h>

#include "crash_data_avl.h"
#include "crash_data_injured.h"
#include "crash_data_vehicle.h"

#include "display/display.h"
#include "display/modals/show_message.h"
#include "display/modals/ask_uint32.h"
#include "main.h"


const char *gender_to_string(uint8_t gender);
const char *severity_to_string(uint8_t severity);
const char *purpose_to_string(int16_t purpose);

DisplayResult ask_user_year_and_id(Display *display, uint32_t *year_out, uint32_t *collision_out);


int main_crashdata(FILE *file) {    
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

    CrashDataAVL* avl = NULL;

    while (1) {
        uint32_t year, collision_id;

        DisplayResult result;
        
        result = ask_user_year_and_id(
            &display, 
            &year, 
            &collision_id
        );

        if (result != DISPLAY_OK) {
            if (result == DISPLAY_FAILURE) {
                fprintf(stderr, "Display failure trying to ask user choice for crash_data.\n");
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
                fprintf(stderr, "Failed to load AVL from CSV: Failed to join thread\n");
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

        uint64_t key = derive_node_key(year, collision_id);

        size_t bufsize;
        char *buf = NULL;
        FILE *fmtstream = open_memstream(&buf, &bufsize);
        
        if (avl_year_exists(avl, year)) {
            CrashDataAVL *node = avl_find(avl, key);

            if (node == NULL) {
                fprintf(fmtstream, "Aucun accident n'a eu lieu en %u, id: %u\n", year, collision_id);
            } else {
                fprintf(fmtstream, "Année %u, identifiant: %u\n\n", year, collision_id);
                fprintf(fmtstream, ".. Véhicules impliqués ..\n");

                VehiclesLinkedNode *iter = node->vehicles;
                while (iter != NULL) {
                    fprintf(fmtstream, "\n → Véhicule %d, but : %s ←\n", 
                        iter->vehicle_id, purpose_to_string(iter->purpose));
                    
                    InjuredLinkedNode *iter_injured = iter->victims;
                    while (iter_injured != NULL) {
                        fprintf(fmtstream, "    ↪ Blessé %d ans (%s), sévérité: %s ↩\n", iter_injured->age, 
                            gender_to_string(iter_injured->gender),
                            severity_to_string(iter_injured->severity)
                        );
                        iter_injured = iter_injured->next;
                    }

                    iter = iter->next;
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
            &MODAL("CRASH_DATA", "Retour", "Quitter"), 
            buf
        );

        free(buf);

        if (result == DISPLAY_EXIT) {
            break;
        }

        if (result == DISPLAY_FAILURE) {
            fprintf(stderr, "Display failure trying to show user the output of crash_data.\n");
            close_display(&display);
            return EXIT_FAILURE;
        }
    }

    if (avl != NULL) {
        free_crash_avl(avl);
    }

    close_display(&display);
    return EXIT_SUCCESS;
}


const char *gender_to_string(uint8_t gender) {
    switch (gender) {
        case 1: return "Homme";
        case 2: return "Femme";
        default: return "Autre";
    }
}

const char *severity_to_string(uint8_t severity) {
    switch (severity) {
        case 1: return "indemne";
        case 2: return "tué";
        case 3: return "blessé grave";
        default: return "blessé léger";
    }
}

const char *purpose_to_string(int16_t purpose) {
    switch (purpose) {
        case -1:
        case 0: return "Non renseigné";

        case 1: return "Domicile – travail";
        case 2: return "Domicile – ecole";
        case 3: return "Courses";
        case 4: return "Déplacement professionnel";
        case 5: return "Loisirs";
        case 6: 
        default: return "Autres";
    }
}

DisplayResult ask_user_year_and_id(Display *display, uint32_t *year_out, uint32_t *collision_out) {
    if (display == NULL || year_out == NULL || collision_out == NULL) return DISPLAY_FAILURE;

    DisplayResult result;


    result = ask_uint32(
        display,
        &MODAL("CRASH_DATA", "Suivant", "Quitter"),
        "Année de l'accident ?",
        "Année invalide",
        year_out
    );

    if (result != DISPLAY_OK) {
        return result;
    }

    result = ask_uint32(
        display,
        &MODAL("CRASH_DATA", "Suivant", "Quitter"),
        "Identifiant de la collision ?",
        "Identifiant invalide",
        collision_out
    );


    // can be merged with a single return
    if (result != DISPLAY_OK) {
        return result;
    }

    return DISPLAY_OK;
}