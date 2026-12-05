#pragma once

#include <termios.h>


#define HIGHLIGHT "\033[47;30m"
#define UNDERLINE "\033[4m"
#define NO_UNDERLINE "\033[24m"
#define BOLD_RED "\033[1;31m"
#define RESET "\033[0m"



/** Hides the cursor (DEC, stdout). */
void term_hide_cursor(void);

/** Shows the cursor (DEC, stdout). */
void term_show_cursor(void);

/** Sets the cursor position (ANSI, stdout). */
void term_set_cursor_pos(int x, int y);



/** Clears the screen (ANSI, stdout). */
void term_clear_screen(void);

/** Enters alt screen (DEC, stdout). */
void term_enter_alt_screen(void);

/** Exits alt screen (DEC, stdout). */
void term_exit_alt_screen(void);



/** Enables mouse tracking (DEC, stdout). */
void term_enable_mouse_tracking(void);

/** Disables mouse tracking (DEC, stdout). */
void term_disable_mouse_tracking(void);

/** Enables SGR mode (DEC, stdout). */
void term_enable_sgr_mode(void);

/** Disables SGR mode (DEC, stdout). */
void term_disable_sgr_mode(void);



/** Sets the raw mode : disable echo, capture signals, etc. */
void term_set_raw_mode(struct termios *original);

/** Clears the raw mode : enable echo, restore signals, etc. */
void term_clear_raw_mode(const struct termios *original);