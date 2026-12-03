#pragma once

#include "display/display.h"
#include "display/term_event.h"
#include "display/objects.h"
#include <stdbool.h>
#include <sys/ioctl.h>


#define BUTTON_NONE -1
#define BUTTON_OK 0
#define BUTTON_EXIT 1


#define MODAL_STICKY(TITLE, QUESTION, OK_BTN, EXIT_BTN, STICKY) \
    ((ModalProperties) { \
        .title = TITLE, \
        .question = QUESTION, \
        .ok_btn = OK_BTN, \
        .exit_btn = EXIT_BTN, \
        .sticky = STICKY \
    })

#define MODAL(TITLE, QUESTION, OK_BTN, EXIT_BTN) \
    ((ModalProperties) { \
        .title = TITLE, \
        .question = QUESTION, \
        .ok_btn = OK_BTN, \
        .exit_btn = EXIT_BTN, \
        .sticky = NULL \
    })



typedef struct ModalProperties_s {
    const char *title;
    const char *question;
    const char *ok_btn;
    const char *exit_btn;
    const char *sticky;
} ModalProperties;

typedef struct ModalContext_s ModalContext;



typedef struct Boundaries_s {
    int start_y;
    int end_y;
} Boundaries;

typedef Boundaries (*modal_render_fn_t)(ModalContext *ctx);

/** Return true to override default behaviour. */
typedef bool (*modal_handle_fn_t)(ModalContext *ctx, KeyEvent *event, char c);

/** Return a string to prevent confirm and show an error. NULL to accept. */
typedef const char *(*modal_confirm_fn_t)(ModalContext *ctx);

typedef struct ModalOps_s {
    void *data;
    modal_render_fn_t render;
    modal_handle_fn_t handle;
    modal_confirm_fn_t confirm;
} ModalOps;


typedef struct ModalContext_s {
    struct winsize win_size;
    struct winsize prev_size;
    bool loop;

    Coords mouse;
    
    ModalOps ops;
    bool allow_exit;
    int selected_button;
    int hovering_button;
    const char *error_message;
    double last_error;


    const char *question_str;
    const char *ok_btn_str;
    const char *exit_btn_str;

    const char *title;
    size_t title_len;

    const char *sticky_lines;
    size_t sticky_lines_count;

    size_t question_len;
    size_t ok_len;
    size_t exit_len;
} ModalContext;


ModalResult execute_modal(
    ModalProperties modal_props,
    ModalOps ops
);


