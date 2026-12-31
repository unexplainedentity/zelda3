// What a room's background shows at a place, in a word (docs/ARTWORK_NAMES.md). Reads game memory only.
#pragma once
#include <stdbool.h>

// x, y: in the world. floor: 1 the lower level. "Statue" and so on, "Wall", or NULL if it isn't known, or outdoors.
const char *Artwork_Name(int x, int y, int floor);
// A dark room with no torch lit and no lamp: the screen is black, and what Artwork_Name tells mustn't be said.
bool Artwork_TooDark(void);
