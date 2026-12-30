#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Decodes a baseline JPEG in memory straight to RGB565. No retro-go calls in here (tools/tests/test_avi.c).

#define JPEGFRAME_WORK_SIZE (10 * 1024) // working memory for one decoder, best in fast RAM. 9,624 bytes are used

void jpegframe_init(void); // makes the colour tables, call it once before anything else
// pixels: where the picture's top left corner goes, stride in pixels. Fails if the picture is larger than the space.
// Safe to call from two tasks at once, each with its own working memory.
bool jpegframe_decode(const uint8_t *data, size_t size, void *work, uint16_t *pixels, int stride, int max_width, int max_height);
