#include <stdio.h>

#include "load.h"
#include <stdlib.h>
#include <string.h>


int main_statA(const char *file);
int main_statB(const char *file);
int main_statC(const char *file);


int main(int argc, char *argv[]) {
    if (argc <= 1 || argv[1] == NULL) {
        // only exe path provided
        fprintf(stderr, "Missing argument: <STAT MODE>\nUse like: %s <STAT MODE>\n", 
            argc == 1 ? argv[0] : "(null)");
        return EXIT_FAILURE;
    }

    const char *const file_stat_path = "./stat.csv";
    const char *const stat_mode = argv[1];

    if (strcmp(stat_mode, "STAT_A") == 0)
        return main_statA(file_stat_path);

    if (strcmp(stat_mode, "STAT_B") == 0)
        return main_statB(file_stat_path);

    if (strcmp(stat_mode, "STAT_C") == 0)
        return main_statC(file_stat_path);

    fprintf(
        stderr, 
        "Invalid stat mode: %s\nOnly STAT_A, STAT_B, STAT_C are valid\n", 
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

int main_statA(const char *file) {
    int k = 0;
    bulk_load_carcrashes_csv(file, 1, &k, &print_row);
    printf("Records : %d\n", k);

    return EXIT_SUCCESS;
}
int main_statB(const char *file) { return EXIT_SUCCESS; }
int main_statC(const char *file) { return EXIT_SUCCESS; }
