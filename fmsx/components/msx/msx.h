// MSX and MSX2 computer, written for this firmware.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Plain C with no ESP-IDF calls, so that tools/tests/msx can run it on a PC. The sources are in README.md.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MSX_CLOCK       3579545
#define MSX_LINE_CYCLES 228
#define MSX_WIDTH       256
#define MSX_HEIGHT      228 // 212 lines and 8 of border above and below
#define MSX_VRAM_SIZE   0x20000
#define MSX_RAM_SIZE    0x20000

enum // msx_t.pad, one byte for each joystick port: 1 = pressed, in the order of the port's pins
{
    MSX_PAD_UP = 1,
    MSX_PAD_DOWN = 2,
    MSX_PAD_LEFT = 4,
    MSX_PAD_RIGHT = 8,
    MSX_PAD_A = 16,
    MSX_PAD_B = 32,
};

// Keys as (row << 4) | bit of the keyboard matrix, international layout (MSX2 Technical Handbook, figure 5.17)
enum
{
    MSX_KEY_0 = 0x00, // to 0x07 for the 7
    MSX_KEY_8 = 0x10,
    MSX_KEY_9,
    MSX_KEY_MINUS,
    MSX_KEY_EQUALS,
    MSX_KEY_BACKSLASH,
    MSX_KEY_BRACKET_LEFT,
    MSX_KEY_BRACKET_RIGHT,
    MSX_KEY_SEMICOLON,
    MSX_KEY_QUOTE = 0x20,
    MSX_KEY_BACKQUOTE,
    MSX_KEY_COMMA,
    MSX_KEY_PERIOD,
    MSX_KEY_SLASH,
    MSX_KEY_DEAD,
    MSX_KEY_A, // to Z, without gaps in the numbering of rows
    MSX_KEY_SHIFT = 0x60,
    MSX_KEY_CTRL,
    MSX_KEY_GRAPH,
    MSX_KEY_CAPS,
    MSX_KEY_CODE,
    MSX_KEY_F1,
    MSX_KEY_F2,
    MSX_KEY_F3,
    MSX_KEY_F4 = 0x70,
    MSX_KEY_F5,
    MSX_KEY_ESC,
    MSX_KEY_TAB,
    MSX_KEY_STOP,
    MSX_KEY_BS,
    MSX_KEY_SELECT,
    MSX_KEY_RETURN,
    MSX_KEY_SPACE = 0x80,
    MSX_KEY_HOME,
    MSX_KEY_INS,
    MSX_KEY_DEL,
    MSX_KEY_LEFT,
    MSX_KEY_UP,
    MSX_KEY_DOWN,
    MSX_KEY_RIGHT,
};
#define MSX_KEY_LETTER(c) ((((MSX_KEY_A & 7) + (c) - 'A') & 7) | ((2 + (((MSX_KEY_A & 7) + (c) - 'A') >> 3)) << 4))

typedef enum
{
    MSX_MAPPER_AUTO,
    MSX_MAPPER_PLAIN,
    MSX_MAPPER_KONAMI,
    MSX_MAPPER_SCC,
    MSX_MAPPER_ASCII8,
    MSX_MAPPER_ASCII16,
    MSX_MAPPER_RTYPE,
    MSX_MAPPER_CROSS_BLAIM,
    MSX_MAPPER_HARRY_FOX,
    MSX_MAPPER_MAJUTSUSHI,
    MSX_MAPPER_COUNT,
} msx_mapper_t;
extern const char *const msx_mapper_names[MSX_MAPPER_COUNT];

enum
{
    MSX_BIOS_MAIN, // 32 KB, or 48 KB with a start-up picture behind it (C-BIOS)
    MSX_BIOS_SUB,  // 16 KB, MSX2 only
    MSX_BIOS_DISK, // 16 KB, optional
    MSX_BIOS_COUNT,
};

// Reads or writes 512 bytes. Returns false if it cannot.
typedef bool (*msx_disk_io_t)(void *file, uint32_t sector, uint8_t *data, bool write);

// Everything stays the caller's memory until msx_free.
bool msx_init(int sample_rate);
void msx_free(void);
void msx_set_bios(int which, const uint8_t *data, size_t size);
void msx_set_cart(const uint8_t *data, size_t size, msx_mapper_t mapper);
void msx_set_disk(void *file, uint32_t sectors, msx_disk_io_t io); // NULL: drive empty
void msx_reset(void);

// Runs one picture. pixels: MSX_WIDTH x MSX_HEIGHT, 5-6-5 with the high byte first, or NULL to draw nothing.
void msx_run_frame(uint16_t *pixels);
// Takes the sound made since the last call: up to `max` mono samples. Returns how many.
int msx_audio(int16_t *out, int max);
int msx_frame_rate(void); // 50 or 60, as the program set the video chip
int msx_lines(void);      // 192 or 212

void msx_key(int key, bool down);
void msx_keys_release(void);
void msx_pad(int port, int buttons);

msx_mapper_t msx_cart_mapper(void); // The one in use
uint8_t *msx_sram(size_t *size);    // The cartridge's battery memory, or NULL
bool msx_sram_changed(void);        // Since the last call

size_t msx_state_size(void);
void msx_state_save(uint8_t *out);
bool msx_state_load(const uint8_t *in, size_t size); // False, and nothing changed, if it is not one of ours
