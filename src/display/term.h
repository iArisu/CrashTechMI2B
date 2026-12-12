#pragma once

#include <termios.h>
#include <stdbool.h>

#include "objects.h"



typedef enum KeyKind_e {
    KEY_NONE = 0,
    KEY_CHAR, // payload.key

    KEY_PAGE_UP,
    KEY_PAGE_DOWN,
    
    KEY_UP,
    KEY_DOWN, 
    KEY_LEFT, 
    KEY_RIGHT,

    KEY_TAB,
    KEY_ENTER,
    KEY_BACKSPACE,

    KEY_CTRL_C,

    KEY_MOUSE, // payload.mouse
} KeyKind;

typedef struct MousePayload_s {
    Coords coords;
    int button;
    bool pressed;
    bool wheel;
    bool move;
} MousePayload;

typedef struct KeyEvent_s {
    KeyKind kind;
    union {
        char key;
        MousePayload mouse;
    } payload;
} KeyEvent;


void term_read_key(KeyEvent *out_event);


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

