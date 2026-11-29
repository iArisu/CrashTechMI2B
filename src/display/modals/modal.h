#pragma once

#include "display/display.h"
#include "display/term_event.h"
#include <stdbool.h>
#include <sys/ioctl.h>


#define BUTTON_NONE -1
#define BUTTON_OK 0
#define BUTTON_EXIT 1


#define MODAL_STICKY(TITLE, OK_BTN, EXIT_BTN, STICKY) \
    ((ModalProperties) { \
        .title = TITLE, \
        .ok_btn = OK_BTN, \
        .exit_btn = EXIT_BTN, \
        .sticky = STICKY \
    })

#define MODAL(TITLE, OK_BTN, EXIT_BTN) \
    ((ModalProperties) { \
        .title = TITLE, \
        .ok_btn = OK_BTN, \
        .exit_btn = EXIT_BTN, \
        .sticky = NULL \
    })


typedef struct ModalProperties_s {
    const char *title;
    const char *ok_btn;
    const char *exit_btn;
    const char *sticky;
} ModalProperties;


typedef struct ModalContext_s {
    ModalProperties *modal_props;
    struct winsize win_size;
    bool loop;

    int mouse_x;
    int mouse_y;
    
    void *data;
    bool allow_exit;
    int selected_button;
    int hovering_button;
    const char *error_message;
    double last_error;
} ModalContext;

typedef struct Boundaries_s {
    int start_y;
    int end_y;
} Boundaries;

typedef Boundaries (*render_modal_fn_t)(ModalContext *ctx);

/**
 * Return true to override default behaviour.
 */
typedef bool (*handle_modal_fn_t)(ModalContext *ctx, KeyEvent *event, char c);

ModalResult execute_modal(
    ModalProperties *modal_props,
    void *data,
    const char *initial_error,
    render_modal_fn_t render_modal_fn,
    handle_modal_fn_t handle_modal_fn
);


