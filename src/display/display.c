#include "display.h"
#include "display/term.h"

#include <stddef.h>
#include <stdio.h>


Display display_open(void) {
    Display display;
    term_set_rawmode(&display.original);

    term_enter_alt_screen();

    term_clear_screen();
    
    term_hide_cursor();
    
    term_enable_mouse_tracking();
    term_enable_sgr_mode();

    fflush(stdout);

    return display;
}


void display_close(Display *display) {
    if (display == NULL) {
        return;
    }

    term_clear_screen();

    term_show_cursor();

    term_disable_mouse_tracking();
    term_disable_sgr_mode();

    term_exit_alt_screen();
    fflush(stdout);

    term_clear_rawmode(&display->original);
}


