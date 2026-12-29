// Tehkan Bomb Jack board: a Z80 for the game, a Z80 with three AY-3-8910s for the sound.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/tecmo/bombjack.cpp (BSD-3-Clause, Mirko Buffoni; Z80 code research by Stepph).
// The filters that the sound chips' ports switch in are not there (MAME leaves them out as well).
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_SOUND, R_FG = 3, R_BG, R_SPRITES, R_MAP };

#define LINES    264     // Of 384 pixels at 6 MHz: 256 cycles of the 4 MHz main CPU, 192 of the 3 MHz sound CPU
#define AY_CLOCK 1500000

typedef struct
{
    uint8_t ram[0x1000], fg[0x400], fg_attr[0x400], spr[0x80], pal[0x100];
    uint8_t sound_ram[0x800];
    uint8_t nmi_on, nmi_line, flip, latch, bg_image, sprite_ctrl[2];
    ay_t ay[3];
} state_t;

#define S     ((state_t *)arc.state)
#define MAIN  (&arc.cpu[0])
#define SOUND (&arc.cpu[1])

static arc_gfx_t fg_tiles, bg_tiles, sprites, big_sprites;
static uint32_t pressed;
static bool pal_changed;

// ---- Main CPU ----

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0;
    if (a >= 0x9C00 && a < 0x9E00)
        return S->pal[a & 0xFF];
    if (a < 0xB000 || a >= 0xB800)
        return 0;
    switch (a & 7)
    {
    case 0:
        if (pressed & ARC_RIGHT) v |= 0x01;
        if (pressed & ARC_LEFT) v |= 0x02;
        if (pressed & ARC_UP) v |= 0x04;
        if (pressed & ARC_DOWN) v |= 0x08;
        if (pressed & ARC_FIRE) v |= 0x10;
        return v;
    case 2:
        if (pressed & ARC_COIN) v |= 0x01;
        if (pressed & ARC_START) v |= 0x04;
        if (pressed & ARC_START2) v |= 0x08;
        return v | 0xF0;
    case 4: return arc.dip[0];
    case 5: return arc.dip[1];
    }
    return 0;
}

static void wr(uint16_t a, uint8_t d)
{
    state_t *s = S;
    if (a >= 0x9800 && a < 0x9A00)
        s->spr[a & 0x7F] = d;
    else if (a >= 0x9A00 && a < 0x9C00)
        s->sprite_ctrl[a & 1] = d & 0x0F;
    else if (a >= 0x9C00 && a < 0x9E00)
        s->pal[a & 0xFF] = d, pal_changed = true;
    else if (a >= 0x9E00 && a < 0xA000)
        s->bg_image = d & 0x1F;
    else if (a >= 0xB800 && a < 0xC000)
        s->latch = d;
    else if (a >= 0xB000 && (a & 7) == 0)
    {
        s->nmi_on = d & 1;
        if (!s->nmi_on)
            s->nmi_line = 0;
    }
    else if (a >= 0xB000 && (a & 7) == 4)
        s->flip = d & 1;
}

// ---- Sound CPU ----

static uint8_t sound_rd(uint16_t a)
{
    if ((a & 0x6000) != 0x6000)
        return 0;
    uint8_t v = S->latch; // Reading the command also clears it
    S->latch = 0;
    return v;
}

static void sound_wr(uint16_t a, uint8_t d) {}

static ay_t *sound_chip(uint16_t port) { return &S->ay[(port & 0x80) ? 2 : (port & 0x10) ? 1 : 0]; }

static uint8_t sound_in(uint16_t port)
{
    const ay_t *ay = sound_chip(port);
    return (port & 1) && ay->latch < 16 ? ay->regs[ay->latch] : 0xFF;
}

static void sound_out(uint16_t port, uint8_t d)
{
    ay_t *ay = sound_chip(port);
    if (!(port & 1))
        ay->latch = d;
    else if (ay->latch < 16)
        ay_write(ay, d);
}

static bool init(void)
{
#define ROW8(n)  n, n + 1, n + 2, n + 3, n + 4, n + 5, n + 6, n + 7
#define COL8(n)  n, n + 8, n + 16, n + 24, n + 32, n + 40, n + 48, n + 56
    static const arc_gfx_layout_t fg_layout = {8, 8, 3, 512, {0, 0x1000 * 8, 0x2000 * 8}, {ROW8(0)}, {COL8(0)}, 64};
    static const arc_gfx_layout_t tile_layout = {
        16, 16, 3, 256, {0, 0x2000 * 8, 0x4000 * 8}, {ROW8(0), ROW8(64)}, {COL8(0), COL8(128)}, 256};
    static const arc_gfx_layout_t big_layout = { // The same ROMs read as 64 sprites of four times the size
        32, 32, 3, 64, {0, 0x2000 * 8, 0x4000 * 8},
        {ROW8(0), ROW8(64), ROW8(256), ROW8(320)}, {COL8(0), COL8(128), COL8(512), COL8(640)}, 1024};
    if (!arc_decode_gfx(&fg_tiles, arc.rom[R_FG], &fg_layout) || !arc_decode_gfx(&bg_tiles, arc.rom[R_BG], &tile_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_SPRITES], &tile_layout) ||
        !arc_decode_gfx(&big_sprites, arc.rom[R_SPRITES], &big_layout))
        return false;
    MAIN->read = rd, MAIN->write = wr;
    z80_map(MAIN, 0x0000, 0x7FFF, arc.rom[R_CPU], NULL);
    z80_map(MAIN, 0x8000, 0x8FFF, S->ram, S->ram);
    z80_map(MAIN, 0x9000, 0x93FF, S->fg, S->fg);
    z80_map(MAIN, 0x9400, 0x97FF, S->fg_attr, S->fg_attr);
    z80_map(MAIN, 0xC000, 0xDFFF, arc.rom[R_CPU] + 0x8000, NULL);
    SOUND->read = sound_rd, SOUND->write = sound_wr, SOUND->in = sound_in, SOUND->out = sound_out;
    for (int high = 0; high < 0x10000; high += 0x8000) // The sound CPU's top address line goes nowhere
    {
        z80_map(SOUND, high, high + 0x1FFF, arc.rom[R_SOUND], NULL);
        for (int a = 0x4000; a < 0x6000; a += 0x800)
            z80_map(SOUND, high + a, high + a + 0x7FF, S->sound_ram, S->sound_ram);
    }
    return true;
}

static void reset(void)
{
    for (int i = 0; i < 3; i++)
        ay_reset(&S->ay[i]);
    pal_changed = true;
}

static void restored(void) { pal_changed = true; }

static void ARC_HOT frame(uint32_t buttons)
{
    state_t *s = S;
    pressed = buttons;
    if (s->nmi_on && !s->nmi_line) // The beam leaves the picture: the line stays up until the program takes it down
        s->nmi_line = 1, z80_nmi(MAIN);
    z80_nmi(SOUND);
    for (int i = 0; i < LINES; i++)
    {
        z80_run(MAIN, 256);
        z80_run(SOUND, 192);
    }
    if (pal_changed) // The program sets the colours: twelve bits each, red in the low four
    {
        for (int i = 0; i < 128; i++)
        {
            uint32_t v = s->pal[i * 2] | s->pal[i * 2 + 1] << 8;
            arc.palette[i] = ((v & 15) << 16 | (v >> 4 & 15) << 8 | (v >> 8 & 15)) * 17;
        }
        arc.palette_dirty = true, pal_changed = false;
    }
}

static void ARC_HOT render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 255, 223};
    static uint8_t pens[128];
    if (!pens[1])
        for (int i = 0; i < 128; i++)
            pens[i] = i;
    bool flip = s->flip;

    if (s->bg_image & 0x10) // One of the pictures in the map ROM, 16 x 16 tiles of 16 x 16
    {
        const uint8_t *map = arc.rom[R_MAP] + ((s->bg_image & 0x0F) << 9 & 0xFFF);
        for (int row = 1; row < 15; row++)
            for (int col = 0; col < 16; col++)
            {
                uint8_t attr = map[row * 16 + col + 0x100];
                arc_draw(fb, pitch, &full, &bg_tiles, map[row * 16 + col], pens + (attr & 0x0F) * 8, flip,
                         (attr >> 7) != flip, flip ? 240 - col * 16 : col * 16, (flip ? 240 - row * 16 : row * 16) - 16);
            }
    }
    else
        for (int y = 0; y < 224; y++)
            memset(fb + y * pitch, 0, 256);

    for (int row = 2; row < 30; row++)
        for (int col = 0; col < 32; col++)
        {
            uint8_t attr = s->fg_attr[row * 32 + col];
            arc_draw_mask(fb, pitch, &full, &fg_tiles, s->fg[row * 32 + col] | (attr & 0x10) << 4,
                          pens + (attr & 0x0F) * 8, -1, flip, flip, flip ? 248 - col * 8 : col * 8,
                          (flip ? 248 - row * 8 : row * 8) - 16);
        }

    // 24 sprites, the last drawn first. Two latches name the range of pairs that are shown as one large sprite
    int low = s->sprite_ctrl[0], high = s->sprite_ctrl[1];
    if (low > high)
        low = s->sprite_ctrl[1], high = s->sprite_ctrl[0];
    for (int n = 31; n > 7; n--)
    {
        const uint8_t *p = s->spr + n * 4;
        bool large = (n >> 1) > low && (n >> 1) <= high, fx = p[1] & 0x40, fy = p[1] & 0x80;
        if (large && (n & 1))
            continue;
        int edge = large ? 224 : 240, x = p[3], y = edge + 1 - p[2];
        if (flip)
            x = edge - x, y = edge - y, fx = !fx, fy = !fy;
        arc_draw_mask(fb, pitch, &full, large ? &big_sprites : &sprites, large ? p[0] | 0x40 : p[0],
                      pens + (p[1] & 0x0F) * 8, -1, fx, fy, x, y - 16);
    }
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    for (int i = 0; i < 3; i++)
        ay_mix(&S->ay[i], AY_CLOCK, mix, count, arc.sample_rate);
    for (int i = 0; i < count; i++)
        out[i] = mix[i] / 3;
}

static const arc_dip_t dips[] = {
    {"Lives", "2|3|4|5", 0, 0x30, {0x30, 0x00, 0x10, 0x20}},
    {"Demo sound", "On|Off", 0, 0x80, {0x80, 0x00}},
    {"Bird speed", "Easy|Medium|Hard|Hardest", 1, 0x18, {0x00, 0x08, 0x10, 0x18}},
    {"Enemies", "Easy|Medium|Hard|Hardest", 1, 0x60, {0x20, 0x00, 0x40, 0x60}},
    {"Special coin", "Easy|Hard", 1, 0x80, {0x00, 0x80}},
    {0},
};

static const arc_board_t board = {
    .width = 256, .height = 224, .rotate = 90, .fps = 59.185f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = restored,
    .dips = dips, .dip_default = {0xC0, 0x50},
};

#define BOMBJACK(name, last, last_crc)                                                                    \
    static const arc_rom_t name##_roms[] = {                                                             \
        {"09_j01b.bin", 0xc668dc30, R_CPU, 0x0000, 0x2000}, {"10_l01b.bin", 0x52a1e5fb, R_CPU, 0x2000, 0x2000}, \
        {"11_m01b.bin", 0xb68a062a, R_CPU, 0x4000, 0x2000}, {"12_n01b.bin", 0x1d3ecee5, R_CPU, 0x6000, 0x2000}, \
        {last, last_crc, R_CPU, 0x8000, 0x2000},            {"01_h03t.bin", 0x8407917d, R_SOUND, 0x0000, 0x2000}, \
        {"03_e08t.bin", 0x9f0470d5, R_FG, 0x0000, 0x1000},  {"04_h08t.bin", 0x81ec12e6, R_FG, 0x1000, 0x1000}, \
        {"05_k08t.bin", 0xe87ec8b1, R_FG, 0x2000, 0x1000},  {"06_l08t.bin", 0x51eebd89, R_BG, 0x0000, 0x2000}, \
        {"07_n08t.bin", 0x9dd98e9d, R_BG, 0x2000, 0x2000},  {"08_r08t.bin", 0x3155ee7d, R_BG, 0x4000, 0x2000}, \
        {"16_m07b.bin", 0x94694097, R_SPRITES, 0x0000, 0x2000}, {"15_l07b.bin", 0x013f58f2, R_SPRITES, 0x2000, 0x2000}, \
        {"14_j07b.bin", 0x101c858d, R_SPRITES, 0x4000, 0x2000}, {"02_p04t.bin", 0x398d4a02, R_MAP, 0x0000, 0x1000}, {0}}

BOMBJACK(bombjack, "13.1r", 0x70e0244d);
BOMBJACK(bombjack2, "13_r01b.bin", 0xbcafdd29);

#define SIZES {[R_CPU] = 0xA000, [R_SOUND] = 0x2000, [R_FG] = 0x3000, [R_BG] = 0x6000, [R_SPRITES] = 0x6000, [R_MAP] = 0x1000}
const arc_game_t arc_bombjack = {"bombjack", NULL, "Bomb Jack", &board, 0, bombjack_roms, SIZES};
const arc_game_t arc_bombjack2 = {"bombjack2", "bombjack", "Bomb Jack (earlier)", &board, 0, bombjack2_roms, SIZES};
