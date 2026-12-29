// Capcom Vulgus board (84602-01A-1): two Z80s, two AY-3-8910s, a background of 16x16 tiles that scrolls both ways,
// 32 sprites, a character layer. The board 1942 grew out of.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/capcom/vulgus.cpp (BSD-3-Clause, Mirko Buffoni).
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_SOUND, R_CHARS = 3, R_TILES, R_SPRITES, R_PROM, R_IRQ };
enum { P_RGB = 0, P_CHAR = 0x300, P_SPRITE = 0x400, P_TILE = 0x500 }; // Inside R_PROM

#define LINES       262
#define LINE_CYCLES 192 // 12 MHz / 4 = 3 MHz for both CPUs, 384 pixels of 6 MHz per line
#define FIRST_LINE  240 // A frame is counted from where the beam leaves the picture
#define AY_CLOCK    1500000
#define SEE_THROUGH 47  // The character colour that shows what is behind

typedef struct
{
    uint8_t ram[0x1000], fg[0x800], bg[0x800], spr[0x80], sound_ram[0x800];
    uint8_t scroll_low[2], scroll_high[2], pal_bank, flip, latch; // scroll: [0] down the monitor's raster, [1] along it
    ay_t ay[2];
} state_t;

#define S     ((state_t *)arc.state)
#define MAIN  (&arc.cpu[0])
#define SOUND (&arc.cpu[1])

static arc_gfx_t chars, tiles, sprites;
static uint8_t fg_pens[256], bg_pens[4][256], spr_pens[256];
static uint32_t pressed;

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
    case 0xC802:
    case 0xC803: return S->scroll_low[a & 1];
    case 0xC902:
    case 0xC903: return S->scroll_high[a & 1];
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
    case 0xC803: S->scroll_low[a & 1] = d; break;
    case 0xC804: S->flip = d >> 7; break; // Bits 0 and 1 are coin counters
    case 0xC805: S->pal_bank = d & 3; break;
    case 0xC902:
    case 0xC903: S->scroll_high[a & 1] = d; break;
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
    z80_map(MAIN, 0x0000, 0x9FFF, arc.rom[R_CPU], NULL);
    z80_map(MAIN, 0xD000, 0xD7FF, S->fg, S->fg);
    z80_map(MAIN, 0xD800, 0xDFFF, S->bg, S->bg);
    z80_map(MAIN, 0xE000, 0xEFFF, S->ram, S->ram);
    SOUND->read = sound_rd, SOUND->write = sound_wr;
    z80_map(SOUND, 0x0000, 0x1FFF, arc.rom[R_SOUND], NULL);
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
        16, 16, 4, 256, {0x4000 * 8 + 4, 0x4000 * 8, 4, 0},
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
        // Characters use colours 32 up, sprites 16 up, the background the first sixteen of each quarter
        fg_pens[i] = 32 + (prom[P_CHAR + i] & 15);
        spr_pens[i] = 16 + (prom[P_SPRITE + i] & 15);
        for (int bank = 0; bank < 4; bank++)
            bg_pens[bank][i] = bank * 64 + (prom[P_TILE + i] & 15);
    }
    arc.palette_dirty = true;
    map();
    return true;
}

static void reset(void)
{
    ay_reset(&S->ay[0]), ay_reset(&S->ay[1]);
}

// A PROM on the board says on which lines the CPUs are interrupted: bit 3 the main one (bits 0 and 1 pick the
// restart it is handed: RST 10h where the picture ends), bit 2 the sound one, eight times a picture.
static void frame(uint32_t buttons)
{
    const uint8_t *irq_prom = arc.rom[R_IRQ];
    pressed = buttons;
    for (int i = 0; i < LINES; i++)
    {
        uint8_t irq = irq_prom[(FIRST_LINE + i) % LINES & 0xFF];
        if (irq & 8)
            z80_irq_hold(MAIN), MAIN->r.irq_vector = 0xC7 | (irq << 3 & 0x18);
        if (irq & 4)
            z80_irq_hold(SOUND);
        z80_run(MAIN, LINE_CYCLES);
        z80_run(SOUND, LINE_CYCLES);
    }
}

static void render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 255, 223};
    const bool flip = s->flip;
    int scroll_x = s->scroll_low[1] | (s->scroll_high[1] & 1) << 8, scroll_y = s->scroll_low[0] | (s->scroll_high[0] & 1) << 8;
    // The background is 512 pixels each way and wraps; its memory runs down each column
    for (int col = 0; col < 32; col++)
    {
        int x = (col * 16 - scroll_x) & 511;
        if (x > 255)
            x -= 512;
        if (x <= -16)
            continue;
        for (int r = 0; r < 32; r++)
        {
            int y = (r * 16 - scroll_y) & 511;
            if (y > 255)
                y -= 512;
            if (y <= 0 || y > 239)
                continue;
            const uint8_t *t = s->bg + (r | col << 5);
            arc_draw(fb, pitch, &full, &tiles, t[0] | (t[0x400] & 0x80) << 1, bg_pens[s->pal_bank] + (t[0x400] & 0x1F) * 8,
                     !(t[0x400] & 0x20) == flip, !(t[0x400] & 0x40) == flip, flip ? 240 - x : x, (flip ? 240 - y : y) - 16);
        }
    }
    // Sprites: the first in the list is drawn last. One with line 0 is off. Two top bits of the colour byte make it
    // two or four pictures tall.
    for (int offs = 0x7C; offs >= 0; offs -= 4)
    {
        const uint8_t *o = s->spr + offs;
        int sx = o[3], sy = o[2], dir = 16;
        if (!sy)
            continue;
        if (flip)
            sx = 240 - sx, sy = 240 - sy, dir = -16;
        const uint8_t *pens = spr_pens + (o[1] & 0x0F) * 16;
        int row = o[1] >> 6;
        if (row == 2)
            row = 3;
        for (; row >= 0; row--)
        {
            const uint8_t *src = sprites.pixels + ((o[0] + row) & 255) * 256;
            for (int r = 0; r < 16; r++)
            {
                int py = sy + row * dir + r - 16;
                if (py < 0 || py > 223)
                    continue;
                for (int c = 0; c < 16; c++)
                {
                    int px = sx + c, p = src[(flip ? 15 - r : r) * 16 + (flip ? 15 - c : c)];
                    if (p != 15 && px >= 0 && px < 256)
                        fb[py * pitch + px] = pens[p];
                }
            }
        }
    }
    for (int r = 2; r < 30; r++)
        for (int col = 0; col < 32; col++)
        {
            const uint8_t *t = s->fg + r * 32 + col;
            arc_draw_mask(fb, pitch, &full, &chars, t[0] | (t[0x400] & 0x80) << 1, fg_pens + (t[0x400] & 0x3F) * 4,
                          SEE_THROUGH, flip, flip, flip ? 248 - col * 8 : col * 8, (flip ? 248 - r * 8 : r * 8) - 16);
        }
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    ay_mix(&S->ay[0], AY_CLOCK, mix, count, arc.sample_rate);
    ay_mix(&S->ay[1], AY_CLOCK, mix, count, arc.sample_rate);
    for (int i = 0; i < count; i++)
        out[i] = mix[i] * 3 / 8; // MAME's level for two chips at 0.25 each
}

static const arc_dip_t dips[] = {
    {"Lives", "1|2|3|5", 0, 0x03, {0x01, 0x02, 0x03, 0x00}},
    {"Bonus life", "10K 50K|10K 60K|10K 70K|20K 60K|20K 70K|20K 80K|30K 70K|None", 1, 0x70,
     {0x30, 0x50, 0x10, 0x70, 0x60, 0x20, 0x40, 0x00}},
    {"Demo sounds", "On|Off", 1, 0x08, {0x08, 0x00}},
    {"Demo music", "On|Off", 1, 0x04, {0x04, 0x00}},
    {0},
};

static const arc_board_t board = {
    .width = 256, .height = 224, .rotate = 270, .fps = 59.637f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = map,
    .dips = dips, .dip_default = {0xFF, 0x7F},
};

static const arc_rom_t vulgus_roms[] = {
    {"vulgus.002", 0xe49d6c5d, R_CPU, 0x0000, 0x2000},   {"vulgus.003", 0x51acef76, R_CPU, 0x2000, 0x2000},
    {"vulgus.004", 0x489e7f60, R_CPU, 0x4000, 0x2000},   {"vulgus.005", 0xde3a24a8, R_CPU, 0x6000, 0x2000},
    {"1-8n.bin", 0x6ca5ca41, R_CPU, 0x8000, 0x2000},     {"1-11c.bin", 0x3bd2acf4, R_SOUND, 0x0000, 0x2000},
    {"1-3d.bin", 0x8bc5d7a5, R_CHARS, 0x0000, 0x2000},   {"2-2a.bin", 0xe10aaca1, R_TILES, 0x0000, 0x2000},
    {"2-3a.bin", 0x8da520da, R_TILES, 0x2000, 0x2000},   {"2-4a.bin", 0x206a13f1, R_TILES, 0x4000, 0x2000},
    {"2-5a.bin", 0xb6d81984, R_TILES, 0x6000, 0x2000},   {"2-6a.bin", 0x5a26b38f, R_TILES, 0x8000, 0x2000},
    {"2-7a.bin", 0x1e1ca773, R_TILES, 0xA000, 0x2000},   {"2-2n.bin", 0x6db1b10d, R_SPRITES, 0x0000, 0x2000},
    {"2-3n.bin", 0x5d8c34ec, R_SPRITES, 0x2000, 0x2000}, {"2-4n.bin", 0x0071a2e3, R_SPRITES, 0x4000, 0x2000},
    {"2-5n.bin", 0x4023a1ec, R_SPRITES, 0x6000, 0x2000}, {"82s126.9k", 0x32b10521, R_IRQ, 0x0000, 0x0100},
    {"e8.bin", 0x06a83606, R_PROM, P_RGB, 0x100},        {"e9.bin", 0xbeacf13c, R_PROM, P_RGB + 0x100, 0x100},
    {"e10.bin", 0xde1fb621, R_PROM, P_RGB + 0x200, 0x100}, {"d1.bin", 0x7179080d, R_PROM, P_CHAR, 0x100},
    {"j2.bin", 0xd0842029, R_PROM, P_SPRITE, 0x100},     {"c9.bin", 0x7a1f0bd6, R_PROM, P_TILE, 0x100},
    {0}};

const arc_game_t arc_vulgus = {
    "vulgus", NULL, "Vulgus", &board, 0, vulgus_roms,
    {[R_CPU] = 0xA000, [R_SOUND] = 0x2000, [R_CHARS] = 0x2000, [R_TILES] = 0xC000, [R_SPRITES] = 0x8000,
     [R_PROM] = 0x600, [R_IRQ] = 0x100}};
