// ZX Spectrum: the machine around the processor. Memory, picture, sound, keyboard, save states.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <stdlib.h>
#include <string.h>
#include "internal.h"

zx_t zx;

// The usual rendering of the ULA's colours: 5/6 for the plain ones
const uint8_t zx_colours[16][3] = {
    {0, 0, 0}, {0, 0, 0xD7}, {0xD7, 0, 0}, {0xD7, 0, 0xD7}, {0, 0xD7, 0}, {0, 0xD7, 0xD7}, {0xD7, 0xD7, 0}, {0xD7, 0xD7, 0xD7},
    {0, 0, 0}, {0, 0, 0xFF}, {0xFF, 0, 0}, {0xFF, 0, 0xFF}, {0, 0xFF, 0}, {0, 0xFF, 0xFF}, {0xFF, 0xFF, 0}, {0xFF, 0xFF, 0xFF},
};

int zx_key_of(char c)
{
    static const char rows[8][6] = {"\1ZXCV", "ASDFG", "QWERT", "12345", "09876", "POIUY", "\1LKJH", " \1MNB"};
    for (int row = 0; row < 8; row++)
        for (int bit = 0; bit < 5; bit++)
            if (rows[row][bit] == c && c != 1)
                return ZX_KEY(row, bit);
    return -1;
}

// ---- Memory ----

void zx_map(void)
{
    static uint8_t nothing[1]; // Never read: the ROMs are there before anything runs
    bool big = zx.c.model == ZX_128K;
    int top = big ? zx.c.paging & 7 : 0;
    uint8_t *rom = zx.rom[!big ? 0 : (zx.c.paging & 0x10) ? 2 : 1];
    zx.cpu.rd[0] = rom ? rom : nothing, zx.cpu.wr[0] = NULL;
    zx.cpu.rd[1] = zx.cpu.wr[1] = zx.ram + 5 * 0x4000;
    zx.cpu.rd[2] = zx.cpu.wr[2] = zx.ram + 2 * 0x4000;
    zx.cpu.rd[3] = zx.cpu.wr[3] = zx.ram + top * 0x4000;
    zx.cpu.slow[0] = zx.cpu.slow[2] = 0;
    zx.cpu.slow[1] = 1;
    zx.cpu.slow[3] = big && (top & 1);
}

static void set_model(int model) // Times from the 48K and 128K sections of worldofspectrum.org/faq/reference
{
    zx.c.model = model;
    zx.line_cycles = model == ZX_128K ? 228 : 224;
    zx.frame_cycles = model == ZX_128K ? 228 * 311 : 224 * 312;
    zx.first = model == ZX_128K ? 14362 : 14336;
}

void zx_set_rom(int model, int which, const uint8_t *data)
{
    int slot = model == ZX_128K ? 1 + (which & 1) : 0;
    if (!zx.rom[slot] && !(zx.rom[slot] = malloc(ZX_ROM_SIZE)))
        return;
    uint8_t *rom = memcpy(zx.rom[slot], data, ZX_ROM_SIZE);
    // CALL LD-EDGE-1 in LD-BYTES: where a tape block can be put into memory at once, see rom_trap
    if (rom[0x56C] == 0xCD && rom[0x56D] == 0xE7 && rom[0x56E] == 0x05)
        rom[0x56C] = 0xED, rom[0x56D] = 0xFE;
    zx.have_rom[slot] = true;
    zx_map();
}

// ---- Picture ----

void zx_border_until(int now)
{
    if (!zx.pixels)
        return;
    // The first byte beside the picture takes a colour whose OUT ends up to 6 T-states after the picture starts
    int t = now - (zx.first + 6 - 24 * zx.line_cycles - 16);
    if (t <= 0)
        return;
    int row = t / zx.line_cycles, column = (t % zx.line_cycles + 3) / 4;
    int cell = row >= ZX_HEIGHT ? ZX_HEIGHT * 40 : row * 40 + (column < 40 ? column : 40);
    while (zx.border_cell < cell)
    {
        int y = zx.border_cell / 40, x = zx.border_cell % 40;
        int end = cell - y * 40 < 40 ? cell - y * 40 : 40;
        uint8_t *line = zx.pixels + y * ZX_WIDTH;
        zx.border_cell = y * 40 + end;
        if (y < 24 || y >= 216)
            memset(line + x * 8, zx.c.border, (end - x) * 8);
        else
        {
            if (x < 4)
                memset(line + x * 8, zx.c.border, ((end < 4 ? end : 4) - x) * 8);
            if (end > 36)
                memset(line + (x > 36 ? x : 36) * 8, zx.c.border, (end - (x > 36 ? x : 36)) * 8);
        }
    }
}

static void draw_line(int y)
{
    const uint8_t *screen = zx.ram + (zx.c.model == ZX_128K && (zx.c.paging & 8) ? 7 : 5) * 0x4000;
    const uint8_t *bits = screen + (((y & 0xC0) << 5) | ((y & 7) << 8) | ((y & 0x38) << 2));
    const uint8_t *attributes = screen + 0x1800 + (y >> 3) * 32;
    uint32_t *out = (uint32_t *)(zx.pixels + (y + 24) * ZX_WIDTH + 32); // The picture is aligned: both widths are
    for (int x = 0; x < 32; x++, out += 2)
    {
        unsigned a = attributes[x], b = bits[x], bright = (a >> 3) & 8;
        if ((a & 0x80) && (zx.c.flash & 16))
            b ^= 0xFF;
        uint32_t paper = (((a >> 3) & 7) | bright) * 0x01010101u, flip = paper ^ (((a & 7) | bright) * 0x01010101u);
        // Four bits to four bytes, first pixel in the lowest: the multiplication lays a copy over each byte
        static const uint32_t spread[16] = {
            0x00000000, 0xFF000000, 0x00FF0000, 0xFFFF0000, 0x0000FF00, 0xFF00FF00, 0x00FFFF00, 0xFFFFFF00,
            0x000000FF, 0xFF0000FF, 0x00FF00FF, 0xFFFF00FF, 0x0000FFFF, 0xFF00FFFF, 0x00FFFFFF, 0xFFFFFFFF};
        out[0] = paper ^ (flip & spread[b >> 4]);
        out[1] = paper ^ (flip & spread[b & 15]);
    }
}

// ---- Sound ----

static int clock_rate(void) { return zx.c.model == ZX_128K ? 3546900 : 3500000; }

#define BEEP 7000
void zx_audio_catch_up(int now)
{
    int todo = now - zx.audio_cycles;
    if (todo <= 0)
        return;
    zx.audio_cycles = now;
    // What the speaker, the tape socket and the tape itself add up to, in 1/256 of the speaker's own step
    int level = zx.c.speaker * 256 + zx.c.mic * 40 + (zx.tape_sound && zx.c.tape.playing ? zx.c.tape.level * 40 : 0);
    int clock = clock_rate(), start = zx.mixed;
    while (todo > 0)
    {
        int need = (clock - zx.sample_frac + zx.rate - 1) / zx.rate; // Until this sample is full
        int n = need < todo ? need : todo;
        zx.beeper += level * n;
        zx.sample_frac += n * zx.rate;
        todo -= n;
        if (zx.sample_frac >= (uint32_t)clock)
        {
            zx.sample_frac -= clock;
            if (zx.mixed < zx.mix_max)
                zx.mix[zx.mixed++] = (int64_t)zx.beeper * zx.rate / clock * BEEP / 256;
            zx.beeper = 0;
        }
    }
    if (zx.c.model == ZX_128K && zx.mixed > start)
        ay_mix(&zx.c.ay, 1773450, zx.mix + start, zx.mixed - start, zx.rate);
}

int zx_audio(int16_t *out, int max)
{
    static int32_t rest; // The mean, taken away slowly: a speaker that stays on is silent too
    int count = zx.mixed < max ? zx.mixed : max;
    for (int i = 0; i < count; i++)
    {
        int32_t v = zx.mix[i] - (rest >> 10);
        rest += v;
        out[i] = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
    }
    zx.mixed -= count;
    memmove(zx.mix, zx.mix + count, zx.mixed * sizeof(*zx.mix));
    return count;
}

// ---- Keys ----

void zx_keys_release(void) { memset(zx.c.keys, 0x1F, sizeof(zx.c.keys)); }

void zx_key(int key, bool down)
{
    if (key < 0 || key >= 64)
        return;
    if (down)
        zx.c.keys[key >> 3] &= ~(1 << (key & 7));
    else
        zx.c.keys[key >> 3] |= 1 << (key & 7);
}

void zx_joystick(int buttons) { zx.c.joystick = buttons & 0x1F; }

// What a user types to load a tape: LOAD "" on the 48K, Enter in the 128K's menu
static const uint8_t typed_48[][2] = {{ZX_KEY(6, 3), 0xFF}, {ZX_KEY(5, 0), ZX_KEY_SYMBOL}, {ZX_KEY(5, 0), ZX_KEY_SYMBOL}, {ZX_KEY_ENTER, 0xFF}};

void zx_autoload(void) { zx.c.typing = 1, zx.c.typing_wait = zx.c.model == ZX_128K ? 130 : 110; }
bool zx_autoload_busy(void) { return zx.c.typing != 0; }

static void autoload_step(void)
{
    if (!zx.c.typing)
        return;
    zx_keys_release();
    if (zx.c.typing_wait > 5)
    {
        zx.c.typing_wait--;
        return;
    }
    bool big = zx.c.model == ZX_128K;
    if (zx.c.typing > (big ? 1 : 4)) // All typed, and the last key is up again
    {
        zx.c.typing = 0;
        return;
    }
    const uint8_t *keys = typed_48[big ? 3 : (zx.c.typing - 1) & 3];
    zx_key(keys[0], true);
    if (keys[1] != 0xFF)
        zx_key(keys[1], true);
    if (zx.c.typing_wait-- > 1)
        return;
    zx.c.typing_wait = 12, zx.c.typing++;
}

// ---- Running ----

static void run_until(int cycles)
{
    int n = cycles - zx.slice_end;
    if (n <= 0)
        return;
    zx.slice_end = cycles;
    zx_cpu_run(n);
}

void zx_run_frame(uint8_t *pixels)
{
    zx.pixels = pixels, zx.border_cell = 0;
    autoload_step();
    // The ULA pulls the line down for 32 T-states (36 on the 128K); a program that has interrupts off then misses it
    zx.cpu.r.irq_line = zx.cpu.r.irq_hold = 1;
    run_until(zx.c.model == ZX_128K ? 36 : 32);
    zx.cpu.r.irq_line = zx.cpu.r.irq_hold = 0;
    if (pixels)
    {
        for (int y = 0; y < 192; y++) // As the beam reaches it: programs that recolour every line do it before
        {
            run_until(zx.first + y * zx.line_cycles);
            draw_line(y);
        }
    }
    run_until(zx.frame_cycles);
    zx_border_until(zx.frame_cycles);
    tape_frame_end();
    zx_audio_catch_up(zx.frame_cycles);
    zx.audio_cycles -= zx.frame_cycles;
    zx.slice_end -= zx.frame_cycles;
    zx.c.flash++;
}

int zx_model(void) { return zx.c.model; }
const uint8_t *zx_font(void) { return zx.rom[0] ? zx.rom[0] + 0x3D00 : zx.rom[2] ? zx.rom[2] + 0x3D00 : NULL; }

void zx_reset(int model)
{
    tape_t tape = zx.c.tape;
    memset(&zx.c, 0, sizeof(zx.c));
    zx.c.tape = tape;
    zx.c.border = 7;
    memset(zx.ram, 0, ZX_RAM_SIZE);
    zx_keys_release();
    ay_reset(&zx.c.ay);
    set_model(model);
    zx_map();
    zx_cpu_reset();
    zx.slice_end = zx.audio_cycles = zx.sample_frac = zx.beeper = 0;
    if (zx.tape_data)
        zx_tape_rewind();
}

bool zx_init(int sample_rate)
{
    memset(&zx, 0, sizeof(zx));
    zx.rate = sample_rate;
    zx.mix_max = sample_rate / 50 * 2;
    zx.ram = malloc(ZX_RAM_SIZE);
    zx.mix = malloc(zx.mix_max * sizeof(*zx.mix));
    if (!zx.ram || !zx.mix)
        return false;
    zx_cpu_init();
    zx_reset(ZX_48K);
    return true;
}

void zx_free(void)
{
    free(zx.ram), free(zx.mix), free(zx.tape_data);
    for (int i = 0; i < 3; i++)
        free(zx.rom[i]);
    memset(&zx, 0, sizeof(zx));
}

// ---- Save states ----

#define STATE_MAGIC 0x3153585A // "ZXS1": the last digit goes up when a structure in here changes

typedef struct
{
    uint32_t magic, size, tape_size;
    z80_regs_t cpu;
    core_t core;
} state_t;

size_t zx_state_size(void) { return sizeof(state_t) + ZX_RAM_SIZE; }

void zx_state_save(uint8_t *out)
{
    static state_t s; // Not on the stack: it is small
    memset(&s, 0, sizeof(s));
    s.magic = STATE_MAGIC, s.size = zx_state_size(), s.tape_size = zx.tape_data ? zx.tape_size : 0;
    s.cpu = zx.cpu.r, s.core = zx.c;
    memcpy(out, &s, sizeof(s));
    memcpy(out + sizeof(s), zx.ram, ZX_RAM_SIZE);
}

bool zx_state_load(const uint8_t *in, size_t size)
{
    static state_t s;
    if (size != zx_state_size())
        return false;
    memcpy(&s, in, sizeof(s));
    if (s.magic != STATE_MAGIC || s.size != size || s.core.model > ZX_128K || s.core.border > 7 || s.core.speaker > 1 ||
        s.core.mic > 1 || s.core.typing > 5 || s.cpu.cycles > 0 || s.cpu.cycles < -1000 || !tape_state_ok(&s.core.tape))
        return false;
    if (s.core.model == ZX_128K ? !zx.have_rom[1] || !zx.have_rom[2] : !zx.have_rom[0])
        return false;
    zx.c = s.core, zx.cpu.r = s.cpu;
    if (s.tape_size != zx.tape_size || !zx.tape_data) // Another tape: start it from the beginning
        zx_tape_rewind();
    memcpy(zx.ram, in + sizeof(s), ZX_RAM_SIZE);
    set_model(zx.c.model);
    zx_map();
    zx.slice_end = zx.audio_cycles = zx.sample_frac = zx.beeper = 0;
    zx.mixed = 0;
    return true;
}
