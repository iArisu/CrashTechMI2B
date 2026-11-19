#include <stdio.h>

#include "load.h"
#include <stdlib.h>
#include <string.h>


int main_yeardata(FILE *_file);
int main_agedata(FILE *_file);
int main_crashdata(FILE *_file);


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

    fprintf(
        stderr, 
        "Invalid stat mode: %s\nOnly YEAR_DATA, AGE_DATA and CRASH_DATA are valid\n", 
        stat_mode
    );
    return EXIT_FAILURE;
}


void print_row(void *const _null, const BulkLoadedCarCrashCSVRow *const _row) {
    (*((int*)_null))++;
    /*printf("-> %d %d %d %d %d %d %d %d %d %d\n",
        _row->a, 
        _row->b, 
        _row->c, 
        _row->d, 
        _row->e, 
        _row->f, 
        _row->g, 
        _row->h, 
        _row->i, 
        _row->j
    );*/
}

int main_yeardata(FILE *file) {
    int k = 0;
    bulk_load_carcrashes_csv(file, 1, &k, &print_row);
    printf("Records : %d\n", k);

    return EXIT_SUCCESS;
}
int main_agedata(FILE *file) { return EXIT_SUCCESS; }
int main_crashdata(FILE *file) { return EXIT_SUCCESS; }
