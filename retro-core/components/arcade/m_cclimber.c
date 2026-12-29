// Nichibutsu Crazy Climber board as Falcon built it for Crazy Kong: one Z80, an AY-3-8910, a voice ROM played
// through a 4-bit DAC, characters whose columns scroll, eight sprites and one "big sprite" of 16x16 characters.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/nichibutsu/cclimber.cpp and src/mame/shared/cclimber_a.cpp (BSD-3-Clause,
// Nicola Salmoria).
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_TILES = 3, R_BIG, R_PROM, R_VOICE };

#define CPU_CLOCK    3072000 // 18.432 MHz / 6
#define FRAME_CYCLES (CPU_CLOCK / 60)
#define AY_CLOCK     (CPU_CLOCK / 2)
#define VOICE_CLOCK  (AY_CLOCK / 2) // Divided again by 256 minus the rate byte for each half byte of the voice ROM

typedef struct
{
    uint8_t ram[0xC00], ram2[0x400]; // 6000-6bff (Crazy Kong only), 8000-83ff
    uint8_t big[0x400];              // 8800: the big sprite's 16x16 characters in the first 256 bytes
    uint8_t vram[0x400], cram[0x400];
    uint8_t misc[0x400];             // 9800: column scroll at 00, sprites at 80, big sprite control at dc
    uint8_t nmi_mask, flip_x, flip_y;
    uint8_t voice_on, voice_rate, voice_volume, voice_out;
    uint16_t voice_at;               // Counts half bytes
    uint32_t voice_frac;
    ay_t ay;
} state_t;

#define S   ((state_t *)arc.state)
#define CPU (&arc.cpu[0])

static arc_gfx_t chars, sprites, big_chars;
static uint8_t pens[96]; // Colour and pixel give the palette entry directly
static uint32_t pressed;

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0;
    switch (a)
    {
    case 0xA000:
        if (pressed & ARC_FIRE) v |= 0x08;
        if (pressed & ARC_UP) v |= 0x10;
        if (pressed & ARC_DOWN) v |= 0x20;
        if (pressed & ARC_LEFT) v |= 0x40;
        if (pressed & ARC_RIGHT) v |= 0x80;
        return v;
    case 0xA800: return 0; // Second player's stick, for a cocktail table
    case 0xB000: return arc.dip[0];
    case 0xB800:
        v = 0xFF;
        if (pressed & ARC_COIN) v &= ~0x01;
        if (pressed & ARC_START) v &= ~0x04;
        if (pressed & ARC_START2) v &= ~0x08;
        return v;
    }
    return 0;
}

static void wr(uint16_t a, uint8_t d)
{
    if (a >= 0x9C00 && a < 0xA000) // Address line 5 is not wired to the colour memory: each row pair shares its colours
        S->cram[(a & 0x3FF) & ~0x20] = S->cram[(a & 0x3FF) | 0x20] = d;
    else if ((a & 0xFFF8) == 0xA000)
        switch (d &= 1, a & 7)
        {
        case 0: S->nmi_mask = d; break;
        case 1: S->flip_x = d; break;
        case 2: S->flip_y = d; break;
        case 4:
            if (d && !S->voice_on) // Starts where the sound chip's first port points, in steps of 32 bytes
                S->voice_at = S->ay.regs[14] * 64;
            S->voice_on = d;
            break;
        }
    else if (a == 0xA800)
        S->voice_rate = d;
    else if (a == 0xB000)
        S->voice_volume = d & 0x1F;
}

static uint8_t in(uint16_t port) { return (port & 0xFF) == 0x0C ? S->ay.regs[S->ay.latch & 15] : 0; }

static void out(uint16_t port, uint8_t d)
{
    if ((port & 0xFF) == 0x08)
        S->ay.latch = d;
    else if ((port & 0xFF) == 0x09 && S->ay.latch < 16)
        ay_write(&S->ay, d);
}

static void map(void)
{
    CPU->read = rd, CPU->write = wr, CPU->in = in, CPU->out = out;
    z80_map(CPU, 0x0000, 0x5FFF, arc.rom[R_CPU], NULL);
    z80_map(CPU, 0x6000, 0x6BFF, S->ram, S->ram);
    z80_map(CPU, 0x8000, 0x83FF, S->ram2, S->ram2);
    z80_map(CPU, 0x8800, 0x8BFF, S->big, S->big);
    z80_map(CPU, 0x9000, 0x93FF, S->vram, S->vram);
    z80_map(CPU, 0x9400, 0x97FF, S->vram, S->vram);
    z80_map(CPU, 0x9800, 0x9BFF, S->misc, S->misc);
    z80_map(CPU, 0x9C00, 0x9FFF, S->cram, NULL);
}

static bool init(void)
{
    static const arc_gfx_layout_t char_layout = {
        8, 8, 2, 1024, {0, 0x2000 * 8}, {0, 1, 2, 3, 4, 5, 6, 7}, {0, 8, 16, 24, 32, 40, 48, 56}, 64};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 2, 256, {0, 0x2000 * 8}, {0, 1, 2, 3, 4, 5, 6, 7, 64, 65, 66, 67, 68, 69, 70, 71},
        {0, 8, 16, 24, 32, 40, 48, 56, 128, 136, 144, 152, 160, 168, 176, 184}, 256};
    static const arc_gfx_layout_t big_layout = {
        8, 8, 2, 256, {0, 0x800 * 8}, {0, 1, 2, 3, 4, 5, 6, 7}, {0, 8, 16, 24, 32, 40, 48, 56}, 64};
    if (!arc_decode_gfx(&chars, arc.rom[R_TILES], &char_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_TILES], &sprite_layout) ||
        !arc_decode_gfx(&big_chars, arc.rom[R_BIG], &big_layout))
        return false;
    for (int i = 0; i < 96; i++)
        arc.palette[i] = arc_rgb332(arc.rom[R_PROM][i]), pens[i] = i;
    arc.palette_dirty = true;
    map();
    return true;
}

static void reset(void) { ay_reset(&S->ay); }

// 60 pictures a second; the interrupt (NMI) comes as the beam leaves the picture, if the latch allows it
static void frame(uint32_t buttons)
{
    pressed = buttons;
    if (S->nmi_mask)
        z80_nmi(CPU);
    z80_run(CPU, FRAME_CYCLES);
}

// Draws at a place on the 256x256 raster, also where it comes back in at the other side; lines 16 to 239 show
static void draw_wrapped(uint8_t *fb, int pitch, const arc_gfx_t *gfx, int code, const uint8_t *colour, bool flipx,
                         bool flipy, int x, int y)
{
    static const arc_clip_t full = {0, 0, 255, 223};
    x &= 255, y &= 255;
    for (int wx = 0; wx <= (x > 256 - gfx->width ? 256 : 0); wx += 256)
        for (int wy = 0; wy <= (y > 256 - gfx->height ? 256 : 0); wy += 256)
            arc_draw_mask(fb, pitch, &full, gfx, code, colour, -1, flipx, flipy, x - wx, y - wy - 16);
}

static void draw_sprites(uint8_t *fb, int pitch)
{
    static const arc_clip_t full = {0, 0, 255, 223};
    const state_t *s = S;
    for (int offs = 0x1C; offs >= 0; offs -= 4) // The first one ends up on top
    {
        const uint8_t *o = s->misc + 0x80 + offs;
        int x = o[3] + 1, y = 240 - o[2]; // One pixel to the right: seen on several boards, MAME notes
        bool flipx = o[0] & 0x40, flipy = o[0] & 0x80;
        if (s->flip_x)
            x = 242 - x, flipx = !flipx;
        if (s->flip_y)
            y = 240 - y, flipy = !flipy;
        arc_draw_mask(fb, pitch, &full, &sprites, (o[1] & 0x10) << 3 | (o[1] & 0x20) << 1 | (o[0] & 0x3F),
                      pens + (o[1] & 0x0F) * 4, -1, flipx, flipy, x, y - 16);
    }
}

// The big sprite: 16x16 characters, the lower right quarter of a 256x256 plane that wraps around the raster
static void draw_big(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    const uint8_t *ctrl = s->misc + 0xDC;
    uint8_t x = ctrl[3] - 8, y = ctrl[2];
    bool flipx = ctrl[1] & 0x10, flipy = ctrl[1] & 0x20;
    if (flipx)
        x = 0x80 - x;
    if (flipy)
        y = 0x80 - y;
    flipy ^= s->flip_y;
    for (int r = 0; r < 16; r++)
        for (int c = 0; c < 16; c++)
        {
            int px = 128 + c * 8, py = 128 + r * 8;
            draw_wrapped(fb, pitch, &big_chars, s->big[r << 4 | c] | (ctrl[1] & 0x08) << 5, pens + 64 + (ctrl[1] & 7) * 4,
                         flipx, flipy, flipx ? 248 - px + x : px - x, flipy ? 248 - py + y : py - y);
        }
}

static void render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    for (int y = 0; y < 224; y++)
        memset(fb + y * pitch, 0, 256);
    for (int row = 0; row < 32; row++)
        for (int col = 0; col < 32; col++)
        {
            int i = row * 32 + col;
            bool flipx = s->cram[i] & 0x40, flipy = s->cram[i] & 0x80;
            if (flipy) // Upside down swaps the two characters of a row pair as well
                i ^= 0x20;
            uint8_t attr = s->cram[i];
            int x = col * 8, y = (row * 8 - s->misc[col]) & 255;
            if (s->flip_x)
                x = 248 - x, flipx = !flipx;
            if (s->flip_y)
                y = 248 - y, flipy = !flipy;
            draw_wrapped(fb, pitch, &chars, (attr & 0x10) << 5 | (attr & 0x20) << 3 | s->vram[i], pens + (attr & 0x0F) * 4,
                         flipx, flipy, x, y);
        }
    if (s->misc[0xDC] & 1) // The big sprite goes under the others, or over them
        draw_big(fb, pitch), draw_sprites(fb, pitch);
    else
        draw_sprites(fb, pitch), draw_big(fb, pitch);
}

// The voice: counters step through the ROM half a byte at a time and feed a 4-bit DAC, whose level a second
// latch scales. A byte of 70h sends the counters to where the sound chip's second port points.
static void audio(int16_t *out, int count)
{
    state_t *s = S;
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    ay_mix(&s->ay, AY_CLOCK, mix, count, arc.sample_rate);
    const uint8_t *rom = arc.rom[R_VOICE];
    uint32_t period = (256 - s->voice_rate) * (uint32_t)arc.sample_rate;
    for (int i = 0; i < count; i++)
    {
        for (s->voice_frac += VOICE_CLOCK; s->voice_frac >= period; s->voice_frac -= period)
        {
            uint8_t data = rom[s->voice_at >> 1 & 0x1FFF];
            s->voice_out = (s->voice_at & 1) ? data & 0x0F : data >> 4;
            if (s->voice_on)
                s->voice_at++;
            if (data == 0x70)
                s->voice_at = s->ay.regs[15] * 64;
        }
        // MAME's levels: 0.5 for the sound chip; the DAC swings both ways around zero, at 0.5 times the volume latch
        out[i] = mix[i] * 3 / 4 + (s->voice_out * 2 - 16) * s->voice_volume * 16384 / (16 * 31);
    }
}

static const arc_dip_t dips[] = {
    {"Lives", "3|4|5|6", 0, 0x03, {0x00, 0x01, 0x02, 0x03}},
    {"Bonus life", "7000|10000|15000|20000", 0, 0x0C, {0x00, 0x04, 0x08, 0x0C}},
    {"Coins per game", "1|2|Two games a coin", 0, 0x70, {0x00, 0x10, 0x20}},
    {0},
};

static const arc_board_t board = {
    .width = 256, .height = 224, .rotate = 270, .fps = 60.0f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = map,
    .dips = dips, .dip_default = {0x80},
};

static const arc_rom_t ckong_roms[] = {
    {"falcon7", 0x2171cac3, R_CPU, 0x0000, 0x1000},  {"falcon8", 0x88b83ff7, R_CPU, 0x1000, 0x1000},
    {"falcon9", 0xcff2af47, R_CPU, 0x2000, 0x1000},  {"falcon10", 0x6b2ecf23, R_CPU, 0x3000, 0x1000},
    {"falcon11", 0x327dcadf, R_CPU, 0x4000, 0x1000}, {"falcon6", 0xa8916dc8, R_TILES, 0x0000, 0x1000},
    {"falcon5", 0xcd3b5dde, R_TILES, 0x1000, 0x1000}, {"falcon4", 0xb62a0367, R_TILES, 0x2000, 0x1000},
    {"falcon3", 0x61122c5e, R_TILES, 0x3000, 0x1000}, {"falcon2", 0xf67c80f1, R_BIG, 0x0000, 0x0800},
    {"falcon1", 0x80eb517d, R_BIG, 0x0800, 0x0800},  {"ck6v.bin", 0x751c3325, R_PROM, 0x00, 0x20},
    {"ck6u.bin", 0xab1940fa, R_PROM, 0x20, 0x20},    {"ck6t.bin", 0xb4e827a5, R_PROM, 0x40, 0x20},
    {"falcon13", 0x5f0bcdfb, R_VOICE, 0x0000, 0x1000}, {"falcon12", 0x9003ffbd, R_VOICE, 0x1000, 0x1000},
    {0}};

const arc_game_t arc_ckong = {
    "ckong", NULL, "Crazy Kong", &board, 0, ckong_roms,
    {[R_CPU] = 0x6000, [R_TILES] = 0x4000, [R_BIG] = 0x1000, [R_PROM] = 0x60, [R_VOICE] = 0x2000}};
