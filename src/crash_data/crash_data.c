#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "crash_data_avl.h"
#include "crash_data_injured.h"
#include "crash_data_vehicle.h"

#include "display/display.h"
#include "display/modals/show_message.h"
#include "display/modals/ask_int.h"
#include "main.h"


const char *gender_to_string(int8_t gender);
const char *user_type_to_string(int8_t gender);
const char *severity_to_string(int8_t severity);
const char *purpose_to_string(int8_t purpose);

ModalResult ask_user_year_and_id(int16_t *year_out, uint32_t *collision_out);


int main_crashdata(FILE *file) {  
    CrashDataAVL *avl = avl_load_data(file);

    if (avl == NULL) {
        fprintf(stderr, "Failed to load AVL from CSV\n");
        return EXIT_FAILURE;
    }
    
    if (ferror(file) || !feof(file)) {
        fprintf(stderr, "Failed to load AVL from CSV (FILE *broken)\n");
        return EXIT_FAILURE;
    }

    fclose(file);

    Display display = display_open();

    while (1) {
        int16_t year;
        uint32_t collision_id;

        if (ask_user_year_and_id(
            &year,
            &collision_id
        ).action == ACTION_EXIT) {
            break;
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
                    fprintf(fmtstream, "\n → Véhicule %s, but : %s ←\n", 
                        iter->vehicle_id, purpose_to_string(iter->purpose));
                    
                    InjuredLinkedNode *iter_injured = iter->victims;
                    while (iter_injured != NULL) {
                        if (iter_injured->age >= 0) {
                            fprintf(fmtstream, "    ↪ Blessé %d ", iter_injured->age);
                        } else {
                            fprintf(fmtstream, "    ↪ Blessé ?? ");
                        }

                        fprintf(fmtstream, "ans (%s), sévérité: %s, role: %s ↩\n", 
                            gender_to_string(iter_injured->gender),
                            severity_to_string(iter_injured->severity),
                            user_type_to_string(iter_injured->type)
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
            display_close(&display);
            return EXIT_FAILURE;
        }

        ModalResult result = show_message_static(
            &MODAL("CRASH_DATA", "Retour", "Quitter"), 
            buf
        );

        free(buf);

        if (result.action == ACTION_EXIT) {
            break;
        }
    }

    avl_free(avl);
    display_close(&display);
    return EXIT_SUCCESS;
}


const char *gender_to_string(int8_t gender) {
    switch (gender) {
        case 1: return "Homme";
        case 2: return "Femme";
        default: return "Autre";
    }
}

const char *user_type_to_string(int8_t gender) {
    switch (gender) {
        case 1: return "Conducteur";
        case 2: return "Passager";
        case 3: return "Piéton";
        default: return "Inconnu";
    }
}

const char *severity_to_string(int8_t severity) {
    switch (severity) {
        case 1: return "indemne";
        case 2: return "tué";
        case 3: return "blessé grave";
        default: return "blessé léger";
    }
}

const char *purpose_to_string(int8_t purpose) {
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

ModalResult ask_user_year_and_id(int16_t *year_out, uint32_t *collision_out) {
    assert(year_out != NULL);
    assert(collision_out != NULL);

    ModalResult result;

    result = ask_int(
        &MODAL("CRASH_DATA", "Suivant", "Quitter"),
        "Année de l'accident ?",
        "Année invalide, elle doit être comprise entre 2005 et 2024",
        2005,
        2024
    );

    if (result.action == ACTION_EXIT) {
        return result;
    }
    
    *year_out = (int16_t)result.payload.ask_int;

    result = ask_int(
        &MODAL("CRASH_DATA", "Suivant", "Quitter"),
        "Identifiant de la collision ?",
        "Identifiant invalide, il doit être compris entre 0 et 4294967295",
        0,
        UINT32_MAX
    );

    if (result.action == ACTION_EXIT) {
        return result;
    }
    
    *collision_out = (uint32_t)result.payload.ask_int;

    return result;
}