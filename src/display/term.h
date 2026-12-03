#pragma once

#include <termios.h>


#define HIGHLIGHT "\033[47;30m"
#define UNDERLINE "\033[4m"
#define NO_UNDERLINE "\033[24m"
#define BOLD_RED "\033[1;31m"
#define RESET "\033[0m"

#define COLOR_FEMALE "\033[48;5;213m"  // Pink BG
#define COLOR_MALE   "\033[48;5;39m"   // Blue BG
#define COLOR_OTHER  "\033[48;5;250m"   // White BG


void term_hide_cursor(void);
void term_show_cursor(void);

void term_clear_screen(void);

void term_set_cursor_pos(int x, int y);

void term_enter_alt_screen(void);
void term_exit_alt_screen(void);

void term_enable_mouse_tracking(void);
void term_disable_mouse_tracking(void);

void term_enable_sgr_mode(void);
void term_disable_sgr_mode(void);

void term_set_rawmode(struct termios *original);
void term_clear_rawmode(struct termios *original);