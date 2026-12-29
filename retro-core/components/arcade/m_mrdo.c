// Universal Mr. Do! board: one Z80, two SN76489 sound chips, two character layers and four-colour sprites.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/universal/mrdo.cpp and mrdo_v.cpp (BSD-3-Clause, Nicola Salmoria).
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_FG = 3, R_BG, R_SPRITES, R_PROMS };
enum { V_UNIVERSAL, V_TAITO };

#define CPU_CLOCK   4100000  // 8.2 MHz crystal / 2, for the sound chips as well
#define LINES       262      // Of 312 pixels at 4.9 MHz; lines 32 to 223 and pixels 8 to 247 are on the screen
#define LINE_CYCLES ((uint32_t)(65536.0 * CPU_CLOCK * 312 / 4900000))  // 261.06 cycles, 16 fraction bits
#define LEFT        8
#define TOP         32

typedef struct
{
    uint8_t ram[0x1000], bg[0x800], fg[0x800], spr[0x100];
    uint8_t flip, scroll_x, scroll_y, pal;
    uint32_t frac;
    sn_t sn[2];
} state_t;

#define S    ((state_t *)arc.state)
#define MAIN (&arc.cpu[0])

static arc_gfx_t fg_tiles, bg_tiles, sprites;
static uint32_t pressed;
static uint8_t tile_pens[256], sprite_pens[64];
static bool taito;

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0xFF;
    switch (a)
    {
    case 0x9803:
        // A logic chip (PAL16R6) that the program asks for values. Taito's version answers from what was last
        // written to the front layer. Universal's own is not worked out: as in MAME, it gets the byte the
        // program compares the answer with, which is the one HL points at
        return taito ? S->pal : arc.rom[R_CPU][MAIN->r.hl.w & 0x7FFF];
    case 0xA000:
        if (pressed & ARC_LEFT) v &= ~0x01;
        if (pressed & ARC_DOWN) v &= ~0x02;
        if (pressed & ARC_RIGHT) v &= ~0x04;
        if (pressed & ARC_UP) v &= ~0x08;
        if (pressed & ARC_FIRE) v &= ~0x10;
        if (pressed & ARC_START) v &= ~0x20;
        if (pressed & ARC_START2) v &= ~0x40;
        return v;
    case 0xA001: return (pressed & ARC_COIN) ? 0xBF : 0xFF;
    case 0xA002: return arc.dip[0];
    case 0xA003: return arc.dip[1];
    }
    return 0;
}

static void wr(uint16_t a, uint8_t d)
{
    state_t *s = S;
    if (a >= 0x8800 && a < 0x9000)
    {
        s->fg[a & 0x7FF] = d;
        if (taito) // The chip's equations, read out of a dump of it (MAME)
        {
            int in = d & 0xFB; // Inputs 2 to 9 are data bits 7 to 0; the one on bit 2 is in no equation
            int t1 = in == 0xA1, t2 = in == 0x32, t3 = in == 0xC9, t4 = in == 0x6B;
            s->pal = ~(t1 << 1 | (t1 | t2) << 2 | (t1 | t3) << 3 | t1 << 4 | (t1 | t3) << 5 | (t3 | t4) << 6);
        }
    }
    else if (a >= 0x9000 && a < 0x9100)
        s->spr[a & 0xFF] = d;
    else if (a == 0x9800)
        s->flip = d & 1;
    else if (a == 0x9801 || a == 0x9802)
        sn_write(&s->sn[a - 0x9801], d);
    else if (a >= 0xF800)
        s->scroll_y = s->flip ? -d : d; // The board does not turn this one over with the picture
    else if (a >= 0xF000)
        s->scroll_x = d;
}

static bool init(void)
{
#define X8(n)  n + 7, n + 6, n + 5, n + 4, n + 3, n + 2, n + 1, n
#define X4(n)  n + 3, n + 2, n + 1, n
#define ROW8(n) n, n + 8, n + 16, n + 24, n + 32, n + 40, n + 48, n + 56
#define ROW16(n) n, n + 32, n + 64, n + 96, n + 128, n + 160, n + 192, n + 224
    static const arc_gfx_layout_t char_layout = {8, 8, 2, 512, {0, 0x1000 * 8}, {X8(0)}, {ROW8(0)}, 64};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 2, 128, {4, 0}, {X4(0), X4(8), X4(16), X4(24)}, {ROW16(0), ROW16(256)}, 512};
    taito = arc.game->variant == V_TAITO;
    if (!arc_decode_gfx(&fg_tiles, arc.rom[R_FG], &char_layout) || !arc_decode_gfx(&bg_tiles, arc.rom[R_BG], &char_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_SPRITES], &sprite_layout))
        return false;
    // 256 colours: each gun has four resistors (150, 120, 100 and 75 ohm) behind diodes, against 220 ohm to ground.
    // Two bits come from one PROM, picked by the top of the colour number, two from the other, picked by the bottom
    const uint8_t *prom = arc.rom[R_PROMS];
    static const float ohms[4] = {150, 120, 100, 75};
    float pot[16];
    int weight[16];
    for (int i = 15; i >= 0; i--)
    {
        float par = 0;
        for (int bit = 0; bit < 4; bit++)
            if (i >> bit & 1)
                par += 1.0f / ohms[bit];
        pot[i] = par ? 220 / (220 + 1 / par) - 0.7f : 0;
        weight[i] = 0xFF * pot[i] / pot[15];
        if (weight[i] < 0)
            weight[i] = 0;
    }
    for (int i = 0; i < 256; i++)
    {
        uint8_t high = prom[(i >> 3 & 0x1C) + (i & 3) + 0x20], low = prom[(i & 0x1C) + (i & 3)];
        uint32_t rgb = 0;
        for (int gun = 0; gun < 3; gun++)
            rgb = rgb << 8 | weight[(high >> gun * 2 & 3) | (low >> gun * 2 & 3) << 2];
        arc.palette[i] = rgb;
        tile_pens[i] = i;
    }
    arc.palette_dirty = true;
    for (int i = 0; i < 64; i++) // Sprites: a third PROM picks from the same 256, a nibble for each colour
    {
        uint8_t c = prom[0x40 + (i & 0x1F)];
        c = (i & 0x20) ? c >> 4 : c & 0x0F;
        sprite_pens[i] = c + ((c & 0x0C) << 3);
    }
    MAIN->read = rd, MAIN->write = wr;
    z80_map(MAIN, 0x0000, 0x7FFF, arc.rom[R_CPU], NULL);
    z80_map(MAIN, 0x8000, 0x87FF, S->bg, S->bg);
    z80_map(MAIN, 0x8800, 0x8FFF, S->fg, taito ? NULL : S->fg);
    z80_map(MAIN, 0xE000, 0xEFFF, S->ram, S->ram);
    return true;
}

static void reset(void)
{
    sn_reset(&S->sn[0]), sn_reset(&S->sn[1]);
    for (int v = 0x9F; v <= 0xFF; v += 0x20) // All voices off until the program sets them, not a burst at power-on
        sn_write(&S->sn[0], v), sn_write(&S->sn[1], v);
    S->pal = 0xFF;
}

static void ARC_HOT frame(uint32_t buttons)
{
    state_t *s = S;
    pressed = buttons;
    z80_irq_hold(MAIN); // The beam leaves the picture
    for (int i = 0; i < LINES; i++)
    {
        s->frac += LINE_CYCLES;
        z80_run(MAIN, s->frac >> 16);
        s->frac &= 0xFFFF;
    }
}

// One layer of 32 x 32 characters: colours in the first half of its memory, characters in the second.
// It wraps around at 256 pixels each way.
static void ARC_HOT draw_layer(uint8_t *fb, int pitch, const uint8_t *ram, const arc_gfx_t *gfx, int scroll_x, int scroll_y)
{
    static const arc_clip_t full = {0, 0, 239, 191};
    bool flip = S->flip;
    for (int row = 0; row < 32; row++)
        for (int col = 0; col < 32; col++)
        {
            uint8_t attr = ram[row * 32 + col];
            int code = ram[row * 32 + col + 0x400] | (attr & 0x80) << 1;
            int x = (flip ? 248 - col * 8 + scroll_x : col * 8 - scroll_x) & 0xFF;
            int y = (flip ? 248 - row * 8 + scroll_y : row * 8 - scroll_y) & 0xFF;
            for (int wy = y > 248 ? y - 256 : y; wy <= y; wy += 256)
                for (int wx = x > 248 ? x - 256 : x; wx <= x; wx += 256)
                {
                    if (wx + 7 < LEFT || wx >= LEFT + 240 || wy + 7 < TOP || wy >= TOP + 192)
                        continue;
                    if (attr & 0x40) // Solid: colour 0 of this character is drawn as well
                        arc_draw(fb, pitch, &full, gfx, code, tile_pens + (attr & 0x3F) * 4, flip, flip, wx - LEFT, wy - TOP);
                    else
                        arc_draw_mask(fb, pitch, &full, gfx, code, tile_pens + (attr & 0x3F) * 4, -1, flip, flip,
                                      wx - LEFT, wy - TOP);
                }
        }
}

static void ARC_HOT render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 239, 191};
    for (int y = 0; y < 192; y++)
        memset(fb + y * pitch, 0, 240);
    draw_layer(fb, pitch, s->bg, &bg_tiles, s->scroll_x, s->scroll_y);
    draw_layer(fb, pitch, s->fg, &fg_tiles, 0, 0);
    for (int n = 0xFC; n >= 0; n -= 4) // 64 sprites, the last drawn first; line 0 means off
    {
        const uint8_t *p = s->spr + n;
        if (p[1])
            arc_draw_mask(fb, pitch, &full, &sprites, p[0] & 0x7F, sprite_pens + (p[2] & 0x0F) * 4, -1, p[2] & 0x10,
                          p[2] & 0x20, p[3] - LEFT, 256 - p[1] - TOP);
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
    {"Lives", "2|3|4|5", 0, 0xC0, {0x00, 0xC0, 0x80, 0x40}},
    {"Difficulty", "Easy|Medium|Hard|Hardest", 0, 0x03, {0x03, 0x02, 0x01, 0x00}},
    {"Special", "Easy|Hard", 0, 0x08, {0x08, 0x00}},
    {"Extra", "Easy|Hard", 0, 0x10, {0x10, 0x00}},
    {0},
};

static const arc_board_t board = {
    .width = 240, .height = 192, .rotate = 270, .fps = 59.943f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio,
    .dips = dips, .dip_default = {0xDF, 0xFF},
};

#define MRDO(name, p1, c1, p2, c2, p3, c3, p4, c4, g1, gc1, g2, gc2)                                        \
    static const arc_rom_t name##_roms[] = {                                                               \
        {p1, c1, R_CPU, 0x0000, 0x2000},                 {p2, c2, R_CPU, 0x2000, 0x2000},                  \
        {p3, c3, R_CPU, 0x4000, 0x2000},                 {p4, c4, R_CPU, 0x6000, 0x2000},                  \
        {g1, gc1, R_FG, 0x0000, 0x1000},                 {g2, gc2, R_FG, 0x1000, 0x1000},                  \
        {"r8-08.bin", 0xdbdc9ffa, R_BG, 0x0000, 0x1000}, {"n8-07.bin", 0x4b9973db, R_BG, 0x1000, 0x1000},  \
        {"h5-05.bin", 0xe1218cc5, R_SPRITES, 0x0000, 0x1000}, {"k5-06.bin", 0xb1f68b04, R_SPRITES, 0x1000, 0x1000}, \
        {"u02--2.bin", 0x238a65d7, R_PROMS, 0x0000, 0x0020}, {"t02--3.bin", 0xae263dc0, R_PROMS, 0x0020, 0x0020}, \
        {"f10--1.bin", 0x16ee4ca2, R_PROMS, 0x0040, 0x0020}, {0}}

MRDO(mrdo, "a4-01.bin", 0x03dcfba2, "c4-02.bin", 0x0ecdd39c, "e4-03.bin", 0x358f5dc2, "f4-04.bin", 0xf4190cfc,
     "s8-09.bin", 0xaa80c5b6, "u8-10.bin", 0xd20ec85b);
MRDO(mrdot, "d1", 0x3dcd9359, "d2", 0x710058d8, "d3", 0x467d12d8, "d4", 0xfce9afeb, "d9", 0xde4cfe66, "d10", 0xa6c2f38b);

#define SIZES {[R_CPU] = 0x8000, [R_FG] = 0x2000, [R_BG] = 0x2000, [R_SPRITES] = 0x2000, [R_PROMS] = 0x0060}
const arc_game_t arc_mrdo = {"mrdo", NULL, "Mr. Do!", &board, V_UNIVERSAL, mrdo_roms, SIZES};
const arc_game_t arc_mrdot = {"mrdot", "mrdo", "Mr. Do! (Taito)", &board, V_TAITO, mrdot_roms, SIZES};
