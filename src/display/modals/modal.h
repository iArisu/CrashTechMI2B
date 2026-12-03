#pragma once

#include "display/display.h"
#include "display/term_event.h"
#include "display/objects.h"
#include <stdbool.h>
#include <sys/ioctl.h>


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


typedef enum Button_e {
    BTN_NONE = -1, 
    BTN_OK = 0, 
    BTN_EXIT = 1
} ButtonId;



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

typedef bool (*modal_should_render_fn_t)(ModalContext *ctx, void *instance);
typedef Boundaries (*modal_render_fn_t)(ModalContext *ctx, void *instance);

/** Return true to override default behaviour. */
typedef bool (*modal_handle_fn_t)(ModalContext *ctx, void *instance, KeyEvent *event, char c);

/** Return true to prevent confirm, false to cancel (usefull if you called modal_set_error). */
typedef bool (*modal_confirm_fn_t)(ModalContext *ctx, void *instance);

typedef struct ModalOps_s {
    modal_should_render_fn_t should_render;
    modal_render_fn_t render;
    modal_handle_fn_t handle;
    modal_confirm_fn_t confirm;
} ModalOps;

typedef struct VisualText_s {
    const char *text;
    int len;
} VisualText;

typedef struct ModalContext_s {
    struct winsize win_size;
    bool loop;

    Coords mouse;
    
    void *instance;
    
    bool allow_exit;
    ButtonId selected_button;
    ButtonId hovering_button;
    double last_error;

    VisualText title_text;
    
    VisualText question_text;
    VisualText ok_btn_text;
    VisualText exit_btn_text;
    VisualText error_text;

    const char *sticky_lines;
    size_t sticky_lines_count;
} ModalContext;


ModalResult execute_modal(
    ModalProperties modal_props,
    ModalOps ops,
    void *instance
);


void modal_set_error(ModalContext *ctx, const char *error_message);