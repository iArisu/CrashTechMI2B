#include "term.h"

#include <stdio.h>
#include <unistd.h>



/* ========= PUBLIC IMPLEMENTATION  ========= */


void term_hide_cursor(void) {
    printf("\033[?25l");
}

void term_show_cursor(void) {
    printf("\033[?25h");
}

void term_set_cursor_pos(const int x, const int y) {
    printf("\033[%d;%dH", y, x);
}



void term_clear_screen(void) {
    printf("\033[H\033[2J");
}





void term_enable_mouse_tracking(void) {
    printf("\x1b[?1003h");
}

void term_disable_mouse_tracking(void) {
    printf("\x1b[?1003l");
}


void term_enable_sgr_mode(void) {
    printf("\x1b[?1006h");
}

void term_disable_sgr_mode(void) {
    printf("\x1b[?1006l");
}



void term_enter_alt_screen(void) {
    printf("\033[?1049h\033[H");
}

void term_exit_alt_screen(void) {
    printf("\033[?1049l");
}




void term_set_raw_mode(struct termios *original) {
    tcgetattr(STDIN_FILENO, original);
    struct termios raw_term = *original;
    // disable echo, canonical mode and signals (e.g. CTRL+C)
    raw_term.c_lflag &= (tcflag_t)~(ICANON | ECHO | ISIG);

    raw_term.c_cc[VMIN] = 0;
    raw_term.c_cc[VTIME] = 1; // 0.1s

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw_term);
}

void term_clear_raw_mode(const struct termios *original) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, original);
}
