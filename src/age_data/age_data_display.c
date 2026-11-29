#include "age_data_display.h"
#include "age_data_count.h"
#include "age_data.h"

#include "display/display.h"
#include "display/modals/ask_choice.h"
#include "display/modals/show_message.h"
#include "display/term.h"

#include <stddef.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>


void age_data_display(AgeDataNode *list) {
    if (list == NULL) {
        fprintf(stderr, "AGE_DATA: données non chargées.\n"); 
        exit(110);
    }

    Display display = display_open();

    ModalResult result;
    while (1) {
        result = ask_choice(
            &MODAL("AGE_DATA", "Suivant", "Quitter"), 
            "Comment souhaitez-vous consulter les statistiques selon l'âge ?", 
            (const char *const *) (char*[]) {
                "Par types de personnes",
                "      Par genres      ",
            },
            2,
            NULL,
            0
        );

        if (result.action == ACTION_EXIT) {
            break;
        }
        
        size_t statistics_choice = result.payload.ask_choice;



        result = ask_choice(
            &MODAL("AGE_DATA", "Suivant", "Quitter"), 
            "Souhaitez-vous appliquer des filtres ?", 
            (const char *const *) (char*[]) {
                "Oui",
                "Non",
            },
            2,
            NULL,
            0
        );

        if (result.action == ACTION_EXIT) {
            break;
        }

        bool filter = result.payload.ask_choice == 0 ? true : false;
        GenderQuery gender = GENDER_ALL;
        int position = -1; // ALL

        if (filter) {
            result = ask_choice(
                &MODAL("AGE_DATA", "Suivant", "Quitter"), 
                "Filtre par gendre", 
                (const char *const *) (char*[]) {
                    "Homme",
                    "Femme",
                    "Autre",
                    "Tous"
                },
                4,
                NULL,
                3
            );

            if (result.action == ACTION_EXIT) {
                break;
            }

            gender = result.payload.ask_choice == 0 ? GENDER_MALE :
                    result.payload.ask_choice == 1 ? GENDER_FEMALE :
                    result.payload.ask_choice == 2 ? GENDER_OTHER :
                    GENDER_ALL;


            result = ask_choice(
                &MODAL("AGE_DATA", "Suivant", "Quitter"), 
                "Filtre par position", 
                (const char *const *) (char*[]) {
                    "Conducteur",
                    "Passager",
                    "Piéton",
                    "Tous"
                },
                4,
                NULL,
                3
            );

            if (result.action == ACTION_EXIT) {
                break;
            }

            position = (int)result.payload.ask_choice;
        }

        int (*age_data_count_fn)(AgeDataNode *node, GenderQuery gender) = NULL;
        switch (position) {
            case 0:
                age_data_count_fn = &age_data_driver_count;
                break;

            case 1:
                age_data_count_fn = &age_data_passenger_count;
                break;

            case 2:
                age_data_count_fn = &age_data_pedestrian_count;
                break;   

            case 3:
            default:
                age_data_count_fn = &age_data_total_count;
                break;
        }


        size_t bufsize;
        char *buf = NULL;
        FILE *fmtstream = open_memstream(&buf, &bufsize);
        if (statistics_choice == 0) { // by kind of passenger

        } else { // by gender
            int max_count = INT32_MIN;
            float bar_size = 70;

            // find max
            AgeDataNode *iter = list;
            while (iter != NULL) {
                int count_male = age_data_count_fn(iter, GENDER_MALE);
                int count_female = age_data_count_fn(iter, GENDER_FEMALE);
                int count_other = age_data_count_fn(iter, GENDER_OTHER);
                
                int count = gender == GENDER_MALE   ? count_male   : 
                            gender == GENDER_FEMALE ? count_female :
                            gender == GENDER_OTHER  ? count_other  :
                            count_male + count_female + count_other;
                            
                if (count > max_count) {
                    max_count = count;
                }

                iter = iter->next;
            }

            // print
            iter = list;
            while (iter != NULL) {
                int count_male = age_data_count_fn(iter, GENDER_MALE);
                int count_female = age_data_count_fn(iter, GENDER_FEMALE);
                int count_other = age_data_count_fn(iter, GENDER_OTHER);

                fprintf(fmtstream, "%d  ", iter->age);

                if (gender == GENDER_ALL || gender == GENDER_MALE) {
                    float ratio = (max_count > 0) ? ((float)count_male / (float)max_count) : 0.0f;

                    fprintf(fmtstream, COLOR_MALE);
                    for (int i = 0; i < (int)(bar_size * ratio); i++) {
                        fprintf(fmtstream, " ");
                    }
                }

                if (gender == GENDER_ALL || gender == GENDER_FEMALE) {
                    float ratio = (max_count > 0) ? ((float)count_female / (float)max_count) : 0.0f;
                    
                    fprintf(fmtstream, COLOR_FEMALE);
                    for (int i = 0; i < (int)(bar_size * ratio); i++) {
                        fprintf(fmtstream, " ");
                    }
                }

                if (gender == GENDER_ALL || gender == GENDER_OTHER) {
                    float ratio = (max_count > 0) ? ((float)count_other / (float)max_count) : 0.0f;
                    
                    fprintf(fmtstream, COLOR_OTHER);
                    for (int i = 0; i < (int)(bar_size * ratio); i++) {
                        fprintf(fmtstream, " ");
                    }
                }

                fprintf(fmtstream, RESET);
                fputc('\n', fmtstream);

                iter = iter->next;
            }
        }

        if (fclose(fmtstream) != 0) {
            free(buf);
            display_close(&display);
            return /*EXIT_FAILURE*/;
        }


        result = show_message(
            &MODAL_STICKY(
                "YEAR_DATA", 
                "Retour", 
                "Quitter", 
                COLOR_MALE " Hommes " RESET "   " COLOR_FEMALE " Femmes " RESET "   "  COLOR_OTHER " Autre " RESET "\n\n"
            ),
            buf
        );

        free(buf);

        if (result.action == ACTION_EXIT) {
            break;
        }

        /*AgeDataNode* age_node = age_data_find_age(list, age);
        if (age_node == NULL) {
            printf("aucune data pour %d\n", age);
            exit(1000);
        }*/
    }

    display_close(&display);
}