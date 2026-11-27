#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "load.h"
#include "main.h"


int main(int argc, char *argv[]) {
    if (argc <= 2 || argv[1] == NULL || argv[2] == NULL) {
        fprintf(stderr, "Missing arguments!\nUse like: %s <STAT MODE> <./file.csv>\n", 
            argc == 1 ? argv[0] : "(null)");
        return EXIT_FAILURE;
    }

    const char *const stat_mode = argv[1];
    const char *const file_stat_path = argv[2];

    FILE *const file = fopen(file_stat_path, "rb");
    if (file <= 0) {
        fprintf(stderr, "File not found: %s\n", file_stat_path);
        return EXIT_FAILURE;
    }

    if (strcmp(stat_mode, "YEAR_DATA") == 0)
        return main_yeardata(file);

    if (strcmp(stat_mode, "AGE_DATA") == 0)
        return main_agedata(file);

    if (strcmp(stat_mode, "CRASH_DATA") == 0)
        return main_crashdata(file);

    if (strcmp(stat_mode, "PLACE_DU_MORT") == 0)
        return main_placedumort(file);

    fprintf(
        stderr, 
        "Invalid stat mode: %s\nOnly YEAR_DATA, AGE_DATA and CRASH_DATA are valid\n", 
        stat_mode
    );
    return EXIT_FAILURE;
}

int main_yeardata(FILE *file) {

    return EXIT_SUCCESS;
}