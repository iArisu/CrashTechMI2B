#include "term.h"

#include <stdio.h>
#include <unistd.h>




#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>



/* ========= PRIVATE DEFINITIONS ========= */

// SGR bits
#define MOUSE_MOTION_BIT (1 << 5) // 32 (0x20)
#define MOUSE_WHEEL_BIT  (1 << 6) // 64 (0x40)

/**
 * Parses an SGR mouse event.
 * Starts right after '\033[<'.
 *
 * @pre @p out non-null
 *
 * @param out The KeyEvent to fill.
 * @return
 */
static bool parse_sgr_mouse(KeyEvent *out);




/* ========= PUBLIC IMPLEMENTATION ========= */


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




void term_read_key(KeyEvent *out_event) {
    if (out_event == NULL) return;

    KeyEvent event = { .kind = KEY_NONE };

    char c;
    if (read(STDIN_FILENO, &c, 1) == 1) {
        switch (c) {
            case '\n':
            case '\r':
                event.kind = KEY_ENTER;
                break;

            case '\t':
                event.kind = KEY_TAB;
                break;

            case '\x7f': // o177: 127 backspace
            case '\b':
                event.kind = KEY_BACKSPACE;
                break;

            case '\003': // \x3 : CTRL+C
                event.kind = KEY_CTRL_C;
                break;

            case '\033': {// \x1b : ESC
                char seq[2];

                if (read(STDIN_FILENO, &seq[0], 1) == 1 &&
                    read(STDIN_FILENO, &seq[1], 1) == 1) {

                    if (seq[0] == '[') {
                        switch (seq[1]) {
                            case 'A': // arrow up
                                event.kind = KEY_UP;
                                break;

                            case 'B': // down
                                event.kind = KEY_DOWN;
                                break;

                            case 'C': // right
                                event.kind = KEY_RIGHT;
                                break;

                            case 'D': // left
                                event.kind = KEY_LEFT;
                                break;

                            case '<': {
                                // SGR : \033[<Cb;Cx;CyM
                                if (parse_sgr_mouse(&event)) {
                                    event.kind = KEY_MOUSE;
                                }
                                break;
                            }

                            case '5':
                            case '6': {
                                char end;
                                if (read(STDIN_FILENO, &end, 1) == 1) {
                                    if (end == '~') {
                                        switch (seq[1]) {
                                            case '5':
                                                event.kind = KEY_PAGE_UP;
                                                break;

                                            case '6':
                                                event.kind = KEY_PAGE_DOWN;
                                                break;

                                            default:
                                                break;
                                        }
                                    }
                                }
                                break;
                            }
                        default:
                            break;
                        }
                    }
                }

                break;
            }

            default: {
                event.kind = KEY_CHAR;
                event.payload.key = c;
            }
        }
    } else {
        event.kind = KEY_NONE;
    }

    *out_event = event;
}





/* ========= PRIVATE IMPLEMENTATION ========= */

static bool parse_sgr_mouse(KeyEvent *out) {
    assert(out != NULL);

    // Biggest SGR payload (like) "65;1920;1080" is 12 chars
    char buf[64]; // enough

    char c;
    size_t buff_idx = 0;

    while (read(STDIN_FILENO, &c, 1) == 1) {
        if (c == 'M' || c == 'm') {
            buf[buff_idx] = '\0';
            int cb = 0, cx = 0, cy = 0;
            if (sscanf(buf, "%d;%d;%d", &cb, &cx, &cy) == 3) {
                const bool is_wheel = (cb & (MOUSE_WHEEL_BIT | MOUSE_MOTION_BIT)) == MOUSE_WHEEL_BIT;
                const bool is_move = (cb & (MOUSE_WHEEL_BIT | MOUSE_MOTION_BIT)) == MOUSE_MOTION_BIT;

                out->payload.mouse = (MousePayload) {
                    .button = cb,
                    .wheel = is_wheel,
                    .move = is_move,
                    .coords = { .x = cx, .y = cy },
                    .pressed = (
                        !is_move
                        && !is_wheel
                        && c == 'M'
                    ),
                };
                return true;
            }
            return false;
        }

        // only 0-9 digits and ';' are valid
        if ((c >= '0' && c <= '9') || c == ';') {
            if (buff_idx < sizeof(buf) - 1) {
                buf[buff_idx++] = c;
            }
        } else {
            // unexpected byte: abort
            return false;
        }
    }

    return false;
}