#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crash_data_avl.h"
#include "crash_data_injured.h"
#include "crash_data_vehicle.h"

#include "display/display.h"
#include "display/modals/modal.h"
#include "display/modals/show_message.h"
#include "display/modals/ask_int.h"
#include "main.h"


typedef struct RenderData_s {
    int16_t year;
    uint32_t collision_id;
    bool year_exists;
    CrashDataAVL *node;
} RenderData;


static const char *gender_to_string(int8_t gender);
static const char *user_type_to_string(int8_t gender);
static const char *severity_to_string(int8_t severity);
static const char *purpose_to_string(int8_t purpose);

static void crash_data_render(void *render_data, FILE *fmt);
static ModalResult ask_user_year_and_id(int16_t *year_out, uint32_t *collision_out);


int main_crash_data(FILE *file) {  
    CrashDataAVL *avl = avl_load_data(file);

    Display display;
    display_open(&display);

    while (1) {
        int16_t year = 0;
        uint32_t collision_id = 0;

        if (ask_user_year_and_id(
            &year,
            &collision_id
        ) == ACTION_EXIT) {
            break;
        }

        const uint64_t key = derive_node_key(year, collision_id);

        const ModalResult result = show_message_static(
            &(ModalProperties) {
                .title = "CRASH_DATA",
                .ok = "Retour",
                .exit = "Quitter"
            },
            &(RenderData) {
                .year = year,
                .collision_id = collision_id,
                .year_exists = avl_year_exists(avl, year),
                .node = avl_find(avl, key)
            },
            &crash_data_render
        );

        if (result == ACTION_EXIT) {
            break;
        }
    }

    avl_free(avl);
    display_close(&display);
    return EXIT_SUCCESS;
}


static const char *gender_to_string(const int8_t gender) {
    switch (gender) {
        case 1: return "Homme";
        case 2: return "Femme";
        default: return "Autre";
    }
}

static const char *user_type_to_string(const int8_t gender) {
    switch (gender) {
        case 1: return "Conducteur";
        case 2: return "Passager";
        case 3: return "Piéton";
        default: return "Inconnu";
    }
}

static const char *severity_to_string(const int8_t severity) {
    switch (severity) {
        case 1: return "indemne";
        case 2: return "tué";
        case 3: return "blessé grave";
        default: return "blessé léger";
    }
}

static const char *purpose_to_string(const int8_t purpose) {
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

static ModalResult ask_user_year_and_id(int16_t *year_out, uint32_t *collision_out) {
    assert(year_out != NULL);
    assert(collision_out != NULL);

    ModalResult result;

    int64_t year, collision;

    if ((result = ask_int(
        &(ModalProperties) { .title = "CRASH_DATA", .question = "Année de l'accident ?", .ok = "Suivant", .exit = "Quitter", },
        "Année invalide, elle doit être comprise entre 2005 et 2024",
        2005,
        2024,
        &year
    )) != ACTION_OK) {
        return ACTION_EXIT;
    }

    if ((result = ask_int(
        &(ModalProperties) { .title = "CRASH_DATA", .question = "Identifiant de la collision ?", .ok = "Suivant", .exit = "Quitter", },
        "Identifiant invalide, il doit être compris entre 0 et 4294967295",
        0,
        UINT32_MAX,
        &collision
    )) != ACTION_OK) {
        return ACTION_EXIT;
    }
    

    *year_out = (int16_t)year;
    *collision_out = (uint32_t)collision;

    return result;
}

static void crash_data_render(void *render_data, FILE *fmt) {
    const RenderData *data = render_data;

    const int16_t year = data->year;
    const uint32_t collision_id = data->collision_id;
    const bool year_exists = data->year_exists;
    const CrashDataAVL *node = data->node;
    
    if (year_exists) {
        if (node == NULL) {
            fprintf(fmt, "Aucun accident n'a eu lieu en %u, id: %u\n", year, collision_id);
        } else {
            fprintf(fmt, "Année %u, identifiant: %u\n\n", year, collision_id);
            fprintf(fmt, ".. Véhicules impliqués ..\n");

            const VehiclesLinkedNode *iter = node->vehicles;
            while (iter != NULL) {
                fprintf(fmt, "\n → Véhicule %s, but : %s ←\n", 
                    iter->vehicle_id, purpose_to_string(iter->purpose));

                const InjuredLinkedNode *iter_injured = iter->victims;
                while (iter_injured != NULL) {
                    if (iter_injured->age >= 0) {
                        fprintf(fmt, "    ↪ Blessé %d ", iter_injured->age);
                    } else {
                        fprintf(fmt, "    ↪ Blessé ?? ");
                    }

                    fprintf(fmt, "ans (%s), sévérité: %s, role: %s ↩\n", 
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
        fprintf(fmt, "L'année %u n'existe pas.\n", year);
    }
}