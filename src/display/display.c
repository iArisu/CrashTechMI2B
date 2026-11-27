#include "display.h"
#include "display/term.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>


bool open_display(Display *out) {
    if (out == NULL) {
        return false;
    }

    if (out->is_open) {
        return true;
    }

    term_set_rawmode(&out->original);

    term_enter_alt_screen();

    term_clear_screen();
    
    term_hide_cursor();
    
    term_enable_mouse_tracking();
    term_enable_sgr_mode();

    fflush(stdout);

    out->is_open = true;
    return true;
}


bool close_display(Display *display) {
    if (display == NULL) {
        return false;
    }

    if (!display->is_open) {
        return true;
    }

    term_clear_screen();

    term_show_cursor();

    term_disable_mouse_tracking();
    term_disable_sgr_mode();

    term_exit_alt_screen();
    fflush(stdout);

    term_clear_rawmode(&display->original);
    display->is_open = false;
    return true;
}


