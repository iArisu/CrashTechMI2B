#include "main.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crash_data_avl.h"
#include "crash_data_injured.h"
#include "crash_data_vehicle.h"

#include "display/display.h"
#include "display/modals/modals.h"



/* ========= PRIVATE DEFINITIONS ========= */

typedef struct RenderData_s {
    int16_t year;
    uint32_t collision_id;
    bool year_exists;
    CrashDataAVL *node;
} RenderData;



static const char *gender_to_string(const UserGender gender);
static const char *user_type_to_string(const UserType type);
static const char *severity_to_string(const CrashSeverity severity);
static const char *purpose_to_string(const TravelPurpose purpose);

static void crash_data_render(void *render_data, FILE *fmt);
static bool ask_user_year_and_id(int16_t *year_out, uint32_t *collision_out);




/* ========= PUBLIC IMPLEMENTATION ========= */


int main_crash_data(FILE *file) {  
    int failed = 0;
    CrashDataAVL *avl = avl_load_data(file, &failed); // avl is non-null

    Display display;
    display_open(&display);

    if (failed > 0) {
        display_lines_failed(failed);
    }

    for (;;) {
        int16_t year = 0;
        uint32_t collision_id = 0;

        if (!ask_user_year_and_id(&year, &collision_id)) break;

        const uint64_t key = derive_node_key(year, collision_id);

        if (show_message_static(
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
        ) == ACTION_EXIT) {
            break;
        }
    }

    avl_free(avl);
    display_close(&display);
    return EXIT_SUCCESS;
}


/* ========= PRIVATE IMPLEMENTATION ========= */

static const char *gender_to_string(const UserGender gender) {
    switch (gender) {
        case USER_GENDER_MALE: return "Homme";
        case USER_GENDER_FEMALE: return "Femme";
        default: return "Autre";
    }
}

static const char *user_type_to_string(const UserType type) {
    switch (type) {
        case USER_TYPE_DRIVER: return "Conducteur";
        case USER_TYPE_PASSENGER: return "Passager";
        case USER_TYPE_PEDESTRIAN: return "Piéton";
        default: return "Inconnu";
    }
}

static const char *severity_to_string(const CrashSeverity severity) {
    switch (severity) {
        case SEVERITY_UNHARMED: return "indemne";
        case SEVERITY_KILLED: return "tué";
        case SEVERITY_SERIOUSLY_INJURED: return "blessé grave";
        default: return "blessé léger";
    }
}

static const char *purpose_to_string(const TravelPurpose purpose) {
    switch (purpose) {
        case PURPOSE_UNKNOWN: return "Non renseigné";
        case PURPOSE_HOME_TO_WORK: return "Domicile – travail";
        case PURPOSE_HOME_TO_SCHOOL: return "Domicile – ecole";
        case PURPOSE_HOME_TO_SHOPPING: return "Courses";
        case PURPOSE_BUSINESS_TRIP: return "Déplacement professionnel";
        case PURPOSE_HOBBIES: return "Loisirs";

        default: return "Autres";
    }
}

static bool ask_user_year_and_id(int16_t *year_out, uint32_t *collision_out) {
    assert(year_out != NULL);
    assert(collision_out != NULL);

    int64_t year, collision;

    if (ask_int(
        &(ModalProperties) {
            .title = "CRASH_DATA",
            .question = "Année de l'accident ?",
            DEFAULT_BUTTONS
        },
        "Année invalide, elle doit être comprise entre 2005 et 2024",
        2005,
        2024,
        &year
    ) != ACTION_OK) {
        return false;
    }

    if (ask_int(
        &(ModalProperties) {
            .title = "CRASH_DATA",
            .question = "Identifiant de la collision ?",
            DEFAULT_BUTTONS,
        },
        "Identifiant invalide, il doit être compris entre 0 et 4294967295",
        0,
        UINT32_MAX,
        &collision
    ) != ACTION_OK) {
        return false;
    }
    

    *year_out = (int16_t)year;
    *collision_out = (uint32_t)collision;

    return true;
}

static void crash_data_render(void *render_data, FILE *fmt) {
    const RenderData *data = render_data;

    const int16_t year = data->year;
    const uint32_t collision_id = data->collision_id;
    const bool year_exists = data->year_exists;
    const CrashDataAVL *node = data->node;
    
    if (year_exists) {
        if (node == NULL) {
            fprintf(fmt, "Aucun accident n'a eu lieu en %d, id: %u\n", year, collision_id);
        } else {
            fprintf(fmt, "Année %d, identifiant: %u\n\n", year, collision_id);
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
        fprintf(fmt, "L'année %d n'existe pas.\n", year);
    }
}