#include "main.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>


int main(const int argc, char *argv[]) {
    if (argc <= 2 || argv[1] == NULL || argv[2] == NULL) {
        fprintf(stderr, "Arguments manquants !\nUsage: %s <STAT_MODE> <./file.csv>\n",
            argc == 1 ? argv[0] : "(null)");
        return EXIT_FAILURE;
    }

    const char *const stat_mode = argv[1];
    const char *const file_stat_path = argv[2];

    FILE *const file = fopen(file_stat_path, "rb");
    if (file == NULL) {
        fprintf(stderr,
            "Erreur d'ouverture du fichier : %s\nMotif: %s\n",
            file_stat_path,
            strerror(errno));
        return EXIT_FAILURE;
    }

    if (strcmp(stat_mode, "YEAR_DATA") == 0)
        return main_year_data(file);

    if (strcmp(stat_mode, "AGE_DATA") == 0)
        return main_age_data(file);

    if (strcmp(stat_mode, "CRASH_DATA") == 0)
        return main_crash_data(file);

    if (strcmp(stat_mode, "PLACE_DU_MORT") == 0)
        return main_dead_mans_place(file);

    fprintf(stderr,
        "Mode invalide: \"%s\"!\nSeuls YEAR_DATA, AGE_DATA, CRASH_DATA et PLACE_DU_MORT sont reconnus.\n",
        stat_mode);
    return EXIT_FAILURE;
}
