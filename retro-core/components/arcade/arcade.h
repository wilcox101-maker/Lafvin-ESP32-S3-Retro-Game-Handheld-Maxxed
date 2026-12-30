// Classic arcade boards for Retro-Go.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Plain C with no ESP-IDF calls, so that tools/tests/arcade can run it on a PC.
// Board facts (memory maps, layouts, ROM lists) come from MAME's drivers, which are BSD-3-Clause: see README.md.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "z80.h"

// The inner loops run from internal RAM where there is room for them: the ESP32-S3 has it, the first ESP32 does not.
// That room is shared with every other emulator in retro-core and it is nearly gone (the linker stops at "DRAM
// segment data does not fit"). So ARC_HOT is for what every board runs through: the CPU cores, the sound chips
// and the drawing routines. A new board file does not use it; the first seven boards keep it, as measured on a kit.
#if defined(ESP_PLATFORM) && __has_include(<sdkconfig.h>)
#include <sdkconfig.h>
#endif
#ifdef CONFIG_IDF_TARGET_ESP32S3
#include <esp_attr.h>
#define ARC_HOT IRAM_ATTR
#else
#define ARC_HOT
#endif

#define ARC_MAX_REGIONS 8
#define ARC_MAX_CPUS    3

// Player controls, as the boards see them. Directions are for a player looking at the upright screen.
enum
{
    ARC_UP = 1 << 0,
    ARC_DOWN = 1 << 1,
    ARC_LEFT = 1 << 2,
    ARC_RIGHT = 1 << 3,
    ARC_FIRE = 1 << 4,
    ARC_FIRE2 = 1 << 5,
    ARC_START = 1 << 6,
    ARC_COIN = 1 << 7,
    ARC_START2 = 1 << 8,
};

typedef struct
{
    const char *name; // File name inside the zip; the CRC is tried first, so renamed files still load
    uint32_t crc;
    uint8_t region;
    uint32_t offset;
    uint32_t size;
} arc_rom_t;

typedef struct
{
    const char *name;
    const char *values; // "3|5|7": what the option menu shows
    uint8_t bank, mask;
    uint8_t bits[8];
} arc_dip_t;

struct arc_board_s;

typedef struct
{
    const char *set;    // MAME set name = zip name
    const char *parent; // Zip to look in for files this one lacks, or NULL
    const char *title;
    const struct arc_board_s *board;
    int variant;
    const arc_rom_t *roms; // Ends with a NULL name
    uint32_t region_size[ARC_MAX_REGIONS];
} arc_game_t;

typedef struct arc_board_s
{
    int width, height; // The monitor's own raster. Most boards here have the monitor turned on its side
    int rotate;        // 90: turn the raster clockwise to stand it upright, 270: counter-clockwise, 0: monitor lies flat
    float fps;
    size_t state_size;                              // Everything a save state needs
    bool (*init)(void);                             // arc.rom[] is loaded; decode and map
    void (*reset)(void);
    void (*frame)(uint32_t buttons);                // Run one video frame
    void (*render)(uint8_t *fb, int pitch);         // Palette indexes, width x height
    void (*audio)(int16_t *out, int count);         // Mono, once per frame after frame(), at MAME's level
    void (*restored)(void);                         // Optional: rebuild pointers after a state load
    const arc_dip_t *dips;                          // Ends with a NULL name
    uint8_t dip_default[3];
} arc_board_t;

typedef struct
{
    const arc_game_t *game;
    uint8_t *rom[ARC_MAX_REGIONS];
    void *state;
    int sample_rate;
    uint32_t palette[256];  // 0xRRGGBB
    bool palette_dirty;
    uint8_t dip[3];
    z80_t cpu[ARC_MAX_CPUS];
} arc_t;

extern arc_t arc;

// Supplied by whoever uses the component
void *arc_alloc(size_t size, bool fast); // Zeroed, released with free(). fast: internal RAM if it fits
// Copies ROM file `name`/`crc` to `out`. `set` is the zip it should be in. False if it is not there.
typedef bool (*arc_loader_t)(const char *set, const char *name, uint32_t crc, void *out, size_t size);

const arc_game_t *arc_find(const char *set);
const arc_game_t *const *arc_games(void); // NULL-terminated
// Returns NULL on success, or a message naming what is missing.
const char *arc_load(const arc_game_t *game, int sample_rate, arc_loader_t loader);
void arc_reset(void);
size_t arc_state_size(void);
void arc_state_save(void *out);
bool arc_state_load(const void *in, size_t size);
int arc_level(const arc_game_t *game);    // The game's own gain in dB (level.c)
void arc_audio(int16_t *out, int count); // The board's sound with that gain

// Reading sets from zips: arc_zip_load is an arc_loader_t that looks for <dir>/<set>.zip
void arc_zip_dir(const char *dir);
bool arc_zip_load(const char *set, const char *name, uint32_t crc, void *out, size_t size);
void arc_zip_close(void);

// Stands the raster upright: `out` is height x width pixels, rows of `out_pitch`
void arc_upright(const uint8_t *raster, uint8_t *out, int out_pitch);

// ---- Shared by the boards ----

// The same shape as MAME's gfx_layout, all offsets in bits
typedef struct
{
    uint8_t width, height, planes;
    uint16_t count;
    uint32_t plane[4];
    uint32_t x[32], y[32];
    uint32_t step;
} arc_gfx_layout_t;

typedef struct
{
    uint8_t width, height;
    uint16_t count;
    uint8_t *pixels; // One byte per pixel
    uint8_t *plain;  // For each picture: the value all its pixels share, or 0xFF if they differ. May be NULL
} arc_gfx_t;

bool arc_decode_gfx(arc_gfx_t *gfx, const uint8_t *src, const arc_gfx_layout_t *layout);

typedef struct
{
    int x0, y0, x1, y1; // Inclusive
} arc_clip_t;

void arc_draw(uint8_t *fb, int pitch, const arc_clip_t *clip, const arc_gfx_t *gfx, int code, const uint8_t *pens,
              bool flipx, bool flipy, int x, int y);
// As above, skipping pixels whose pen is `skip` (pens[] value) or, with skip < 0, source pixels of 0
void arc_draw_mask(uint8_t *fb, int pitch, const arc_clip_t *clip, const arc_gfx_t *gfx, int code,
                   const uint8_t *pens, int skip, bool flipx, bool flipy, int x, int y);

// Voltage (0-255) of an open resistor ladder, as MAME's compute_resistor_weights does it
uint8_t arc_resistors(const int *ohms, int count, unsigned bits);
uint32_t arc_rgb332(uint8_t v); // Pac-Man style PROM: 1k/470/220 red and green, 470/220 blue

// ---- Sound chips ----

typedef struct
{
    uint8_t regs[32];
    uint32_t counter[3];
    uint8_t enable;
} wsg_t; // Namco 3-voice wavetable

void wsg_write(wsg_t *s, uint8_t reg, uint8_t data);
void wsg_mix(wsg_t *s, const uint8_t *prom, int32_t *mix, int count, int rate);

typedef struct
{
    uint8_t regs[16], latch;
    uint8_t env_step, env_hold, env_attack, env_vol;
    uint8_t tone_out[3], noise_out;
    uint16_t tone_cnt[3], noise_cnt;
    uint32_t env_cnt, lfsr;
    uint32_t frac;
    int32_t held;
} ay_t; // General Instrument AY-3-8910

void ay_reset(ay_t *s);
void ay_write(ay_t *s, uint8_t data); // To the latched register
enum { AY_LOAD_PLAIN, AY_LOAD_10K, AY_LOAD_KONAMI }; // How the board loads the output pins: it shapes the volume steps
void ay_mix_load(ay_t *s, int clock, int32_t *mix, int count, int rate, int load);
static inline void ay_mix(ay_t *s, int clock, int32_t *mix, int count, int rate)
{
    ay_mix_load(s, clock, mix, count, rate, AY_LOAD_PLAIN);
}

typedef struct
{
    uint16_t reg[8], period[4];
    int16_t count[4];
    uint8_t last, out[4];
    uint32_t rng, frac;
    int32_t held;
} sn_t; // Texas Instruments SN76496

void sn_reset(sn_t *s);
void sn_write(sn_t *s, uint8_t data);
void sn_mix(sn_t *s, int clock, int32_t *mix, int count, int rate);
