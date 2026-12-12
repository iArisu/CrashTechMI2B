#pragma once

#include <termios.h>

#include "display/ansi_codes.h"
#include "display/modals/modal_engine.h"
#include "display/modals/modals.h"


/** Represents an open display */
typedef struct Display_s {
    /** The original terminal struct before alteration. */
    struct termios original;
} Display;

/**
 * Opens a display (configures the terminal).
 *
 * @warning Passing NULL is no-op.
 */
void display_open(Display *display_out);

/**
 * Closes a display (restores the terminal state).
 *
 * @warning Passing NULL is no-op.
 */
void display_close(const Display *display);