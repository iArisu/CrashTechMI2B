#include "objects.h"

bool coords_in_rect(Coords coords, Rect rect) {
    return coords.y >= rect.y 
        && coords.y < rect.y + rect.height
        && coords.x >= rect.x
        && coords.x < rect.x + rect.width;
}