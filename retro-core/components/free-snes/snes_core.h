// What the app sees of the SNES core
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SNES_CORE_WIDTH 256
#define SNES_CORE_HEIGHT 224
#define SNES_CORE_ROWS 240 // the picture buffer must have this many rows

// The order of the bits in the console's own pad register
enum
{
    SNES_PAD_B = 1 << 0,
    SNES_PAD_Y = 1 << 1,
    SNES_PAD_SELECT = 1 << 2,
    SNES_PAD_START = 1 << 3,
    SNES_PAD_UP = 1 << 4,
    SNES_PAD_DOWN = 1 << 5,
    SNES_PAD_LEFT = 1 << 6,
    SNES_PAD_RIGHT = 1 << 7,
    SNES_PAD_A = 1 << 8,
    SNES_PAD_X = 1 << 9,
    SNES_PAD_L = 1 << 10,
    SNES_PAD_R = 1 << 11,
};

// The app gives cleared memory, fast if there is some left: the picture memory goes there
void *snes_core_fast_memory(size_t size);

// The core keeps the ROM where it is. Returns NULL, or the reason why the game can't run.
const char *snes_core_start(uint8_t *rom, size_t size);
bool snes_core_is_pal(void);
void snes_core_reset(bool hard);

// One frame. Without draw the picture stays as it is and only the time passes. The picture is ready when "finished" says
// so (below), at the latest after snes_core_finish.
void snes_core_frame(uint16_t *picture, int buttons, bool draw);
// The frame's sound: call it once after every frame, also when it is not played. The sound chip makes this many samples
// a frame; for another number some are left out or doubled, which is heard.
#define SNES_CORE_SAMPLES_NTSC 534
#define SNES_CORE_SAMPLES_PAL 640
void snes_core_sound(int16_t *stereo, int samples);

// The sound processor can run on another CPU core: wake is called every few lines, and the task it wakes calls
// snes_core_help until that returns false. The result is the same as without a helper.
void snes_core_set_helper(void (*wake)(void));
bool snes_core_help(void);

// So can the drawing: wake is called every few lines of a drawn frame, and the task it wakes calls snes_core_draw until
// that returns false. "finished" is called once for each picture and in their order, by whoever finished it, that task
// or the one that calls snes_core_frame. Up to three pictures may be on their way, each in its own memory. The pictures
// are the same as without a task (wake NULL).
void snes_core_set_drawer(void (*wake)(void), void (*finished)(uint16_t *picture));
bool snes_core_draw(void);
int snes_core_unfinished(void); // pictures begun and not finished yet
void snes_core_finish(void);    // finishes them now

bool snes_core_save(const char *filename);
bool snes_core_load(const char *filename);
