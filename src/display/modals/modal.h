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

typedef struct ModalContext_s ModalContext;


typedef struct Rect_s {
    int x;
    int y;
    int width;
    int height;
} Rect;

typedef struct Boundaries_s {
    int start_y;
    int end_y;
} Boundaries;

typedef Boundaries (*modal_render_fn_t)(ModalContext *ctx);

/** Return true to override default behaviour. */
typedef bool (*modal_handle_fn_t)(ModalContext *ctx, KeyEvent *event, char c);

/** Return a string to prevent confirm and show an error. NULL to accept. */
typedef char *(*modal_confirm_fn_t)(ModalContext *ctx);

typedef struct ModalOps_s {
    void *data;
    modal_render_fn_t render;
    modal_handle_fn_t handle;
    modal_confirm_fn_t conirm;
} ModalOps;


typedef struct ModalContext_s {
    ModalProperties modal_props;
    struct winsize win_size;
    bool loop;

    int mouse_x;
    int mouse_y;
    
    ModalOps ops;
    bool allow_exit;
    int selected_button;
    int hovering_button;
    const char *error_message;
    double last_error;
} ModalContext;


ModalResult execute_modal(
    ModalProperties modal_props,
    ModalOps ops
);


