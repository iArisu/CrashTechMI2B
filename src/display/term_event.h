#pragma once

#include <stdbool.h>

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

    // payload.mouse
    KEY_MOUSE,
} KeyKind;

typedef struct MousePayload_s {
    int mouse_x;
    int mouse_y;
    int button;
    bool pressed;
    bool wheel;
    bool move;
} MousePayload;

typedef struct KeyEvent_s {
    KeyKind kind;
    union {
        MousePayload mouse;
    } payload;
} KeyEvent;


KeyEvent read_key(char *out_char);
bool parse_sgr_mouse(KeyEvent *out);