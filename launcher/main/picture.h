#pragma once

#include <stdint.h>

// Loads a JPEG or PNG file, makes it fit (never larger than it is), turns it the way the camera says, and puts it in the middle
// of these width x height RGB565 pixels, which are cleared first. Returns NULL, or in a few words why it can't be shown.
// shown_width, shown_height: how much of them the picture takes.
const char *picture_load(const char *path, uint16_t *pixels, int width, int height, int *shown_width, int *shown_height);

// Fills out (width x height) with a part of the picture that picture_load() put in the middle of from (2 * width x 2 * height),
// as if the picture were total_width x total_height. x, y: where the part starts; corrected when it passes the picture's edge.
void picture_window(const uint16_t *from, int from_width, int from_height, int total_width, int total_height,
                    uint16_t *out, int width, int height, int *x, int *y);
