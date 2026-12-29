// Capcom 1942 board: two Z80s, two AY-3-8910s, a scrolling background, 32 sprites, a character layer.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/capcom/1942.cpp and 1942_v.cpp (BSD-3-Clause, Paul Leaman, Couriersud).
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_SOUND, R_CHARS = 3, R_TILES, R_SPRITES, R_PROM, R_BANKS };
enum { P_RGB = 0, P_CHAR = 0x300, P_TILE = 0x400, P_SPRITE = 0x500, P_IRQ = 0x600 }; // Inside R_PROM

#define LINES       262
#define LINE_CYCLES 192 // 12 MHz / 4 = 3 MHz for both CPUs, 384 pixels of 6 MHz per line
#define FIRST_LINE  240 // MAME counts a frame from where the beam leaves the picture
#define AY_CLOCK    1500000

typedef struct
{
    uint8_t ram[0x1000], fg[0x800], bg[0x400], spr[0x80], sound_ram[0x800];
    uint8_t scroll[2], pal_bank, bank, flip, sound_reset, latch, started;
    ay_t ay[2];
} state_t;

#define S     ((state_t *)arc.state)
#define MAIN  (&arc.cpu[0])
#define SOUND (&arc.cpu[1])

static arc_gfx_t chars, tiles, sprites;
static uint8_t fg_pens[256], bg_pens[4][256], spr_pens[256];
static uint32_t pressed;

static void set_bank(void) { z80_map(MAIN, 0x8000, 0xBFFF, arc.rom[R_BANKS] + S->bank * 0x4000, NULL); }

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0xFF;
    switch (a)
    {
    case 0xC000:
        if (pressed & ARC_START) v &= ~0x01;
        if (pressed & ARC_START2) v &= ~0x02;
        if (pressed & ARC_COIN) v &= ~0x80;
        return v;
    case 0xC001:
        if (pressed & ARC_RIGHT) v &= ~0x01;
        if (pressed & ARC_LEFT) v &= ~0x02;
        if (pressed & ARC_DOWN) v &= ~0x04;
        if (pressed & ARC_UP) v &= ~0x08;
        if (pressed & ARC_FIRE) v &= ~0x10;
        if (pressed & ARC_FIRE2) v &= ~0x20;
        return v;
    case 0xC002: return 0xFF; // Second player's stick, for a cocktail table
    case 0xC003: return arc.dip[0];
    case 0xC004: return arc.dip[1];
    }
    if (a >= 0xCC00 && a < 0xCC80)
        return S->spr[a - 0xCC00];
    return 0;
}

static void wr(uint16_t a, uint8_t d)
{
    switch (a)
    {
    case 0xC800: S->latch = d; break;
    case 0xC802:
    case 0xC803: S->scroll[a & 1] = d; break;
    case 0xC804:
        S->flip = d >> 7;
        if (d & 0x10)
            z80_reset(SOUND);
        S->sound_reset = d >> 4 & 1;
        break;
    case 0xC805: S->pal_bank = d & 3; break;
    case 0xC806: S->bank = d & 3, set_bank(); break;
    default:
        if (a >= 0xCC00 && a < 0xCC80)
            S->spr[a - 0xCC00] = d;
    }
}

static uint8_t sound_rd(uint16_t a) { return a == 0x6000 ? S->latch : 0; }

static void sound_wr(uint16_t a, uint8_t d)
{
    if (a != (a & 0xC001) || !(a & 0x8000))
        return;
    ay_t *ay = &S->ay[a >> 14 & 1];
    if (!(a & 1))
        ay->latch = d;
    else if (ay->latch < 16)
        ay_write(ay, d);
}

static void map(void)
{
    MAIN->read = rd, MAIN->write = wr;
    z80_map(MAIN, 0x0000, 0x7FFF, arc.rom[R_CPU], NULL);
    z80_map(MAIN, 0xD000, 0xD7FF, S->fg, S->fg);
    z80_map(MAIN, 0xD800, 0xDBFF, S->bg, S->bg);
    z80_map(MAIN, 0xE000, 0xEFFF, S->ram, S->ram);
    set_bank();
    SOUND->read = sound_rd, SOUND->write = sound_wr;
    z80_map(SOUND, 0x0000, 0x3FFF, arc.rom[R_SOUND], NULL);
    z80_map(SOUND, 0x4000, 0x47FF, S->sound_ram, S->sound_ram);
}

static bool init(void)
{
    static const arc_gfx_layout_t char_layout = {
        8, 8, 2, 512, {4, 0}, {0, 1, 2, 3, 8, 9, 10, 11}, {0, 16, 32, 48, 64, 80, 96, 112}, 128};
    static const arc_gfx_layout_t tile_layout = {
        16, 16, 3, 512, {0, 0x4000 * 8, 0x8000 * 8},
        {0, 1, 2, 3, 4, 5, 6, 7, 128, 129, 130, 131, 132, 133, 134, 135},
        {0, 8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96, 104, 112, 120}, 256};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 4, 512, {0x8000 * 8 + 4, 0x8000 * 8, 4, 0},
        {0, 1, 2, 3, 8, 9, 10, 11, 256, 257, 258, 259, 264, 265, 266, 267},
        {0, 16, 32, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 224, 240}, 512};
    if (!arc_decode_gfx(&chars, arc.rom[R_CHARS], &char_layout) ||
        !arc_decode_gfx(&tiles, arc.rom[R_TILES], &tile_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_SPRITES], &sprite_layout))
        return false;
    const uint8_t *prom = arc.rom[R_PROM];
    for (int i = 0; i < 256; i++)
    {
        uint32_t rgb = 0;
        for (int gun = 0; gun < 3; gun++)
        {
            uint8_t v = prom[P_RGB + gun * 256 + i];
            rgb = rgb << 8 | (0x0E * (v & 1) + 0x1F * (v >> 1 & 1) + 0x43 * (v >> 2 & 1) + 0x8F * (v >> 3 & 1));
        }
        arc.palette[i] = rgb;
        // Characters use colours 128 up, sprites 64 up, the background 0 to 63 in four banks
        fg_pens[i] = 0x80 | prom[P_CHAR + i];
        spr_pens[i] = 0x40 | prom[P_SPRITE + i];
        for (int bank = 0; bank < 4; bank++)
            bg_pens[bank][i] = bank << 4 | prom[P_TILE + i];
    }
    memset(arc.rom[R_BANKS] + 0x6000, 0xFF, 0x2000); // Empty sockets
    memset(arc.rom[R_BANKS] + 0xC000, 0xFF, 0x4000);
    map();
    return true;
}

static void reset(void)
{
    ay_reset(&S->ay[0]), ay_reset(&S->ay[1]);
    set_bank();
}

static void restored(void) { set_bank(); }

// A PROM on the board says on which lines the CPUs are interrupted: twice a frame the main one, four times the other
static void ARC_HOT frame(uint32_t buttons)
{
    const uint8_t *irq_prom = arc.rom[R_PROM] + P_IRQ;
    pressed = buttons;
    for (int i = 0; i < LINES; i++)
    {
        int line = (FIRST_LINE + i) % LINES;
        uint8_t irq = (S->started || line < FIRST_LINE) ? irq_prom[line & 0xFF] : 0;
        if (irq & 8) // The PROM also picks the address: RST 08h in mid-picture, RST 10h at the bottom
            z80_irq_hold(MAIN), MAIN->r.irq_vector = 0xC7 | (irq << 3 & 0x18);
        if ((irq & 4) && !S->sound_reset)
            z80_irq_hold(SOUND);
        z80_run(MAIN, LINE_CYCLES);
        if (!S->sound_reset)
            z80_run(SOUND, LINE_CYCLES);
    }
    S->started = 1;
}

// The sprite hardware picks, line by line, which 24 of the 32 sprites it looks at, and how tall each one is.
// This follows the board's counters as MAME's 1942_v.cpp describes them. Earlier sprites win, so draw backwards.
static void ARC_HOT draw_sprites(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    const bool flip = s->flip;
    for (int y = 16; y < 240; y++)
    {
        uint8_t *row = fb + (y - 16) * pitch;
        uint8_t v = flip ? ~(y - 1) : y - 1;
        for (int h = 496; h >= 128; h -= 16)
        {
            bool cnt4 = (h >> 8 & 1) != (~h >> 7 & 1);
            bool cnt3 = ((v >> 7) && cnt4) != (~h >> 7 & 1);
            const uint8_t *o = s->spr + (((h >> 4 & 7) | cnt3 << 3 | cnt4 << 4) << 2);
            uint8_t beta = (uint8_t)((uint8_t)~v + (flip ? 0x01 : 0xFF)) + o[2];
            static const uint8_t length_mask[4] = {0xF0, 0xE0, 0xC0, 0x00};
            if ((uint8_t)~beta > (uint8_t)~o[2] || (beta & length_mask[o[1] >> 6]) != length_mask[o[1] >> 6])
                continue;
            int code = (o[0] & 0x7F) + ((o[1] & 0x20) << 2) + ((o[0] & 0x80) << 1);
            int sx = o[3] - 0x10 * (o[1] & 0x10), sy = o[2], dir = 16;
            const uint8_t *pens = spr_pens + (o[1] & 0x0F) * 16;
            if (flip)
                sx = 240 - sx, sy = 240 - sy, dir = -16;
            int i = o[1] >> 6; // Double and quadruple height: the next sprites of the set, stacked
            if (i == 2)
                i = 3;
            for (; i >= 0; i--)
            {
                int ty = y - (sy + i * dir);
                if (ty < 0 || ty > 15)
                    continue;
                const uint8_t *src = sprites.pixels + ((code + i) & 511) * 256 + (flip ? 15 - ty : ty) * 16;
                for (int px = 0; px < 16; px++)
                {
                    int x = sx + px, p = src[flip ? 15 - px : px];
                    if (p != 15 && x >= 0 && x < 256)
                        row[x] = pens[p];
                }
            }
        }
    }
}

static void ARC_HOT render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 255, 223};
    const bool flip = s->flip;
    int scroll = s->scroll[0] | s->scroll[1] << 8;
    for (int col = 0; col < 32; col++) // The background is 512 pixels long and wraps
    {
        int x = (col * 16 - scroll) & 511;
        if (x > 255)
            x -= 512;
        if (x <= -16)
            continue;
        for (int r = 1; r < 15; r++)
        {
            const uint8_t *t = s->bg + (r | col << 5);
            arc_draw(fb, pitch, &full, &tiles, t[0] | (t[0x10] & 0x80) << 1, bg_pens[s->pal_bank] + (t[0x10] & 0x1F) * 8,
                     !(t[0x10] & 0x20) == flip, !(t[0x10] & 0x40) == flip, flip ? 240 - x : x,
                     (flip ? 240 - r * 16 : r * 16) - 16);
        }
    }
    draw_sprites(fb, pitch);
    for (int r = 2; r < 30; r++)
        for (int col = 0; col < 32; col++)
        {
            const uint8_t *t = s->fg + r * 32 + col;
            arc_draw_mask(fb, pitch, &full, &chars, t[0] | (t[0x400] & 0x80) << 1, fg_pens + (t[0x400] & 0x3F) * 4, -1,
                          flip, flip, flip ? 248 - col * 8 : col * 8, (flip ? 248 - r * 8 : r * 8) - 16);
        }
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    ay_mix_load(&S->ay[0], AY_CLOCK, mix, count, arc.sample_rate, AY_LOAD_10K);
    ay_mix_load(&S->ay[1], AY_CLOCK, mix, count, arc.sample_rate, AY_LOAD_10K);
    for (int i = 0; i < count; i++)
        out[i] = mix[i] / 2;
}

static const arc_dip_t dips[] = {
    {"Lives", "1|2|3|5", 0, 0xC0, {0x80, 0x40, 0xC0, 0x00}},
    {"Bonus life", "20K 80K|20K 100K|30K 80K|30K 100K", 0, 0x30, {0x30, 0x20, 0x10, 0x00}},
    {"Difficulty", "Easy|Normal|Hard|Very hard", 1, 0x60, {0x40, 0x60, 0x20, 0x00}},
    {0},
};

static const arc_board_t board = {
    .width = 256, .height = 224, .rotate = 270, .fps = 59.637f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = restored,
    .dips = dips, .dip_default = {0xF7, 0xFF},
};

#define REST                                                                                                       \
    {"sr-01.c11", 0xbd87f06b, R_SOUND, 0x0000, 0x4000}, {"sr-02.f2", 0x6ebca191, R_CHARS, 0x0000, 0x2000},         \
    {"sr-08.a1", 0x3884d9eb, R_TILES, 0x0000, 0x2000}, {"sr-09.a2", 0x999cf6e0, R_TILES, 0x2000, 0x2000},          \
    {"sr-10.a3", 0x8edb273a, R_TILES, 0x4000, 0x2000}, {"sr-11.a4", 0x3a2726c3, R_TILES, 0x6000, 0x2000},          \
    {"sr-12.a5", 0x1bd3d8bb, R_TILES, 0x8000, 0x2000}, {"sr-13.a6", 0x658f02c4, R_TILES, 0xA000, 0x2000},          \
    {"sr-14.l1", 0x2528bec6, R_SPRITES, 0x0000, 0x4000}, {"sr-15.l2", 0xf89287aa, R_SPRITES, 0x4000, 0x4000},      \
    {"sr-16.n1", 0x024418f8, R_SPRITES, 0x8000, 0x4000}, {"sr-17.n2", 0xe2c7e489, R_SPRITES, 0xC000, 0x4000},      \
    {"sb-5.e8", 0x93ab8153, R_PROM, P_RGB, 0x100}, {"sb-6.e9", 0x8ab44f7d, R_PROM, P_RGB + 0x100, 0x100},          \
    {"sb-7.e10", 0xf4ade9a4, R_PROM, P_RGB + 0x200, 0x100}, {"sb-0.f1", 0x6047d91b, R_PROM, P_CHAR, 0x100},        \
    {"sb-4.d6", 0x4858968d, R_PROM, P_TILE, 0x100}, {"sb-8.k3", 0xf6fad943, R_PROM, P_SPRITE, 0x100},              \
    {"sb-1.k6", 0x712ac508, R_PROM, P_IRQ, 0x100}, {0}

static const arc_rom_t b_roms[] = {
    {"srb-03.m3", 0xd9dafcc3, R_CPU, 0x0000, 0x4000}, {"srb-04.m4", 0xda0cf924, R_CPU, 0x4000, 0x4000},
    {"srb-05.m5", 0xd102911c, R_BANKS, 0x0000, 0x4000}, {"srb-06.m6", 0x466f8248, R_BANKS, 0x4000, 0x2000},
    {"srb-07.m7", 0x0d31038c, R_BANKS, 0x8000, 0x4000}, REST};

static const arc_rom_t a_roms[] = {
    {"sra-03.m3", 0x40201bab, R_CPU, 0x0000, 0x4000}, {"sr-04.m4", 0xa60ac644, R_CPU, 0x4000, 0x4000},
    {"sr-05.m5", 0x835f7b24, R_BANKS, 0x0000, 0x4000}, {"sr-06.m6", 0x821c6481, R_BANKS, 0x4000, 0x2000},
    {"sr-07.m7", 0x5df525e1, R_BANKS, 0x8000, 0x4000}, REST};

static const arc_rom_t first_roms[] = {
    {"sr-03.m3", 0x612975f2, R_CPU, 0x0000, 0x4000}, {"sr-04.m4", 0xa60ac644, R_CPU, 0x4000, 0x4000},
    {"sr-05.m5", 0x835f7b24, R_BANKS, 0x0000, 0x4000}, {"sr-06.m6", 0x821c6481, R_BANKS, 0x4000, 0x2000},
    {"sr-07.m7", 0x5df525e1, R_BANKS, 0x8000, 0x4000}, REST};

#define SIZES                                                                                                      \
    {[R_CPU] = 0x8000, [R_SOUND] = 0x4000, [R_CHARS] = 0x2000, [R_TILES] = 0xC000, [R_SPRITES] = 0x10000,          \
     [R_PROM] = 0x700, [R_BANKS] = 0x10000}
const arc_game_t arc_1942 = {"1942", NULL, "1942 (revision B)", &board, 0, b_roms, SIZES};
const arc_game_t arc_1942a = {"1942a", "1942", "1942 (revision A)", &board, 0, a_roms, SIZES};
const arc_game_t arc_1942b = {"1942b", "1942", "1942 (first version)", &board, 0, first_roms, SIZES};
