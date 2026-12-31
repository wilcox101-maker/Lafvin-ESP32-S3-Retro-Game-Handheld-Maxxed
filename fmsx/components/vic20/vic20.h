// Commodore VIC-20, written for this firmware.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Plain C with no ESP-IDF calls, so that tools/tests/vic20 can run it on a PC. The sources are in README.md.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define VIC_WIDTH  212 // The usual picture is 176 x 184 with border around it; its points are wider than high
#define VIC_HEIGHT 240
#define VIC_TALL   256 // For the few games whose own picture is higher than that

enum {VIC_ROM_BASIC, VIC_ROM_KERNAL, VIC_ROM_CHARS, VIC_ROM_COUNT};
enum {VIC_PAL, VIC_NTSC};

// Memory expansions: one bit for each block
enum
{
    VIC_RAM_3K = 1,  // 0400h
    VIC_RAM_8K = 2,  // 2000h
    VIC_RAM_16K = 6, // to 5FFFh
    VIC_RAM_24K = 14, // to 7FFFh
};

enum {VIC_JOY_UP = 1, VIC_JOY_DOWN = 2, VIC_JOY_LEFT = 4, VIC_JOY_RIGHT = 8, VIC_JOY_FIRE = 16};

// Keys as (bit of port B << 3) | bit of port A, as the KERNAL reads them
#define VIC_KEY(column, row) ((column) << 3 | (row))
enum
{
    VIC_KEY_DEL = VIC_KEY(0, 7),
    VIC_KEY_RETURN = VIC_KEY(1, 7),
    VIC_KEY_CTRL = VIC_KEY(2, 0),
    VIC_KEY_RIGHT = VIC_KEY(2, 7),
    VIC_KEY_STOP = VIC_KEY(3, 0),
    VIC_KEY_SHIFT = VIC_KEY(3, 1),
    VIC_KEY_DOWN = VIC_KEY(3, 7),
    VIC_KEY_SPACE = VIC_KEY(4, 0),
    VIC_KEY_RSHIFT = VIC_KEY(4, 6),
    VIC_KEY_F1 = VIC_KEY(4, 7),
    VIC_KEY_CBM = VIC_KEY(5, 0),
    VIC_KEY_F3 = VIC_KEY(5, 7),
    VIC_KEY_F5 = VIC_KEY(6, 7),
    VIC_KEY_HOME = VIC_KEY(7, 6),
    VIC_KEY_F7 = VIC_KEY(7, 7),
    VIC_KEY_RESTORE = 64, // Not in the matrix: an interrupt of its own
};
int vic_key_of(char c); // Letters, digits and signs; '\\' is the pound, '_' the left arrow; -1 for others

bool vic_init(int sample_rate);
void vic_free(void);
bool vic_set_rom(int which, const uint8_t *data, size_t size); // 8 KB, 8 KB, 4 KB; copied
bool vic_have_roms(void);
int vic_rom_standard(void); // What the KERNAL was made for: VIC_PAL or VIC_NTSC
void vic_reset(int standard, int ram);
int vic_standard(void);
int vic_ram(void);

typedef enum {VIC_FILE_UNKNOWN, VIC_FILE_PRG, VIC_FILE_CART, VIC_FILE_D64, VIC_FILE_TAP, VIC_FILE_T64} vic_file_t;
vic_file_t vic_file_type(const uint8_t *data, size_t size, const char *extension);
int vic_file_ram(vic_file_t type, const uint8_t *data, size_t size); // The memory a program was made for; -1: cannot tell
// Call these after vic_reset(). A cartridge is copied; several may follow each other, one for each block
bool vic_insert_cart(const uint8_t *data, size_t size, const char *extension);
bool vic_start_program(vic_file_t type, const uint8_t *data, size_t size); // Copied; runs once BASIC is ready
bool vic_insert_disk(uint8_t *data, size_t size);                         // Takes over `data` (from malloc)
bool vic_start_disk(void);                                                // The first program on it
bool vic_insert_tape(uint8_t *data, size_t size);                         // Takes over `data`
void vic_start_tape(void);                                                // LOAD, then RUN
void vic_rewind_tape(void);
bool vic_has_tape(void);
bool vic_tape_running(void); // Nothing to see or hear, so hurry
bool vic_starting(void);     // BASIC is not ready yet for the program

void vic_keys_release(void);
void vic_key(int key, bool down);
void vic_joystick(int buttons);

// How many lines the next picture has: VIC_HEIGHT, or VIC_TALL while a game shows more characters than fit
int vic_height(void);

// One picture. pixels: VIC_WIDTH x vic_height() colour numbers 0-15, aligned to 4, or NULL to leave it out
void vic_run_frame(uint8_t *pixels);
int vic_frame_rate(void);
int vic_audio(int16_t *out, int max);
extern const uint8_t vic_colours[16][3];
const uint8_t *vic_font(void); // The character ROM: 8 bytes for each screen code

size_t vic_state_size(void);
void vic_state_save(uint8_t *out);
bool vic_state_load(const uint8_t *in, size_t size);
