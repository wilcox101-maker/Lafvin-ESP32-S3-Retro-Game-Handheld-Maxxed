// What the parts of the Spectrum share.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#pragma once
#define Z80_GUEST
#include "../../../retro-core/components/arcade/z80.h"
#include "zx.h"

typedef struct z80_s // The arcade's Z80 on this machine's bus: 16 KB pages, and memory that is slow at times
{
    z80_regs_t r;
    const uint8_t *rd[4];
    uint8_t *wr[4];
    uint8_t slow[4]; // 1: shared with the video chip
} z80_t;
#include "../../../retro-core/components/arcade/arcade.h" // For the AY-3-8910

typedef struct // Where the tape is. Goes into save states: no pointers
{
    uint32_t block;      // Offset of the block being read, or of the next one
    uint32_t next;       // Offset of the one after it
    uint32_t data, left; // What is left of the block's bytes
    uint32_t count;      // Pulses left of a tone, or of a list of pulses
    uint32_t loop_block; // For the loop and call blocks
    uint16_t loop_count, call_index;
    uint32_t call_block;
    uint16_t pilot, sync1, sync2, zero, one, pause; // Lengths in T-states; the pause in ms
    uint8_t last_bits, bit, half, stage;
    uint8_t level, playing, rom_speed;
    int32_t edge;        // T-states from the start of the frame until the level changes
} tape_t;

typedef struct // Everything that goes into a save state beside the memory
{
    ay_t ay;
    tape_t tape;
    uint8_t model, paging, border, speaker, mic, joystick, keys[8];
    uint8_t flash; // Counts frames
    uint8_t typing, typing_wait;
} core_t;

typedef struct
{
    core_t c;
    z80_t cpu;
    uint8_t *ram, *rom[3]; // 48K, 128K editor, 128K's BASIC
    bool have_rom[3];
    uint8_t *tape_data;
    size_t tape_size;
    bool tape_is_tzx, tape_sound;
    const char *tape_problem;
    int frame_cycles, line_cycles, first; // first: T-state at which the top left pixel is drawn
    int32_t slice_end;     // T-states from the start of the frame to the end of the running slice
    uint8_t *pixels;
    int border_cell;       // Cells of 8 pixels painted so far, 40 a line
    // Tape: how a loader is told from a game
    int32_t last_read;
    uint8_t last_b, in_row, silence;
    int polls;             // Reads in this picture that looked like a loader's
    // Sound
    int rate;
    int32_t *mix;
    int mixed, mix_max;
    int32_t audio_cycles;  // Up to where the sound has been made
    uint32_t sample_frac;  // Of the running sample: T-states times the rate
    int32_t beeper;        // Level times time, summed over the running sample
} zx_t;
extern zx_t zx;

static inline int zx_now(void) { return zx.slice_end - zx.cpu.r.cycles; } // T-states since the frame began
void zx_audio_catch_up(int now);
void zx_border_until(int now); // Paints it in the present colour up to this moment
void zx_map(void);

// cpu.c
void zx_cpu_init(void);
void zx_cpu_reset(void);
void zx_cpu_run(int cycles);

// tape.c
void tape_start(void);
void tape_advance(int now); // Moves the level on to this moment
bool tape_trap(void);       // The ROM wants a block. False: let it listen by itself
void tape_heard(int now);   // Port FE was read
void tape_frame_end(void);
bool tape_state_ok(tape_t *t);
