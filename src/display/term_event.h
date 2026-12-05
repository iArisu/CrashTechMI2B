#pragma once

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


void read_key(KeyEvent *out_event);