// ZX Spectrum 48K and 128K, written for this firmware.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Plain C with no ESP-IDF calls, so that tools/tests/zx can run it on a PC. The sources are in README.md.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ZX_WIDTH    320 // 256 x 192 with 32 of border at the sides and 24 above and below
#define ZX_HEIGHT   240
#define ZX_ROM_SIZE 0x4000
#define ZX_RAM_SIZE 0x20000

enum {ZX_48K, ZX_128K};

// The Kempston interface's bits. Fire 2 is not in the original; a few newer games know it
enum
{
    ZX_JOY_RIGHT = 1,
    ZX_JOY_LEFT = 2,
    ZX_JOY_DOWN = 4,
    ZX_JOY_UP = 8,
    ZX_JOY_FIRE = 16,
};

// Keys as (half row << 3) | bit: the half rows in the order of address lines A8 to A15, bit 0 at the outer edge
#define ZX_KEY(row, bit) ((row) << 3 | (bit))
enum
{
    ZX_KEY_SHIFT = ZX_KEY(0, 0),
    ZX_KEY_ENTER = ZX_KEY(6, 0),
    ZX_KEY_SPACE = ZX_KEY(7, 0),
    ZX_KEY_SYMBOL = ZX_KEY(7, 1),
};
int zx_key_of(char c); // '0' to '9', 'A' to 'Z', ' '; -1 for others

bool zx_init(int sample_rate);
void zx_free(void);
// The ROMs are copied. 48K: one of 16 KB. 128K: the editor, then 48K BASIC
void zx_set_rom(int model, int which, const uint8_t *data);
void zx_reset(int model);
int zx_model(void);

typedef enum {ZX_FILE_UNKNOWN, ZX_FILE_SNA, ZX_FILE_Z80, ZX_FILE_TAP, ZX_FILE_TZX} zx_file_t;
zx_file_t zx_file_type(const uint8_t *data, size_t size, const char *extension); // By what is in it, then by name
int zx_snapshot_model(zx_file_t type, const uint8_t *data, size_t size); // -1: not a machine this emulator has
bool zx_snapshot_load(zx_file_t type, const uint8_t *data, size_t size); // Resets to the right machine first

// Takes over `data` (from malloc). Standard blocks load at once through the ROM, others as fast as frames can be run
bool zx_tape_insert(zx_file_t type, uint8_t *data, size_t size);
void zx_tape_rewind(void);
bool zx_tape_inserted(void);
bool zx_tape_playing(void); // A program is listening to it: nothing to see or hear, so hurry
const char *zx_tape_problem(void); // A block this emulator does not know, or NULL. Asking clears it
void zx_autoload(void);     // Types what loads a tape. Call it right after a reset
bool zx_autoload_busy(void);

void zx_keys_release(void);
void zx_key(int key, bool down);
void zx_joystick(int buttons);

// One picture, 1/50 s. pixels: ZX_WIDTH x ZX_HEIGHT colour numbers 0-15, or NULL to leave it out
void zx_run_frame(uint8_t *pixels);
int zx_audio(int16_t *out, int max);
void zx_set_tape_sound(bool on);
const uint8_t *zx_font(void); // The ROM's letters from the space on, 8 bytes each
extern const uint8_t zx_colours[16][3];

size_t zx_state_size(void);
void zx_state_save(uint8_t *out);
bool zx_state_load(const uint8_t *in, size_t size);
