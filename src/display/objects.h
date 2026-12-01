#include <stdlib.h>
#include <stdbool.h>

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

bool coords_in_rect(Coords coords, Rect rect);