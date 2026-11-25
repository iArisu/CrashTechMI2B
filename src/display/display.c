#include "display.h"
#include "display/format.h"

#include <signal.h>
#include <stddef.h>
#include <stdint.h>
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
    printf("\033[%d;%dH", y, x);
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
    // disable echo, canonical mode and signals (e.g. CTRL+C)
    rawterm.c_lflag &= (tcflag_t)~(ICANON | ECHO | ISIG);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &rawterm);
}

void term_clear_rawmode(struct termios *original) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, original);
}


char *ask_id(
    const char *title,
    const char *question,
    const char *error,
    size_t max_char
) {
    size_t title_len = title ? strlen(title) : 0;
    size_t question_len = question ? strlen(question) : 0;

    char *id = malloc(sizeof(char) * max_char);
    if (!id) return NULL;

    size_t id_fill = 0;
    id[id_fill] = '\0';

    struct termios original;
    term_set_rawmode(&original);
    term_enter_alt_screen();

    term_hide_cursor();
    
    term_clear_screen();
    fflush(stdout);
    
    int ctrl_c = 0;

    char c;
    while (1) {
        struct winsize w;
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);

        size_t fmt_len = id_fill + 4; /*"> %s <"*/
        size_t error_len = error ? strlen(error) : 0;

        // ansi starts coords at 1
        // we center the field
        int field_x = ((w.ws_col - (int)fmt_len) / 2) + 1;
        int field_y = (w.ws_row / 2) + 1;
        

        int title_x = ((w.ws_col - (int)(title_len + 2/*" %s "*/)) / 2) + 1;
        int title_y = field_y-2;

        int error_x = ((w.ws_col - (int)(error_len + 2/*" %s "*/)) / 2) + 1;
        int error_y = field_y+1;

        int question_x = ((w.ws_col - (int)(question_len + 2/*" %s "*/)) / 2) + 1;
        int question_y = field_y+3;

        term_clear_screen();

        if (title) {
            term_set_cursor_pos(title_x, title_y);
            printf("\033[47;30m %s \033[0m", title);
        }
        
        term_set_cursor_pos(field_x, field_y);
        printf("> %s <", id);

        if (error) {
            term_set_cursor_pos(error_x, error_y);
            printf("\033[1;31m %s \033[0m", error);
        }

        if (question) {
            term_set_cursor_pos(question_x, question_y);
            printf("\033[47;30m %s \033[0m", question);
        }
        fflush(stdout);

        if (read(STDIN_FILENO, &c, 1) != 1) {
            break;
        }

        // CTRL+C
        if (c == '\x3') {
            ctrl_c = 1;
            break;
        }

        if (c == '\n') {
            if (id_fill > 0) {
                break;
            } else {
                error = "Vous n'avez rien écrit.";
            }
        }

        if ((unsigned char)(c - '0') <= 9) {
            id[id_fill++] = c;
            id[id_fill] = '\0';
        }

        if (c == 127) {
            if (id_fill > 0) id_fill--;
            id[id_fill] = '\0';
        }

        if (c == '\033') {
            char seq[2];

            if (read(STDIN_FILENO, &seq[0], 1) == 1 &&
                read(STDIN_FILENO, &seq[1], 1) == 1) {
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
    term_show_cursor();
    fflush(stdout);

    term_clear_rawmode(&original);

    if (ctrl_c) {
        free(id);
        raise(SIGINT);
        return NULL;
    }

    return id;
}

uint32_t ask_uint32(
    const char *title, 
    const char *question, 
    const char *error_message
) {
    uint32_t value;
    char *result;
    const char *error = NULL;

    while (1) {
        result = ask_id(title, question, error, 10);
        if (result == NULL) {
            return EXIT_FAILURE;
        }

        if (!parse_uint32(result, &value)) {
            free(result);
            error = error_message;
        } else {
            free(result);
            break;
        }
    }

    return value;
}


size_t count_lines(char *str) {
    if (str == NULL) return 0;
    size_t len = strlen(str);
    size_t count = 0;

    for (size_t off = 0; off < len; off++) {
        if (str[off] == '\n') {
            count++;
        }
    }

    return count;
}

size_t line_len(char *str) {
    if (str == NULL) return 0;
    size_t len = strlen(str);
    size_t count = 0;

    for (size_t off = 0; off < len; off++) {
        if (str[off] == '\n') {
            return off;
        }
    }

    return len;
}


void display(
    const char *title, 
    char *message
) {
    size_t title_len = title ? strlen(title) : 0;
    size_t line_count = count_lines(message);
    
    struct termios original;
    term_set_rawmode(&original);
    term_enter_alt_screen();

    term_hide_cursor();
    
    term_clear_screen();
    fflush(stdout);
    
    int ctrl_c = 0;

    char c;
    while (1) {
        struct winsize w;
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);


        // ansi starts coords at 1
        // we center the field
        int center_y = ((w.ws_row - (int)line_count) / 2) + 1;
        

        int title_x = ((w.ws_col - (int)(title_len + 2/*" %s "*/)) / 2) + 1;
        int title_y = center_y-2;

        term_clear_screen();

        if (title) {
            term_set_cursor_pos(title_x, title_y);
            printf("\033[47;30m %s \033[0m", title);
        }

        size_t off = 0;
        for (size_t i = 0; i < line_count; i++) {
            size_t len = line_len(&message[off]);
            int center_x = ((w.ws_col - (int)len) / 2) + 1;
            term_set_cursor_pos(center_x, center_y + i);
            printf("%.*s", (int)len, &message[off]);
            off += len + 1;
        }

        term_set_cursor_pos(((w.ws_col - (int)(6/*"  OK  "*/)) / 2) + 1, center_y + line_count + 1);
        printf("\033[47;30m  OK  \033[0m");

        fflush(stdout);

        if (read(STDIN_FILENO, &c, 1) != 1) {
            break;
        }

        // CTRL+C
        if (c == '\x3') {
            ctrl_c = 1;
            break;
        }

        if (c == '\n') {
            break;
        }
    }

    term_exit_alt_screen();
    term_show_cursor();
    fflush(stdout);

    term_clear_rawmode(&original);

    if (ctrl_c) {
        raise(SIGINT);
    }
}
