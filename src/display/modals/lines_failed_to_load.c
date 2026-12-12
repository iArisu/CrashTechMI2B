#include "lines_failed_to_load.h"

#include <stdio.h>
#include "modal.h"
#include "show_message.h"



/* ========= PRIVATE DEFINITIONS ========= */

static void display_lines_failed_render(void *render_data, FILE *fmt);


/* ========= PUBLIC IMPLEMENTATION ========= */

void display_lines_failed(int failed) {
    if (failed <= 0) {
        return;
    }

    show_message_static(
        &(ModalProperties) {
            .title = "LINES_FAILED_TO_LOAD",
            .ok = "Ok",
            .exit = NULL
        },
        &failed,
        &display_lines_failed_render
    );
}



/* ========= PRIVATE IMPLEMENTATION ========= */

static void display_lines_failed_render(void *render_data, FILE *fmt) {
    int failed = *(int *)render_data;
    fprintf(fmt, "Il y a eu %d lignes qui n'ont pas pu être chargées.\n", failed);
}