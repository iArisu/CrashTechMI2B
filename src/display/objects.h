#pragma once

#include <stdbool.h>
#include <stdio.h>

typedef struct Coords_s {
    int x;
    int y;
} Coords;


typedef struct Rect_s {
    int x;
    int y;
    int width;
    int height;
} Rect;


typedef struct VisualText_s {
    const char *text;
    int len;
} VisualText;

bool coords_in_rect(const Coords *coords, const Rect *rect);


/**
 * Constructs a Rect.
 */
Rect rect(int x, int y, int width, int height);


/**
 * Constructs a VisualText, accepts NULL and maps strlen(NULL) to 0.
 */
VisualText vtext(const char *text);

/**
 * Draws the text at the given coords.
 * 
 * 'ansi_fmt' will be prepended to the text.
 * Can be used to draw fancy strings!
 *
 * Text will be printed to 'fmt'.
 */
void visual_text_draw_to(const VisualText *text, const Rect *at, const char *ansi_fmt, FILE *fmt);
void visual_text_draw(const VisualText *text, const Rect *at, const char *ansi_fmt);