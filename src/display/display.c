#include "display.h"
#include "display/term.h"

#include <stdio.h>
#include <unistd.h>


/* ========= PUBLIC IMPLEMENTATION ========= */

void display_open(Display *display_out) {
    if (display_out == NULL) {
        return;
    }

    term_set_raw_mode(&display_out->original);

    term_enter_alt_screen();

    term_clear_screen();
    
    term_hide_cursor();
    
    term_enable_mouse_tracking();
    term_enable_sgr_mode();

    fflush(stdout);
}


void display_close(const Display *display) {
    if (display == NULL) {
        return;
    }

    term_clear_screen();

    term_show_cursor();

    term_disable_mouse_tracking();
    term_disable_sgr_mode();

    term_exit_alt_screen();
    fflush(stdout);

    // Discard any unread input.
    tcflush(STDIN_FILENO, TCIFLUSH);

    term_clear_raw_mode(&display->original);
}


