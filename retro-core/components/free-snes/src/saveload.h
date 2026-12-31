#pragma once
#include <stddef.h>
#include <stdint.h>

typedef void SaveLoadFunc(void *ctx, void *data, size_t data_size);

#define SL(x) func(ctx, &x, sizeof(x))

/* LAFVIN kit: SAVES MUST SURVIVE AN UPDATE. Every part of a save is a piece of a
 * struct, so a new field in the wrong place, or one before the piece that moves
 * its padding, makes every save people have useless (ReMaxxed 1.0.20 wrote 2
 * bytes more than the test versions before it that way). Beside every such piece
 * stands SAVED_BYTES(its size, its size in 1.0.20), and the build stops where the
 * two differ: move the new field out of the saved piece, or teach snes_core_load
 * the old format. A field changed without a change of size isn't noticed here:
 * tools/tests/snes/check.c loads a save written by an older version for that. */
#define SAVED_BYTES(size, bytes) \
  _Static_assert((size) == (bytes), "the saves people have would not load any more: see saveload.h")

/* Two bytes without a meaning in the sound chip's part. The test versions before
 * 1.0.20 wrote saves without them, and snes_core_load takes those too. */
extern uint8_t saved_padding[2];
