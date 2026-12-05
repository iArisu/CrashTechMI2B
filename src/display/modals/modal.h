#pragma once

#include "display/display.h"
#include "display/term_event.h"
#include "display/objects.h"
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

/**
 * Represents a modal's button.
 */
typedef enum Button_e {
    BTN_NONE = -1,
    BTN_OK = 0,
    BTN_EXIT = 1
} ButtonId;

/**
 * Represent's the modal state.
 * opaque.
 */
typedef struct ModalContextInternal_s ModalContextInternal;


typedef enum ModalResult_e {
    ACTION_OK = 1,
    ACTION_EXIT = 2,
} ModalResult;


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

typedef bool (*modal_should_render_fn_t)(void *instance, const struct winsize *win_size, const Coords *mouse);
typedef Boundaries (*modal_render_fn_t)(void *instance, const struct winsize *win_size, const Coords *mouse);

/** Return true to override default behavior. */
typedef bool (*modal_handle_fn_t)(void *instance, const KeyEvent *event, ModalContext *ctx);

/** Return true to prevent confirm, false to cancel (useful if you called modal_set_error). */
typedef bool (*modal_confirm_fn_t)(void *instance, ModalContext *ctx);

typedef struct ModalOps_s {
    void *instance;
    modal_should_render_fn_t should_render;
    modal_render_fn_t render;
    modal_handle_fn_t handle;
    modal_confirm_fn_t confirm;
} ModalOps;




ModalResult execute_modal(
    const ModalProperties *props,
    const ModalOps *ops
);


void modal_get_mouse(const ModalContext *ctx, Coords *coords_out);
void modal_get_win_size(const ModalContext *ctx, struct winsize *win_size_out);
void modal_set_error(ModalContext *ctx, const char *error_message);