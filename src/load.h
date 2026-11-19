#pragma once

#include <stdio.h>

typedef struct BulkLoadedCarCrashCSVRow_s {
    int year;
    int collision_id;
    int vehicule_id;
    int location;
    int user_type;
    int severity;
    int gender;
    int birth_year;
    int purpose;
} BulkLoadedCarCrashCSVRow;

typedef void (*blk_carcrashes_csv_callback_fn)(void *, const BulkLoadedCarCrashCSVRow *);

/**
 * Takes ownership on file.
 * Returns 0 on success, other int otherwise.
 */
int bulk_load_carcrashes_csv(
    FILE *const _file,
    const int _has_header,
    void *_instance_object,
    blk_carcrashes_csv_callback_fn const _fn
);