#pragma once

#include <termios.h>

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