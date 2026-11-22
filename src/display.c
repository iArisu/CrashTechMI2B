#include "display.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>


void term_hide_cursor();
void term_show_cursor();
void term_clear_screen();
void term_set_cursor_pos(int x, int y);
void term_enter_alt_screen(void);
void term_exit_alt_screen(void);
void term_set_rawmode(struct termios *original);
void term_clear_rawmode(struct termios *original);


void term_hide_cursor() {
    printf("\033[?25l");
}

void term_show_cursor() {
    printf("\033[?25h");
}

void term_clear_screen() {
    printf("\033[H\033[2J");
}

void term_set_cursor_pos(int x, int y) {
    printf("\033[%d;%dH", x, y);
}

void term_enter_alt_screen(void) {
    printf("\033[?1049h\033[H");
}

void term_exit_alt_screen(void) {
    printf("\033[?1049l");
}

void term_set_rawmode(struct termios *original) {
    tcgetattr(STDIN_FILENO, original);
    struct termios rawterm = *original;
    rawterm.c_lflag &= (tcflag_t)~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &rawterm);
}

void term_clear_rawmode(struct termios *original) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, original);
}


char *ask_id(char *title, size_t max_char) {
    char *id = malloc(sizeof(char) * max_char);
    size_t id_fill = 0;
    id[id_fill] = '\0';
    if (!id) exit(9999);

    struct termios original;
    term_set_rawmode(&original);
    term_enter_alt_screen();

    term_hide_cursor();
    
    term_clear_screen();
    fflush(stdout);
    

    char c;
    while (1) {
        char buffer[256];
        sprintf(buffer, "> %s <", id);
        size_t fmt_len = strlen(buffer);

        struct winsize w;
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);

        // ansi starts coords at 1
        int row = (w.ws_row / 2) + 1;
        int col = ((w.ws_col - (int)fmt_len) / 2) + 1;
        
        term_clear_screen();
        term_set_cursor_pos(1, 1);
        printf("\033[47;30m%s\033[0m", title);
        term_set_cursor_pos(row, col);
        printf("%s", buffer);
        fflush(stdout);

        if (read(STDIN_FILENO, &c, 1) != 1) {
            break;
        }

        if (c == '\n') {
            if (id_fill > 0) {
                break;
            }
        }

        if ((unsigned char)(c - '0') <= 9) {
            id[id_fill++] = c;
            id[id_fill] = '\0';
        }

        if (c == 127) {
            id[--id_fill] = '\0';
        }

        if (c == '\033') {
            char seq[2];

            if (read(STDIN_FILENO, &seq[0], 1) == 1 && read(STDIN_FILENO, &seq[1], 1) == 1) {
                if (seq[0] == '[') {
                    switch (seq[1]) {
                        case 'A': break; // up
                        case 'B': break; // down
                        case 'C': break; // left
                        case 'D': break; // right
                    }
                }
            }
        }
    }

    term_exit_alt_screen();
    term_clear_rawmode(&original);

    term_show_cursor();
    term_clear_screen();
    term_set_cursor_pos(1, 1);
    fflush(stdout);

    return id;
}