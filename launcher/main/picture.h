#pragma once

#include <stdint.h>

// Loads a JPEG or PNG file, makes it fit (never larger than it is), turns it the way the camera says, and puts it in the middle
// of these width x height RGB565 pixels, which are cleared first. Returns NULL, or in a few words why it can't be shown.
const char *picture_load(const char *path, uint16_t *pixels, int width, int height);
