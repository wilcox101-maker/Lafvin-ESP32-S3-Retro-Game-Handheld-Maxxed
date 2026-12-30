// The MSX around its chips: slots, ports, keyboard, clock, time.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Slots: 0 the main ROM, 1 the cartridge, 2 empty, 3 split in four: 128 KB of RAM behind a memory mapper, the MSX2's
// second ROM, the disk ROM, empty. Programs find their way by looking, as they had to with every maker's machine.
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "internal.h"

#define C (msx.c)
#define HBLANK 57 // CPU cycles of a line without picture (Book: 1024 of the line's 1368 dots of time are picture)

msx_t msx;
static uint8_t blank[0x4000];
const uint8_t *msx_blank(void) { return blank; }

// ---- Slots (Handbook, chapter 5, "Slots") ----

static inline int slot_of(int page) { return (C.slots >> (page * 2)) & 3; }
static inline int subslot_of(int page) { return (C.subslots >> (page * 2)) & 3; }
static uint8_t *ram_page(int page) { return msx.ram + C.ram_bank[page] * 0x4000; }

// The last address of slot 3 reads as the subslot register, upside down. To keep that KB of memory fast it is written
// into the RAM behind it, and what belongs there is kept aside. Call unplug before anything about page 3 changes.
static uint8_t *plugged;
static void unplug(void)
{
    if (plugged)
        *plugged = C.ram_top;
    plugged = NULL;
}

void bus_map_page(int page)
{
    uint16_t start = page << 14, end = start + 0x3FFF;
    int slot = slot_of(page), sub = subslot_of(page);
    if (page == 3)
        unplug();
    z80_map(&msx.cpu, start, end, blank, NULL);
    if (slot == 0)
    {
        const uint8_t *rom = msx.bios[MSX_BIOS_MAIN];
        size_t size = msx.bios_size[MSX_BIOS_MAIN];
        if (rom && size >= (page + 1) * 0x4000)
            z80_map(&msx.cpu, start, end, rom + start, NULL);
    }
    else if (slot == 1)
        cart_map(page);
    else if (slot == 3)
    {
        if (sub == 0)
        {
            uint8_t *ram = ram_page(page);
            z80_map(&msx.cpu, start, end, ram, ram);
            if (page == 3)
            {
                plugged = ram + 0x3FFF;
                C.ram_top = *plugged;
                *plugged = ~C.subslots;
            }
        }
        else if (sub == 1 && page == 0 && msx.bios[MSX_BIOS_SUB])
            z80_map(&msx.cpu, start, end, msx.bios[MSX_BIOS_SUB], NULL);
        else if (sub == 2 && page == 1 && msx.disk_rom)
        {
            z80_map(&msx.cpu, start, end, msx.disk_rom, NULL);
            z80_map(&msx.cpu, 0x7C00, 0x7FFF, NULL, NULL); // The disk controller's registers
        }
        if (page == 3)
            z80_map(&msx.cpu, 0xFC00, 0xFFFF, sub ? NULL : ram_page(3) + 0x3C00, NULL);
    }
}

void bus_map_all(void)
{
    for (int page = 0; page < 4; page++)
        bus_map_page(page);
}

static uint8_t bus_read(uint16_t a)
{
    int page = a >> 14, slot = slot_of(page);
    if (slot == 1)
        return cart_read(a);
    if (slot == 3 && a == 0xFFFF)
        return ~C.subslots;
    if (slot == 3 && page == 1)
        return fdc_read(a);
    return 0xFF;
}

static void bus_write(uint16_t a, uint8_t v)
{
    int page = a >> 14, slot = slot_of(page);
    if (slot == 1)
        cart_write(a, v);
    else if (slot == 3 && a == 0xFFFF)
    {
        uint8_t changed = C.subslots ^ v;
        unplug();
        C.subslots = v;
        for (int p = 0; p < 4; p++)
            if (p == 3 || ((changed >> (p * 2)) & 3))
                bus_map_page(p);
    }
    else if (slot == 3 && page == 3 && subslot_of(3) == 0)
        ram_page(3)[a & 0x3FFF] = v;
    else if (slot == 3 && page == 1 && subslot_of(1) == 2)
        fdc_write(a, v);
}

// ---- The clock chip, RP5C01 (Handbook, chapter 5, "CLOCK and battery-powered memory") ----

static uint8_t rtc_read(void)
{
    int i = C.rtc_index, block = C.rtc_mode & 3;
    if (i == 13)
        return C.rtc_mode;
    if (i > 13)
        return 15;
    if (block)
        return C.rtc_ram[block][i];
    time_t now = time(NULL);
    struct tm t = *localtime(&now);
    const int parts[13] = {t.tm_sec % 10, t.tm_sec / 10, t.tm_min % 10, t.tm_min / 10, t.tm_hour % 10, t.tm_hour / 10,
                           t.tm_wday, t.tm_mday % 10, t.tm_mday / 10, (t.tm_mon + 1) % 10, (t.tm_mon + 1) / 10,
                           (t.tm_year + 20) % 10, ((t.tm_year + 20) / 10) % 10}; // Years count from 1980
    return parts[i];
}

static void rtc_write(uint8_t v)
{
    if (C.rtc_index == 13)
        C.rtc_mode = v & 15;
    else if (C.rtc_index < 13 && (C.rtc_mode & 3)) // The time itself is the kit's
        C.rtc_ram[C.rtc_mode & 3][C.rtc_index] = v & 15;
}

// ---- Ports (Handbook, appendix 6) ----

static uint8_t bus_in(uint16_t port)
{
    switch (port & 0xFF)
    {
    case 0x98: case 0x99: case 0x9A: case 0x9B:
        return vdp_in(port);
    case 0xA2:
        if (C.ay.latch == 14) // The joystick that register 15 picks; nothing on the tape, international keyboard
            return 0x40 | (0x3F & ~C.pads[(C.ay.regs[15] >> 6) & 1]);
        return C.ay.regs[C.ay.latch & 15];
    case 0xA8: return C.slots;
    case 0xA9: return (C.ppi_c & 15) < 11 ? C.keys[C.ppi_c & 15] : 0xFF;
    case 0xAA: return C.ppi_c;
    case 0xB5: return 0xF0 | rtc_read();
    case 0xFC: case 0xFD: case 0xFE: case 0xFF:
        return 0xF8 | C.ram_bank[port & 3];
    default: return 0xFF;
    }
}

static void ppi_c(uint8_t v)
{
    if ((C.ppi_c ^ v) & 0x80) // The key click, which programs also use as a loudspeaker
        audio_catch_up();
    C.ppi_c = v;
}

static void bus_out(uint16_t port, uint8_t v)
{
    switch (port & 0xFF)
    {
    case 0x2C: case 0x2D: case 0x2E: // Our own disk ROM calls these, see disk.c
        if (msx.cpu.r.pc.w >= 0x4010 && msx.cpu.r.pc.w < 0x4020 && slot_of(1) == 3 && subslot_of(1) == 2)
            disk_call((port & 0xFF) - 0x2C);
        break;
    case 0x98: case 0x99: case 0x9A: case 0x9B:
        vdp_out(port, v);
        break;
    case 0xA0: C.ay.latch = v & 15; break;
    case 0xA1:
        if (C.ay.latch < 14)
            audio_catch_up();
        ay_write(&C.ay, v);
        break;
    case 0xA8:
    {
        uint8_t changed = C.slots ^ v;
        if (changed & 0xC0)
            unplug();
        C.slots = v;
        for (int page = 0; page < 4; page++)
            if ((changed >> (page * 2)) & 3)
                bus_map_page(page);
        break;
    }
    case 0xAA: ppi_c(v); break;
    case 0xAB: // Sets or clears one bit of port C
        if (!(v & 0x80))
            ppi_c((v & 1) ? C.ppi_c | (1 << ((v >> 1) & 7)) : C.ppi_c & ~(1 << ((v >> 1) & 7)));
        break;
    case 0xB4: C.rtc_index = v & 15; break;
    case 0xB5: rtc_write(v); break;
    case 0xFC: case 0xFD: case 0xFE: case 0xFF:
    {
        int page = port & 3;
        if (page == 3)
            unplug();
        C.ram_bank[page] = v & (MSX_RAM_SIZE / 0x4000 - 1);
        if (slot_of(page) == 3)
            bus_map_page(page);
        break;
    }
    }
}

void bus_irq(bool level) { z80_irq(&msx.cpu, level); }

// ---- Time and sound ----

int bus_line_time(void) { return msx.slice_end - msx.cpu.r.cycles; }

static void run_until(int end) // Of the running line
{
    int cycles = end - msx.slice_end;
    msx.slice_end = end;
    z80_run(&msx.cpu, cycles);
}

void audio_catch_up(void)
{
    int now = bus_line_time();
    if (now <= msx.audio_cycles)
        return;
    uint32_t t = msx.mix_frac + (uint32_t)(now - msx.audio_cycles) * msx.rate;
    int count = t / MSX_CLOCK;
    msx.mix_frac = t % MSX_CLOCK;
    msx.audio_cycles = now;
    if (count > msx.mix_max - msx.mixed)
        count = msx.mix_max - msx.mixed; // Nobody takes the sound: let it go
    if (count <= 0)
        return;
    int32_t *mix = msx.mix + msx.mixed;
    memset(mix, 0, count * sizeof(*mix));
    ay_mix(&C.ay, MSX_CLOCK / 2, mix, count, msx.rate);
    if (C.ppi_c & 0x80)
        for (int i = 0; i < count; i++)
            mix[i] += 6000;
    scc_mix(&C.scc, mix, count, msx.rate);
    msx.mixed += count;
}

int msx_audio(int16_t *out, int max)
{
    static int32_t rest; // The chips' outputs never go below zero; take the mean away slowly
    int count = msx.mixed < max ? msx.mixed : max;
    for (int i = 0; i < count; i++)
    {
        int32_t v = msx.mix[i] - (rest >> 10);
        rest += v;
        v = v * 3 / 4;
        out[i] = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
    }
    msx.mixed -= count;
    memmove(msx.mix, msx.mix + count, msx.mixed * sizeof(*msx.mix));
    return count;
}

int msx_frame_rate(void) { return (C.vdp.regs[9] & 2) ? 50 : 60; }
int msx_lines(void) { return vdp_lines(); }

void msx_run_frame(uint16_t *pixels)
{
    vdp_frame_start();
    int total = C.vdp.total_lines, lines = vdp_lines(), up = C.vdp.regs[18] >> 4;
    int top = (MSX_HEIGHT - lines) / 2 + (up < 8 ? -up : 16 - up); // R#18 moves the whole picture
    if (top < 0)
        top = 0;
    if (pixels)
        for (int row = 0; row < top; row++)
            vdp_border(pixels + row * MSX_WIDTH);
    for (int line = 0; line < total; line++)
    {
        vdp_line_start(line, total);
        run_until(HBLANK);
        int row = top + line;
        uint16_t *out = pixels && row < MSX_HEIGHT ? pixels + row * MSX_WIDTH : NULL;
        if (line < lines)
            vdp_line_draw(out);
        else
        {
            C.vdp.hblank = 0;
            if (out)
                vdp_border(out);
        }
        run_until(MSX_LINE_CYCLES);
        msx.slice_end -= MSX_LINE_CYCLES;
        msx.audio_cycles -= MSX_LINE_CYCLES;
    }
    audio_catch_up();
}

// ---- Outside ----

void msx_key(int key, bool down)
{
    int row = key >> 4, bit = 1 << (key & 7);
    if (row < 11)
        C.keys[row] = down ? C.keys[row] & ~bit : C.keys[row] | bit;
}
void msx_keys_release(void) { memset(C.keys, 0xFF, sizeof(C.keys)); }
void msx_pad(int port, int buttons) { C.pads[port & 1] = buttons & 0x3F; }

void msx_set_bios(int which, const uint8_t *data, size_t size)
{
    msx.bios[which] = data, msx.bios_size[which] = size;
    if (which == MSX_BIOS_DISK)
        disk_patch_rom();
}

void msx_reset(void)
{
    uint8_t changed = C.disk_changed;
    unplug();
    memset(&C, 0, sizeof(C));
    C.disk_changed = changed;
    memset(msx.ram, 0, MSX_RAM_SIZE);
    memset(msx.vram, 0, MSX_VRAM_SIZE);
    for (int i = 0; i < 4; i++)
        C.ram_bank[i] = 3 - i;
    C.rtc_mode = 8;
    msx_keys_release();
    ay_reset(&C.ay);
    vdp_reset();
    fdc_reset();
    cart_reset();
    z80_reset(&msx.cpu);
    msx.cpu.r.irq_vector = 0xFF;
    msx.slice_end = msx.audio_cycles = 0;
    bus_map_all();
}

bool msx_init(int sample_rate)
{
    memset(&msx, 0, sizeof(msx));
    memset(blank, 0xFF, sizeof(blank));
    plugged = NULL;
    msx.rate = sample_rate;
    msx.mix_max = sample_rate / 20;
    msx.ram = malloc(MSX_RAM_SIZE);
    msx.vram = malloc(MSX_VRAM_SIZE);
    msx.sram = malloc(SRAM_SIZE);
    msx.mix = malloc(msx.mix_max * sizeof(*msx.mix));
    if (!msx.ram || !msx.vram || !msx.sram || !msx.mix)
        return false;
    memset(msx.sram, 0xFF, SRAM_SIZE);
    z80_init(&msx.cpu);
    msx.cpu.read = bus_read, msx.cpu.write = bus_write, msx.cpu.in = bus_in, msx.cpu.out = bus_out;
    msx_reset();
    return true;
}

void msx_free(void)
{
    free(msx.ram), free(msx.vram), free(msx.sram), free(msx.mix), free(msx.disk_rom);
    memset(&msx, 0, sizeof(msx));
}

// ---- Save states ----

typedef struct
{
    char magic[8]; // Changes when anything below does
    uint32_t core_size, cart_size, mapper;
    z80_regs_t cpu;
    core_t core;
    int32_t slice_end, audio_cycles;
} state_t;
#define STATE_MAGIC "LAFMSX1"

size_t msx_state_size(void) { return sizeof(state_t) + MSX_RAM_SIZE + MSX_VRAM_SIZE + SRAM_SIZE; }

void msx_state_save(uint8_t *out)
{
    state_t s = {STATE_MAGIC, sizeof(core_t), msx.cart_size, msx.mapper};
    unplug();
    s.cpu = msx.cpu.r, s.core = C, s.slice_end = msx.slice_end, s.audio_cycles = msx.audio_cycles;
    memcpy(out, &s, sizeof(s)), out += sizeof(s);
    memcpy(out, msx.ram, MSX_RAM_SIZE), out += MSX_RAM_SIZE;
    memcpy(out, msx.vram, MSX_VRAM_SIZE), out += MSX_VRAM_SIZE;
    memcpy(out, msx.sram, SRAM_SIZE);
    bus_map_page(3);
}

bool msx_state_load(const uint8_t *in, size_t size)
{
    state_t s;
    if (size != msx_state_size())
        return false;
    memcpy(&s, in, sizeof(s)), in += sizeof(s);
    if (memcmp(s.magic, STATE_MAGIC, 8) || s.core_size != sizeof(core_t) || s.cart_size != msx.cart_size ||
        s.mapper >= MSX_MAPPER_COUNT)
        return false;
    unplug();
    C = s.core, msx.cpu.r = s.cpu, msx.slice_end = s.slice_end, msx.audio_cycles = s.audio_cycles;
    msx.mapper = s.mapper;
    for (int i = 0; i < 4; i++) // The rest is masked wherever it is used as an index
        C.ram_bank[i] &= MSX_RAM_SIZE / 0x4000 - 1;
    C.rtc_index &= 15, C.ay.latch &= 15, C.vdp.addr &= 0x3FFF, C.vdp.line %= 313;
    C.vdp.regs[16] &= 15, C.vdp.regs[14] &= 7;
    if (C.fdc_pos > 512 || C.fdc_len > 512)
        C.fdc_pos = C.fdc_len = 0;
    for (int i = 0; i < 5; i++)
        C.scc.pos[i] &= 31, C.scc.volume[i] &= 15;
    memcpy(msx.ram, in, MSX_RAM_SIZE), in += MSX_RAM_SIZE;
    memcpy(msx.vram, in, MSX_VRAM_SIZE), in += MSX_VRAM_SIZE;
    memcpy(msx.sram, in, SRAM_SIZE);
    msx.pal_dirty = true;
    bus_map_all();
    return true;
}
