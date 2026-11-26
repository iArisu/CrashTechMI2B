#include "display.h"
#include "display/format.h"
#include "display/term.h"
#include "util.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>



bool open_display(Display *out) {
    if (out == NULL) {
        return false;
    }

    if (out->is_open) {
        return true;
    }

    term_set_rawmode(&out->original);

    term_enter_alt_screen();
    term_hide_cursor();
    term_clear_screen();
    fflush(stdout);

    out->is_open = true;
    return true;
}


bool close_display(Display *display) {
    if (display == NULL) {
        return false;
    }

    if (!display->is_open) {
        return true;
    }

    term_clear_screen();
    term_show_cursor();
    term_exit_alt_screen();
    fflush(stdout);

    term_clear_rawmode(&display->original);
    display->is_open = false;
    return true;
}


DisplayResult ask_string(
    Display *display,
    ModalProperties *modal_props,
    const char *question,
    const char *error_message,
    bool digit_only,
    size_t max_char,
    char **out
) {
    if (display == NULL) return DISPLAY_FAILURE;
    if (modal_props == NULL) return DISPLAY_FAILURE;
    if (out == NULL) return DISPLAY_FAILURE;

    bool allow_exit = modal_props->exit_btn != NULL;

    size_t title_len = modal_props->title ? strlen(modal_props->title) : 0;
    size_t question_len = question ? strlen(question) : 0;

    char *id = malloc(sizeof(char) * (max_char + 1));
    if (!id) return DISPLAY_FAILURE;

    size_t id_fill = 0;
    id[id_fill] = '\0';
    
    double last_error = error_message ? get_time_millis() : 0;

    int selected_button = 0; /* 0 = ok, 1 = exit */

    char c;
    while (1) {
        struct winsize w;
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);

        size_t fmt_len = id_fill + 4; /*"> %s <"*/
        size_t error_len = error_message ? strlen(error_message) : 0;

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

        int buttons_width = 
            (modal_props->exit_btn ? (strlen(modal_props->exit_btn) + 2 /* padding */) : 0)
            + strlen(modal_props->ok_btn ? modal_props->ok_btn : "OK") + 2 /* padding */
            + 2; /* separator */

        int buttons_x = ((w.ws_col - (int)(buttons_width)) / 2) + 1;
        int buttons_y = field_y+5;

        if (error_message) {
            if (get_time_millis() - last_error > 1500) { // show errors during 1.5s
                error_message = NULL;
            }
        }

        term_clear_screen();

        if (modal_props->title) {
            term_set_cursor_pos(title_x, title_y);
            printf("\033[47;30m %s \033[0m", modal_props->title);
        }
        
        term_set_cursor_pos(field_x, field_y);
        printf("> %s <", id);

        if (error_message) {
            term_set_cursor_pos(error_x, error_y);
            printf("\033[1;31m %s \033[0m", error_message);
        }

        if (question) {
            term_set_cursor_pos(question_x, question_y);
            printf("\033[47;30m %s \033[0m", question);
        }

        term_set_cursor_pos(buttons_x, buttons_y);
        if (modal_props->exit_btn) {
            if (selected_button == 0) {
                printf("\033[47;30m %s \033[0m   %s ", 
                    modal_props->ok_btn ? modal_props->ok_btn : "OK",
                    modal_props->exit_btn);
            } else {
                printf(" %s   \033[47;30m %s \033[0m", 
                    modal_props->ok_btn ? modal_props->ok_btn : "OK",
                    modal_props->exit_btn);
            }
        } else {
            printf("\033[47;30m %s \033[0m",
                modal_props->ok_btn ? modal_props->ok_btn : "OK");
        }
        fflush(stdout);

        if (read(STDIN_FILENO, &c, 1) != 1) {
            continue;
        }

        // CTRL+C
        if (c == '\x3' && allow_exit) {
            free(id);
            return DISPLAY_EXIT;
        }

        if (c == '\n') {
            if (selected_button == 1 && allow_exit) {
                break;
            }
            if (id_fill > 0) {
                break;
            } else {
                error_message = "Vous n'avez rien écrit.";
                last_error = get_time_millis();
            }
        }

        if (!digit_only || (unsigned char)(c - '0') <= 9) {
            if (id_fill == max_char) {
                if (digit_only) {
                    error_message = "Nombre trop grand !";
                    last_error = get_time_millis();
                } else {
                    error_message = "Texte trop grand !";
                    last_error = get_time_millis();
                }
            } else {
                id[id_fill++] = c;
                id[id_fill] = '\0';
            }
        }

        if (c == 127) {
            if (id_fill > 0) {
                id_fill--;
            }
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
                        case 'C': selected_button = (selected_button + 1) % 2; break; // left
                        case 'D': selected_button = (selected_button + 1) % 2; break; // right
                    }
                }
            }
        }
    }

    if (allow_exit && selected_button == 1) {
        free(id);
        return DISPLAY_EXIT;
    }
    *out = id;
    return DISPLAY_OK;
}


DisplayResult ask_uint32(
    Display *display,
    ModalProperties *modal_props,
    const char *question, 
    const char *error_message,
    uint32_t *out
) {
    if (display == NULL) return DISPLAY_FAILURE;
    if (out == NULL) return DISPLAY_FAILURE;

    uint32_t value = 0;
    char *result = NULL;
    const char *error = NULL;

    while (1) {
        DisplayResult display_result = 
            ask_string(display, modal_props, question, error, true, 10, &result);
        
        if (display_result != DISPLAY_OK) {
            return display_result;
        }
        
        if (result == NULL) {
            return DISPLAY_FAILURE;
        }

        if (!parse_uint32(result, &value)) {
            free(result);
            error = error_message;
        } else {
            free(result);
            break;
        }
    }

    *out = value;
    return DISPLAY_OK;
}



DisplayResult show(
    Display *display,
    ModalProperties *modal_props,
    char *message
) {
    if (display == NULL) return DISPLAY_FAILURE;
    if (modal_props == NULL) return DISPLAY_FAILURE;

    bool allow_exit = modal_props->exit_btn == NULL;

    size_t title_len = modal_props->title ? strlen(modal_props->title) : 0;
    size_t line_count = count_lines(message);
    
    int selected_button = 0; // 0 = ok, 1 = exit

    size_t buttons_width = (modal_props->exit_btn ?
        strlen(modal_props->exit_btn) + 2 : 0) +
        strlen(modal_props->ok_btn ? modal_props->ok_btn : "OK") + 2;

    char c;
    while (read(STDIN_FILENO, &c, 1) == 1) continue;

    while (1) {
        struct winsize w;
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);


        // ansi starts coords at 1
        // we center the field
        int center_y = ((w.ws_row - (int)line_count) / 2) + 1;
        

        int title_x = ((w.ws_col - (int)(title_len + 2/*" %s "*/)) / 2) + 1;
        int title_y = center_y-2;

        term_clear_screen();

        if (modal_props->title) {
            term_set_cursor_pos(title_x, title_y);
            printf("\033[47;30m %s \033[0m", modal_props->title);
        }

        size_t off = 0;
        for (size_t i = 0; i < line_count; i++) {
            size_t len = line_len(&message[off]);
            int center_x = ((w.ws_col - (int)len) / 2) + 1;
            term_set_cursor_pos(center_x, center_y + (int)i);
            printf("%.*s", (int)len, &message[off]);
            off += len + 1;
        }

        term_set_cursor_pos(((w.ws_col - (int)(buttons_width)) / 2) + 1, center_y + (int)line_count + 1);
        if (modal_props->exit_btn) {
            if (selected_button == 0) {
                printf("\033[47;30m %s \033[0m   %s ", 
                    modal_props->ok_btn ? modal_props->ok_btn : "OK",
                    modal_props->exit_btn);
            } else {
                printf(" %s   \033[47;30m %s \033[0m", 
                    modal_props->ok_btn ? modal_props->ok_btn : "OK",
                    modal_props->exit_btn);
            }
        } else {
            printf("\033[47;30m %s \033[0m",
                modal_props->ok_btn ? modal_props->ok_btn : "OK");
        }

        fflush(stdout);

        if (read(STDIN_FILENO, &c, 1) != 1) {
            continue;
        }

        if (c == '\x1b') {
            break;
        }

        // CTRL+C
        if (c == '\x3' && allow_exit) {
            return DISPLAY_EXIT;
        }

        if (c == '\n') {
            break;
        }
    }

    return DISPLAY_OK;
}