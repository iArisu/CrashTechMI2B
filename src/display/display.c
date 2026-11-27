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


#define HIGHLIGHT "\033[47;30m"
#define BOLD_RED "\033[1;31m"
#define RESET "\033[0m"


DisplayResult draw_ui_base(
    Display *display,
    ModalProperties *modal_props,
    struct winsize w,
    int content_start_y,
    int content_end_y,
    int selected_button
);

int fetch_and_handle_magic_sequence(
    char *key,
    int *selected_button
);

bool open_display(Display *out) {
    if (out == NULL) {
        return false;
    }

    if (out->is_open) {
        return true;
    }

    term_set_rawmode(&out->original);

    term_enter_alt_screen();

    term_clear_screen();
    
    term_hide_cursor();
    
    term_enable_mouse_tracking();
    term_enable_sgr_mode();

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

    term_disable_mouse_tracking();
    term_disable_sgr_mode();

    term_exit_alt_screen();
    fflush(stdout);

    term_clear_rawmode(&display->original);
    display->is_open = false;
    return true;
}


DisplayResult draw_ui_base(
    Display *display,
    ModalProperties *modal_props,
    struct winsize w,
    int content_start_y,
    int content_end_y,
    int selected_button
) {
    if (display == NULL) return DISPLAY_FAILURE;
    if (modal_props == NULL) return DISPLAY_FAILURE;

    bool allow_exit = modal_props->exit_btn != NULL;

    const char *exit_btn_str = modal_props->exit_btn ? modal_props->exit_btn : "";
    const char *ok_btn_str = modal_props->ok_btn ? modal_props->ok_btn : "OK";

    size_t title_len = modal_props->title ? strlen(modal_props->title) : 0;


    /* selected_button : 0 = ok, 1 = exit */

    // ansi starts coords at 1
    // we center the field
    int title_x = ((w.ws_col - (int)(title_len + 2/*" %s "*/)) / 2) + 1;
    int title_y = content_start_y-2;

    int buttons_width = 
        (modal_props->exit_btn ? ((int)strlen(modal_props->exit_btn) + 2 /* padding */) : 0)
        + (int)strlen(modal_props->ok_btn ? modal_props->ok_btn : "OK") + 2 /* padding */
        + 2; /* separator */

    int buttons_x = ((w.ws_col - (int)(buttons_width)) / 2) + 1;
    int buttons_y = content_end_y+2;

    term_clear_screen();

    if (modal_props->title) {
        term_set_cursor_pos(title_x, title_y);
        printf(HIGHLIGHT " %s " RESET, modal_props->title);
    }

    term_set_cursor_pos(buttons_x, buttons_y);
    printf("%s %s %s  %s %s %s",
        (selected_button == 0 || !allow_exit) ? HIGHLIGHT : RESET,
        ok_btn_str,
        RESET,
        (selected_button == 1 && allow_exit) ? HIGHLIGHT : RESET,
        exit_btn_str,
        RESET
    );
    fflush(stdout);

    return DISPLAY_OK;
}


/**
 * Returns 0 if the key was handled / no key was typed.
 * 1 if there is a key to handle.
 * 2 : ARROW UP
 * 3 : ARROW DOWN
 * 4 : ARROW LEFT
 * 5 : ARROW RIGHT
 */
int fetch_and_handle_magic_sequence(
    char *key,
    int *selected_button
) {
    if (key == NULL) {
        return 0;
    }

    char c;

    if (read(STDIN_FILENO, &c, 1) != 1) {
        return 0;
    }

    if (c == '\033') {
        char seq[2];

        if (read(STDIN_FILENO, &seq[0], 1) == 1 &&
            read(STDIN_FILENO, &seq[1], 1) == 1) {
            if (seq[0] == '[') {
                switch (seq[1]) {
                    case 'A': return 2; // up
                    case 'B': return 3; // down
                    case 'C': *selected_button = (*selected_button + 1) % 2; return 4; // left
                    case 'D': *selected_button = (*selected_button + 1) % 2; return 5; // right
                    case '<': {
                        // SGR : \033[<Cb;Cx;CyM

                        break;
                    }
                }
            }
        }

        return 0;
    }

    *key = c;
    return 1;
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

        int error_x = ((w.ws_col - (int)(error_len + 2/*" %s "*/)) / 2) + 1;
        int error_y = field_y+1;

        int question_x = ((w.ws_col - (int)(question_len + 2/*" %s "*/)) / 2) + 1;
        int question_y = field_y+3;


        if (error_message) {
            if (get_time_millis() - last_error > 1500) { // show errors during 1.5s
                error_message = NULL;
            }
        }

        draw_ui_base(
            display, 
            modal_props, 
            w, 
            field_y, 
            question_y, 
            selected_button
        );
        
        term_set_cursor_pos(field_x, field_y);
        printf("> %s <", id);

        if (error_message) {
            term_set_cursor_pos(error_x, error_y);
            printf(BOLD_RED " %s " RESET, error_message);
        }

        if (question) {
            term_set_cursor_pos(question_x, question_y);
            printf(HIGHLIGHT " %s " RESET, question);
        }

        fflush(stdout);

        if (fetch_and_handle_magic_sequence(&c, &selected_button) != 1) {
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
    }

    if (allow_exit && selected_button == 1) {
        free(id);
        return DISPLAY_EXIT;
    }
    *out = id;
    return DISPLAY_OK;
}



DisplayResult ask_choice(
    Display *display,
    ModalProperties *modal_props,
    const char *question,
    const char * const*choices,
    size_t choices_len,
    const char *error_message,
    size_t start_choice,
    size_t *out_idx
) {
    if (display == NULL) return DISPLAY_FAILURE;
    if (modal_props == NULL) return DISPLAY_FAILURE;
    if (choices == NULL) return DISPLAY_FAILURE;
    if (choices_len == 0) return DISPLAY_FAILURE;
    if (out_idx == NULL) return DISPLAY_FAILURE;

    bool allow_exit = modal_props->exit_btn != NULL;

    size_t question_len = question ? strlen(question) : 0;

    size_t choice = start_choice < choices_len ? start_choice : 0;
    
    double last_error = error_message ? get_time_millis() : 0;

    int selected_button = 0; /* 0 = ok, 1 = exit */

    char c;
    while (1) {
        struct winsize w;
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);

        size_t error_len = error_message ? strlen(error_message) : 0;

        // ansi starts coords at 1
        // we center the field
        //int field_x = ((w.ws_col - (int)choices_len) / 2) + 1;
        int field_y = ((w.ws_row - (int)choices_len) / 2) + 1;

        int end_y = field_y + (int)choices_len;

        int error_x = ((w.ws_col - (int)(error_len + 2/*" %s "*/)) / 2) + 1;
        int error_y = end_y+1;

        int question_x = ((w.ws_col - (int)(question_len + 2/*" %s "*/)) / 2) + 1;
        int question_y = end_y+3;


        if (error_message) {
            if (get_time_millis() - last_error > 1500) { // show errors during 1.5s
                error_message = NULL;
            }
        }

        draw_ui_base(
            display, 
            modal_props, 
            w, 
            field_y, 
            question_y, 
            selected_button
        );
        
        for (size_t i = 0; i < choices_len; i++) {
            term_set_cursor_pos(
                ((w.ws_col - ((int)strlen(choices[i]) + 4)) / 2) + 1, 
                field_y + (int)i
            );
            printf("%s> %s <%s", i == choice ? HIGHLIGHT : RESET, choices[i], RESET);
        }

        if (error_message) {
            term_set_cursor_pos(error_x, error_y);
            printf(BOLD_RED " %s " RESET, error_message);
        }

        if (question) {
            term_set_cursor_pos(question_x, question_y);
            printf(HIGHLIGHT " %s " RESET, question);
        }

        fflush(stdout);


        int r = fetch_and_handle_magic_sequence(&c, &selected_button);
        if (r == 0) continue; 
        if (r == 1) {
            // CTRL+C
            if (c == '\x3' && allow_exit) {
                return DISPLAY_EXIT;
            }

            if (c == '\n') {            
                break;
            }
        }
        if (r == 2) { // arrow up
            if (choice > 0) {
                choice--;
            } else {
                error_message = "Vous êtes au bout.";
                last_error = get_time_millis();
            }
        }
        if (r == 3) { // arrow down
            if (choice < choices_len - 1) {
                choice++;
            } else {
                error_message = "Vous êtes au bout.";
                last_error = get_time_millis();
            }
        }
    }

    if (allow_exit && selected_button == 1) {
        return DISPLAY_EXIT;
    }

    *out_idx = choice;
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

    bool allow_exit = modal_props->exit_btn != NULL;

    size_t line_count = count_lines(message);
    
    int selected_button = 0; // 0 = ok, 1 = exit

    char c;
    while (read(STDIN_FILENO, &c, 1) == 1) continue;

    while (1) {
        struct winsize w;
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);


        // ansi starts coords at 1
        // we center the field
        int center_y = ((w.ws_row - (int)line_count) / 2) + 1;

        draw_ui_base(display, modal_props, w, center_y, center_y + (int)line_count, selected_button);

        size_t off = 0;
        for (size_t i = 0; i < line_count; i++) {
            size_t len = line_len(&message[off]);
            int center_x = ((w.ws_col - (int)len) / 2) + 1;
            term_set_cursor_pos(center_x, center_y + (int)i);
            printf("%.*s", (int)len, &message[off]);
            off += len + 1;
        }

        fflush(stdout);

        if (fetch_and_handle_magic_sequence(&c, &selected_button) != 1) {
            continue;
        }

        // CTRL+C
        if (c == '\x3' && allow_exit) {
            return DISPLAY_EXIT;
        }

        if (c == '\n') {
            break;
        }
    }

    if (allow_exit && selected_button == 1) {
        return DISPLAY_EXIT;
    }

    return DISPLAY_OK;
}