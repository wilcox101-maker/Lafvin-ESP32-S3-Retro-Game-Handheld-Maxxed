// What the parts of the VIC-20 share.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Time is counted in cycles from the start of the frame. `now` is the number of cycles that are over, so the access
// that is going on takes place in cycle now - 1.
#pragma once
#include "vic20.h"

#define NEVER 0x3FFFFFFF

typedef struct // 6522
{
    uint8_t ora, orb, ddra, ddrb, sr, acr, pcr, ifr, ier, ca1;
    uint8_t t1_armed, t2_armed, irq;
    uint16_t t1_latch, t1_count, t2_count;
    uint8_t t2_latch;
    int32_t t1_start, t2_start; // The cycle in which the counter shows t1_count, t2_count
    int32_t irq_from;           // Since when the interrupt line is down
} via_t;

typedef struct // 6560 and 6561
{
    uint8_t regs[16];
    // Sound
    uint8_t shift[4], out[4];
    int16_t left[4]; // Cycles until each voice shifts
    uint16_t noise;
    uint8_t noise_before;
    int32_t low, high; // The two filters behind the chip
} video_t;

typedef struct {uint8_t kind, secondary, name_length; uint8_t name[42]; uint32_t at, end; uint16_t sector_left;} channel_t;

typedef struct // The parts of a disk drive a program can see. No pointers
{
    uint8_t device, talking, secondary, opening;
    channel_t channel[16];
    uint8_t status[40], status_at, status_length;
} drive_t;

typedef struct {uint32_t at; int32_t edge; uint8_t moving;} tape_t;

typedef struct // Everything that goes into a save state beside the memory
{
    uint8_t a, x, y, s, p;
    uint16_t pc;
    uint8_t nmi, jammed;
    int32_t now, nmi_from;
    via_t via[2];
    video_t video;
    drive_t drive;
    tape_t tape;
    uint8_t standard, ram, cart; // cart: bit n for the block n x 2000h
    uint8_t keys[8], joystick, restore;
    uint8_t starting; // What to do once BASIC is ready: 0 nothing, 1 a program, 2 a tape
} core_t;

typedef struct
{
    core_t c;
    uint8_t *mem;               // 64 KB: memory, cartridges, colours at 9400h
    uint8_t *rom[VIC_ROM_COUNT];
    const uint8_t *rd[64];      // 1 KB pages; NULL: ask
    uint8_t *wr[64];
    const uint8_t *seen[16];    // What the video chip sees, its own addresses
    int32_t event;              // Nothing happens by itself before this
    int line_cycles, lines;
    // Picture
    uint8_t *pixels;
    int32_t drawn;              // Cycles
    int left, top, height;      // First visible point (a multiple of 4) and line, and how many lines
    int misfit;                 // Pictures in a row for which the other height would be right
    uint8_t area, row, y, rows, columns, column, open;
    int fetch_from;
    uint16_t pointer;
    bool blank;
    // Sound
    int rate;
    int16_t *mix, *volts;
    int mixed, mix_max;
    int32_t heard;              // Cycles
    uint32_t fraction, weight;
    int32_t sum;
    // Files
    uint8_t *program;
    size_t program_size;
    uint8_t *disk, *tape;
    size_t disk_size, tape_size;
    uint8_t *listing;           // The disk's directory as a program loads it
    size_t listing_size;
} vic_t;
extern vic_t vic;

static inline int clock_rate(void) { return vic.c.standard == VIC_NTSC ? 1022727 : 1108405; }
void map_memory(void);
void find_event(void);
void run_events(void);
uint8_t io_read(uint16_t a);
void io_write(uint16_t a, uint8_t v);
bool rom_trap(uint16_t a); // The processor met one of the bytes put into the KERNAL. False: run what was there
uint8_t trap_original(uint16_t a);

// cpu.c
void cpu_reset(void);
void cpu_run(int until);
// via.c
void via_reset(via_t *v);
uint8_t via_read(via_t *v, int reg, uint8_t in_a, uint8_t in_b);
void via_write(via_t *v, int reg, uint8_t value);
void via_catch_up(via_t *v, int cycle);
int32_t via_next(const via_t *v);
void via_ca1(via_t *v, bool level, int cycle);
// video.c
void video_until(int cycle);
void video_window(bool restart);
void video_frame(void);
void sound_until(int cycle);
void sound_init(void);
// disk.c
void drive_reset(void);
int disk_first(const uint8_t *d, size_t size, uint8_t *out, size_t room); // The first program: its length, 0 for none
void disk_list(void);
bool drive_state_ok(const drive_t *d);
void drive_attention(uint8_t v);
void drive_send(uint8_t v);
uint8_t drive_receive(void);
// tape.c
void tape_until(int cycle);
void tape_motor(bool on, int cycle);
