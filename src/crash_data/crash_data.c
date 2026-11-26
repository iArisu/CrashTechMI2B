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


const char *gender_to_string(uint8_t gender);
const char *severity_to_string(uint8_t severity);
const char *purpose_to_string(int16_t purpose);

CrashDataAVL *load_data(FILE *file);


int main_crashdata(FILE *file) {
    // Instagram trick: load Ahead of Time
    pthread_t background_load_tid;
    if (pthread_create(&background_load_tid, NULL, (void *(*)(void *))&load_data, file) != 0) {
        perror("Failed to create thread");
        return EXIT_FAILURE;
    }

    Display display = { .is_open = false };
    if (!open_display(&display)) {
        fprintf(stderr, "Failed to open display\n");
        exit(EXIT_FAILURE);
    }

    uint32_t year = ask_uint32(
        &display,
        "CRASH_DATA", 
        "Année de l'accident ?",
        "Année invalide"
    );

    uint32_t collision_id = ask_uint32(
        &display,
        "CRASH_DATA", 
        "Identifiant de la collision ?",
        "Identifiant invalide"
    );

    // block main thread
    CrashDataAVL* avl;
    if (pthread_join(background_load_tid, (void **)&avl) != 0) {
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
        char *buf;
        size_t bufsize;
        FILE *fmtstream = open_memstream(&buf, &bufsize);

        fprintf(fmtstream, "Aucun accident n'a eu lieu en %u, id: %u\n", year, collision_id);
        
        if (fclose(fmtstream) != 0) {
            free(buf);
            return EXIT_FAILURE;
        }

        show(&display, "CRASH_DATA", buf);
        free(buf);
    } else {
        char *buf;
        size_t bufsize;
        FILE *fmtstream = open_memstream(&buf, &bufsize);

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

        if (fclose(fmtstream) != 0) {
            free(buf);
            return EXIT_FAILURE;
        }


        show(&display, "CRASH_DATA", buf);
        free(buf);
    }

    free_crash_avl(avl);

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

CrashDataAVL *load_data(FILE *file) {
    CrashDataAVL *avl = NULL;

    CarCrashCSVRow row;
    while (read_crash_row(file, &row)) {
        avl = avl_insert(avl, &row);
    }

    return avl;
}

