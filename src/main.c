#include "main.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>


/**
 * Program's main (entry point).
 */
int main(int argc, char *argv[]) {
    /* 
        Check if all arguments are present.
        A correct usage is defined as:

               ./crashTech  <MODE>  <data.csv>
        (argv) ---- [0] ----- [1] ----- [2]

        
        With 
            <MODE>: the statistics mode to operate on
            - YEAR_DATA, AGE_DATA, CRASH_DATA, PLACE_DU_MORT

            <data.csv>: path to a user-readable CSV file, formatted
            according to the assignement's examples.
    */
    if (argc != 3 || argv[1] == NULL || argv[2] == NULL) {
        // Name of the executable, defaults to: "(null)"
        // Note: can't be trusted
        const char *self_name = (argc >= 1 && argv[0] != NULL) ? argv[0] : "(null)";

        // Show useful error messages and exit.
        fprintf(stderr, "Arguments manquants !\n");
        fprintf(stderr, "Usage: %s <STAT_MODE> <./data.csv>\n", self_name);

        // Quit (failure).
        return EXIT_FAILURE;
    }

    // Extract the arguments.
    const char *const stat_mode = argv[1];
    const char *const file_path = argv[2];

    // Try to open the file for reading.
    // mode="rb": skip any processing and yieldsraw bytes
    errno = 0;
    FILE *const file = fopen(file_path, "rb");

    if (file == NULL) {
        // Failed to open the file, show meaningful error messages and exit.

        // Default message.
        fprintf(stderr, "Erreur d'ouverture du fichier : %s\n", file_path);

        if (errno != 0) {
            // libc's error code, fopen supports errno.
            fprintf(stderr, "Motif libc: %s\n", strerror(errno));
        }

        // Quit (failure).
        return EXIT_FAILURE;
    }


    // Loading of the file was done successfully.
    // Proceed to match the right statistics mode.

    // Note: Ownership of the file is transferred to the called
    //       function. It is now their responsability to manage
    //       it's lifecycle (i.e. closing it).
    
    // Note: The called functions behave like sub-main entries and
    //       shall follow return conventions of the libc's main.

    if (strcmp(stat_mode, "YEAR_DATA") == 0)
        return main_year_data(file); // match

    if (strcmp(stat_mode, "AGE_DATA") == 0)
        return main_age_data(file); // match

    if (strcmp(stat_mode, "CRASH_DATA") == 0)
        return main_crash_data(file); // match

    if (strcmp(stat_mode, "PLACE_DU_MORT") == 0)
        return main_dead_mans_place(file); // match


    // We had no match, this means the statistics mode wasn't recognized.
    // Print a helpful message and quit.
    fprintf(stderr, "Mode invalide: \"%s\"!\n", stat_mode ? stat_mode : "(null)");
    fprintf(stderr, "Seuls YEAR_DATA, AGE_DATA, CRASH_DATA et PLACE_DU_MORT sont reconnus.\n");

    fclose(file); // close the file before exiting

    // Quit (failure).
    return EXIT_FAILURE;
}