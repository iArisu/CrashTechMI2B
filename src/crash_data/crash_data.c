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
#include "load.h"
#include "main.h"


const char *gender_to_string(uint8_t _gender);
const char *severity_to_string(uint8_t _severity);

CrashDataAVL *load_data(FILE *file);


int main_crashdata(FILE *file) {
    pthread_t thread_id;

    if (pthread_create(&thread_id, NULL, (void *(*)(void *))&load_data, file) != 0) {
        perror("Failed to create thread");
        return EXIT_FAILURE;
    }

    uint32_t year = ask_uint32(
        "CRASH_DATA", 
        "Année de l'accident ?",
        "Année invalide"
    );

    uint32_t collision_id = ask_uint32(
        "CRASH_DATA", 
        "Identifiant de la collision ?",
        "Identifiant invalide"
    );

    // block main thread
    CrashDataAVL* avl;
    if (pthread_join(thread_id, (void **)&avl) != 0) {
        perror("Failed to join thread");
        return EXIT_FAILURE;
    }

    if (avl == NULL) {
        return EXIT_FAILURE;
    }
    
    if (ferror(file) || !feof(file)) {
        return EXIT_FAILURE;
    }

    fclose(file);

    uint64_t key = derive_node_key(year, collision_id);
    CrashDataAVL *node = avl_find(avl, key);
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

        snprintf(lines[0], sizeof(lines[0]), "[Accident] Année %u, identifiant: %u", year, collision_id);
        snprintf(lines[1], sizeof(lines[0]), "Véhicules impliqués:");

        size_t idx = 2;
        iter = node->vehicles;
        while (iter != NULL) {
            snprintf(lines[idx++], sizeof(lines[0]), " → Véhicule %d\n", iter->vehicle_id);
            
            InjuredLinkedNode *iter_injured = iter->victims;
            while (iter_injured != NULL) {
                snprintf(lines[idx++], sizeof(lines[0]), "    ↪ Blessé %d ans (%s), sévérité: %s\n", iter_injured->age, 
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

    free_crash_avl(avl);
    return EXIT_SUCCESS;
}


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

CrashDataAVL *load_data(FILE *file) {
    CrashDataAVL *avl = NULL;

    CarCrashCSVRow row;
    while (read_crash_row(file, &row)) {
        avl = avl_insert(avl, &row);
    }

    return avl;
}
