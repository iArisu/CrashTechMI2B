#pragma once

#include <stdint.h>
#include <stdio.h>

typedef struct BulkLoadedCarCrashCSVRow_s {
    uint32_t year;
    uint32_t birth_year;
    uint32_t collision_id;
    uint8_t vehicle_id;
    uint8_t location;
    uint8_t user_type;
    uint8_t severity;
    uint8_t gender;
    uint8_t purpose;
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