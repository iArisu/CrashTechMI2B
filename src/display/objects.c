#include "objects.h"

#include <stdio.h>

#include "../utils/util.h"
#include "display/term.h"
#include "display/ansi_codes.h"


/* ========= PUBLIC IMPLEMENTATION ========= */

bool coords_in_rect(const Coords *coords, const Rect *rect) {
    if (coords == NULL || rect == NULL) return false;

    return coords->y >= rect->y
        && coords->y < rect->y + rect->height
        && coords->x >= rect->x
        && coords->x < rect->x + rect->width;
}


Rect rect(const int x, const int y, const int width, const int height) {
    return (Rect) { .x = x, .y = y, .width = width, .height = height };
}

VisualText vtext(const char *text) {
    return (VisualText){ .text = text, .len = text ? (int)visible_line_len(text) : 0 };
}

void visual_text_draw(const VisualText *text, const Rect *at, const char *ansi_fmt) {
    visual_text_draw_to(text, at, ansi_fmt, stdout);
}

void visual_text_draw_to(const VisualText *text, const Rect *at, const char *ansi_fmt, FILE *fmt) {
    if (text == NULL || text->text == NULL) return;
    if (at == NULL || fmt == NULL) return;

    term_set_cursor_pos(at->x, at->y);
    fprintf(fmt, "%s %s " ANSI_RESET, ansi_fmt, text->text);
}