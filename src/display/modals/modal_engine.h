#pragma once

#include "display/term.h"
#include "display/objects.h"
#include <sys/ioctl.h>


#define DEFAULT_BUTTONS .ok = "Suivant", .exit = "Quitter"


/**
 * Represents a modal's button.
 */
typedef enum Button_e {
    BTN_NONE,
    BTN_OK,
    BTN_EXIT
} ButtonId;


typedef enum ModalResult_e {
    ACTION_OK,
    ACTION_EXIT,
} ModalResult;


typedef struct ModalProperties_s {
    const char *title;
    const char *question;
    const char *ok;
    const char *exit;
    const char *sticky;
} ModalProperties;

typedef struct ModalContext_s ModalContext;



typedef struct Boundaries_s {
    int start_y;
    int end_y;
} Boundaries;

/** Return true if the modal should be rendered. */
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


void modal_set_error(ModalContext *ctx, const char *error_message);