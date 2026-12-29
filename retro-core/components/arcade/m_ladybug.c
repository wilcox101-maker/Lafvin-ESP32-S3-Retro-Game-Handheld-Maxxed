// Universal Lady Bug board (8106): one Z80, two SN76489 sound chips, one character layer and sprites of two sizes.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/universal/ladybug.cpp and ladybug_video.cpp (BSD-3-Clause, Nicola Salmoria).
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_TILES = 3, R_SPRITES, R_PROMS };

#define CPU_CLOCK   4000000  // For the sound chips as well
#define LINES       262      // Of 312 pixels at 4.914 MHz; lines 32 to 223 and pixels 8 to 247 are on the screen
#define LINE_CYCLES ((uint32_t)(65536.0 * CPU_CLOCK * 312 / 4914000))
#define LEFT        8
#define TOP         32

typedef struct
{
    uint8_t ram[0x1000], bg[0x800], spr[0x400];
    uint8_t flip, blank, coin;
    uint32_t frac;
    sn_t sn[2];
} state_t;

#define S    ((state_t *)arc.state)
#define MAIN (&arc.cpu[0])

static arc_gfx_t tiles, sprites, small_sprites;
static uint32_t pressed;
static uint8_t tile_pens[32], sprite_pens[64];

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0xFF;
    if (a >= 0xD000 && a < 0xD800)
        return S->bg[a & 0x7FF];
    switch (a)
    {
    case 0x9000:
    case 0x9001: // A table cabinet has a second stick here; an upright reads the one stick twice
        if (pressed & ARC_LEFT) v &= ~0x01;
        if (pressed & ARC_DOWN) v &= ~0x02;
        if (pressed & ARC_RIGHT) v &= ~0x04;
        if (pressed & ARC_UP) v &= ~0x08;
        if (a == 0x9001) // The board has no interrupt for the end of the picture: the program watches these two bits
            return (v & 0x3F) | (S->blank ? 0x80 : 0x40);
        if (pressed & ARC_START) v &= ~0x20;
        if (pressed & ARC_START2) v &= ~0x40;
        return v;
    case 0x9002: return arc.dip[0];
    case 0x9003: return arc.dip[1];
    case 0xE000: return 0xFF;
    }
    return 0;
}

static void wr(uint16_t a, uint8_t d)
{
    state_t *s = S;
    switch (a >> 12)
    {
    case 0x7:
        if (a < 0x7400)
            s->spr[a & 0x3FF] = d;
        break;
    case 0xA:
        if (a == 0xA000)
            s->flip = d & 1;
        break;
    case 0xB: sn_write(&s->sn[0], d); break;
    case 0xC: sn_write(&s->sn[1], d); break;
    case 0xD:
        if (a < 0xD800)
            s->bg[a & 0x7FF] = d;
        break;
    }
}

static uint8_t reversed4(uint8_t v) { return (v & 1) << 3 | (v & 2) << 1 | (v & 4) >> 1 | (v & 8) >> 3; }

static bool init(void)
{
#define X8(n)    n + 7, n + 6, n + 5, n + 4, n + 3, n + 2, n + 1, n
#define ROW8(n)  n, n + 8, n + 16, n + 24, n + 32, n + 40, n + 48, n + 56
#define PAIRS(n) n, n + 2, n + 4, n + 6, n + 8, n + 10, n + 12, n + 14
#define UP8(n)   n + 112, n + 96, n + 80, n + 64, n + 48, n + 32, n + 16, n
    static const arc_gfx_layout_t char_layout = {8, 8, 2, 512, {0, 0x1000 * 8}, {X8(0)}, {ROW8(0)}, 64};
    static const arc_gfx_layout_t sprite_layout = {16, 16, 2, 128, {1, 0}, {PAIRS(0), PAIRS(128)}, {UP8(256), UP8(0)}, 512};
    static const arc_gfx_layout_t small_layout = {8, 8, 2, 512, {1, 0}, {PAIRS(0)}, {UP8(0)}, 128};
    if (!arc_decode_gfx(&tiles, arc.rom[R_TILES], &char_layout) || !arc_decode_gfx(&sprites, arc.rom[R_SPRITES], &sprite_layout) ||
        !arc_decode_gfx(&small_sprites, arc.rom[R_SPRITES], &small_layout))
        return false;
    // 32 colours, two bits a gun through inverters and 470 and 220 ohm resistors
    const uint8_t *prom = arc.rom[R_PROMS];
    static const int ohms[2] = {470, 220};
    for (int i = 0; i < 32; i++)
    {
        uint8_t v = ~prom[i];
        arc.palette[i] = arc_resistors(ohms, 2, (v & 1) | (v >> 5 & 1) << 1) << 16 |
                         arc_resistors(ohms, 2, (v >> 2 & 1) | (v >> 6 & 1) << 1) << 8 |
                         arc_resistors(ohms, 2, (v >> 4 & 1) | (v >> 7 & 1) << 1);
        tile_pens[i] = ((i << 3) & 0x18) | ((i >> 2) & 0x07); // Characters: colour number and pixel straight to the PROM
        sprite_pens[i] = reversed4(prom[0x20 + i] & 0x0F);    // Sprites: through a second PROM, a nibble each
        sprite_pens[i + 32] = reversed4(prom[0x20 + i] >> 4);
    }
    arc.palette_dirty = true;
    MAIN->read = rd, MAIN->write = wr;
    z80_map(MAIN, 0x0000, 0x5FFF, arc.rom[R_CPU], NULL);
    z80_map(MAIN, 0x6000, 0x6FFF, S->ram, S->ram);
    return true;
}

static void reset(void)
{
    sn_reset(&S->sn[0]), sn_reset(&S->sn[1]);
    for (int v = 0x9F; v <= 0xFF; v += 0x20) // All voices off until the program sets them, not a burst at power-on
        sn_write(&S->sn[0], v), sn_write(&S->sn[1], v);
}

static void ARC_HOT frame(uint32_t buttons)
{
    state_t *s = S;
    pressed = buttons;
    bool coin = buttons & ARC_COIN;
    if (coin && !s->coin) // A coin in the left slot pulls the NMI line
        z80_nmi(MAIN);
    s->coin = coin;
    for (int i = 0; i < LINES; i++)
    {
        s->blank = i < LINES - 192; // The frame starts as the beam leaves the picture
        s->frac += LINE_CYCLES;
        z80_run(MAIN, s->frac >> 16);
        s->frac &= 0xFFFF;
    }
}

static void ARC_HOT render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 239, 191};
    bool flip = s->flip;
    for (int y = 0; y < 192; y++)
        memset(fb + y * pitch, tile_pens[0], 240);
    // 32 x 32 characters; each row can be moved sideways by a cell of the (hidden) first four rows
    for (int row = 0; row < 32; row++)
    {
        int scroll = s->bg[(row & 3) << 5 | row >> 2];
        int y = flip ? 248 - row * 8 : row * 8;
        if (y + 7 < TOP || y >= TOP + 192)
            continue;
        for (int col = 0; col < 32; col++)
        {
            uint8_t attr = s->bg[0x400 + row * 32 + col];
            int code = s->bg[row * 32 + col] | (attr & 0x08) << 5;
            int x = (flip ? 248 - col * 8 - scroll : col * 8 - scroll) & 0xFF;
            for (int wx = x > 248 ? x - 256 : x; wx <= x; wx += 256)
                arc_draw_mask(fb, pitch, &full, &tiles, code, tile_pens + (attr & 7) * 4, -1, flip, flip, wx - LEFT, y - TOP);
        }
    }
    // Sprites sit in 14 blocks of 16, one block for each 16 lines of the picture; a block ends at an empty entry.
    // The last block is drawn first, and within a block the last entry
    for (int block = 0x400 - 0x80; block >= 0x80; block -= 0x40)
    {
        int n = 0;
        while (n < 0x40 && s->spr[block + n])
            n += 4;
        while (n > 0)
        {
            n -= 4;
            const uint8_t *p = s->spr + block + n;
            if (!(p[0] & 0x80))
                continue;
            int code = p[1] | (p[2] & 0x10) << 4, y = (block >> 2) | (p[0] & 0x0F);
            const uint8_t *pens = sprite_pens + (p[2] & 0x0F) * 4;
            if (p[0] & 0x40)
                arc_draw_mask(fb, pitch, &full, &sprites, (code >> 2) & 0x7F, pens, -1, p[0] & 0x20, p[0] & 0x10,
                              p[3] - LEFT, y - 8 - TOP);
            else
                arc_draw_mask(fb, pitch, &full, &small_sprites, code, pens, -1, p[0] & 0x20, p[0] & 0x10, p[3] - LEFT,
                              y - TOP);
        }
    }
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    sn_mix(&S->sn[0], CPU_CLOCK, mix, count, arc.sample_rate), sn_mix(&S->sn[1], CPU_CLOCK, mix, count, arc.sample_rate);
    for (int i = 0; i < count; i++)
        out[i] = mix[i] / 2;
}

static const arc_dip_t dips[] = {
    {"Lives", "3|5", 0, 0x80, {0x80, 0x00}},
    {"Difficulty", "Easy|Medium|Hard|Hardest", 0, 0x03, {0x03, 0x02, 0x01, 0x00}},
    {"High score names", "10 letters|3 letters", 0, 0x04, {0x04, 0x00}},
    {"Free play", "No|Yes", 0, 0x40, {0x40, 0x00}},
    {0},
};

static const arc_board_t board = {
    .width = 240, .height = 192, .rotate = 270, .fps = 60.115f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio,
    .dips = dips, .dip_default = {0xDF, 0xFF},
};

static const arc_rom_t ladybug_roms[] = {
    {"l1.c4", 0xd09e0adb, R_CPU, 0x0000, 0x1000},     {"l2.d4", 0x88bc4a0a, R_CPU, 0x1000, 0x1000},
    {"l3.e4", 0x53e9efce, R_CPU, 0x2000, 0x1000},     {"l4.h4", 0xffc424d7, R_CPU, 0x3000, 0x1000},
    {"l5.j4", 0xad6af809, R_CPU, 0x4000, 0x1000},     {"l6.k4", 0xcf1acca4, R_CPU, 0x5000, 0x1000},
    {"l9.f7", 0x77b1da1e, R_TILES, 0x0000, 0x1000},   {"l0.h7", 0xaa82e00b, R_TILES, 0x1000, 0x1000},
    {"l8.l7", 0x8b99910b, R_SPRITES, 0x0000, 0x1000}, {"l7.m7", 0x86a5b448, R_SPRITES, 0x1000, 0x1000},
    {"10-2.k1", 0xdf091e52, R_PROMS, 0x0000, 0x0020}, {"10-1.f4", 0x40640d8f, R_PROMS, 0x0020, 0x0020}, {0}};

const arc_game_t arc_ladybug = {
    "ladybug", NULL, "Lady Bug", &board, 0, ladybug_roms,
    {[R_CPU] = 0x6000, [R_TILES] = 0x2000, [R_SPRITES] = 0x2000, [R_PROMS] = 0x0040}};
