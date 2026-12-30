// What the parts of the MSX share.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#pragma once
#include "../../../retro-core/components/arcade/arcade.h" // Our own Z80 and AY-3-8910
#include "msx.h"

#define SRAM_SIZE 0x2000

typedef struct // V9938. Goes into save states: no pointers.
{
    uint8_t regs[64], status[10], palette[16][2];
    uint8_t latch, latched, pal_latch, pal_latched, read_ahead;
    uint8_t blink, blink_count, field;
    uint8_t cmd, cmd_first;
    uint16_t addr;              // 14 bits; the three above them are in R#14
    uint16_t line, total_lines; // The one being drawn, 0 is the first with a picture
    uint16_t cx, cy, cnx, cny;  // The command engine while the CPU feeds it or reads from it
    int32_t cmd_busy;           // CPU cycles until the last command would be done
    uint8_t hblank;
} vdp_t;

typedef struct // Konami SCC
{
    uint8_t wave[5][32], volume[5], enable, pos[5];
    uint16_t period[5];
    uint32_t count[5];
} scc_t;

typedef struct // Everything that goes into a save state beside the memories
{
    vdp_t vdp;
    ay_t ay;
    scc_t scc;
    uint8_t slots, subslots, ram_top; // ram_top: what RAM really holds where the CPU reads the subslot register
    uint8_t ram_bank[4], cart_bank[4], cart_mode;
    uint8_t ppi_c, keys[11], pads[2];
    uint8_t rtc_index, rtc_mode, rtc_ram[4][13];
    uint8_t fdc_status, fdc_track, fdc_sector, fdc_data, fdc_side, fdc_drive, fdc_cmd, fdc_dir;
    uint16_t fdc_pos, fdc_len;
    uint8_t fdc_buf[512];
    uint8_t disk_changed;
} core_t;

typedef struct
{
    core_t c;
    z80_t cpu;
    uint8_t *ram, *vram, *sram;
    const uint8_t *bios[MSX_BIOS_COUNT], *cart;
    size_t bios_size[MSX_BIOS_COUNT], cart_size;
    uint8_t *disk_rom; // Our copy of the disk ROM, with the driver's entries turned into calls to disk.c
    msx_mapper_t mapper;
    bool sram_used, sram_dirty;
    void *disk;
    uint32_t disk_sectors;
    msx_disk_io_t disk_io;
    int rate;
    int32_t *mix;
    int mixed, mix_max;
    uint32_t mix_frac;     // Cycles times the rate that have not become a sample yet
    int32_t slice_end;     // Cycles from the start of the line to the end of the running slice
    int32_t audio_cycles;  // Cycles between the start of the line and the last sample mixed (negative: before it)
    bool pal_dirty;
} msx_t;
extern msx_t msx;

// msx.c
void bus_map_all(void);
void bus_map_page(int page);
void bus_irq(bool level);
int bus_line_time(void); // CPU cycles since the line began
void audio_catch_up(void);
const uint8_t *msx_blank(void); // 16 KB of 0xFF

// cart.c
void cart_insert(msx_mapper_t mapper);
void cart_reset(void);
void cart_map(int page); // Page 0-3 of the CPU, 16 KB, shows the cartridge
uint8_t cart_read(uint16_t addr);
void cart_write(uint16_t addr, uint8_t data);
void scc_mix(scc_t *s, int32_t *mix, int count, int rate);

// disk.c
void disk_patch_rom(void);
void disk_call(int entry); // 0: read or write sectors, 1: has the disk changed, 2: format
void fdc_reset(void);
uint8_t fdc_read(uint16_t addr);
void fdc_write(uint16_t addr, uint8_t data);

// vdp.c
void vdp_reset(void);
uint8_t vdp_in(int port);
void vdp_out(int port, uint8_t data);
void vdp_line_start(int line, int total); // The end of the picture part of the line before
void vdp_line_draw(uint16_t *out);        // NULL: only what programs can see of it (sprites that touch)
void vdp_border(uint16_t *out);
void vdp_frame_start(void);
bool vdp_irq(void);
int vdp_lines(void);
