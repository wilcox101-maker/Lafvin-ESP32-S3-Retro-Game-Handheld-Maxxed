// Runs an Ultimate Pinball table (the user's own EXE and BNK files) on the x86 interpreter, with a small
// stand-in for the Windows functions the tables call. All 40 tables import the same functions.
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define WINPIN_RATE 22050
#define WINPIN_FPS 60

typedef struct
{
    int width, height, pitch;
    const uint8_t *pixels;         // 8 bits a pixel
    const uint32_t *palette;       // 0x00RRGGBB
    int palette_changes;
} winpin_screen_t;

// `mem_size` bytes hold the program, its heap and its stacks. Returns false and sets winpin_error().
bool winpin_open(const char *folder, const char *exe, uint32_t mem_size);
void winpin_close(void);
const char *winpin_error(void);
// Runs up to the next screen refresh. False when the program ended or failed.
bool winpin_frame(void);
const winpin_screen_t *winpin_screen(void);
void winpin_audio(int16_t *stereo, int frames);
// DirectInput scan codes
void winpin_key(int scancode, bool down);
// String settings the table reads from the registry; set before winpin_open's first frame
void winpin_setting(const char *name, const char *value);

typedef struct
{
    uint32_t heap_used, heap_peak;
    uint64_t instructions;
    uint32_t file_bytes;
} winpin_stats_t;
winpin_stats_t winpin_stats(void);
extern bool winpin_trace;
