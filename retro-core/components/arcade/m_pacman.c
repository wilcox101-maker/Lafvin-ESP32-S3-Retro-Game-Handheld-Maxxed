// Namco Pac-Man board: Pac-Man, Ms. Pac-Man.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/pacman/pacman.cpp and pacman_v.cpp (BSD-3-Clause, Nicola Salmoria and others).
#include <stdlib.h>
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_GFX = 3, R_PROM, R_SOUND };
enum { V_PACMAN, V_MSPACMAN, V_MSPACMAB };

typedef struct
{
    uint8_t vram[0x400], cram[0x400], ram[0x400]; // ram: 4c00-4fff, its last 16 bytes are sprite codes
    uint8_t pos[0x10];
    uint8_t irq_mask, flip;
    wsg_t wsg;
} state_t;

#define S   ((state_t *)arc.state)
#define CPU (&arc.cpu[0])

static arc_gfx_t tiles, sprites;
static uint8_t lut[256];
static uint32_t pressed;

static uint8_t rd(uint16_t a)
{
    if ((a & 0x5000) == 0x5000) // A15 and A13 are not decoded
    {
        uint8_t v = 0xFF;
        switch (a & 0xC0)
        {
        case 0x00:
            if (pressed & ARC_UP) v &= ~0x01;
            if (pressed & ARC_LEFT) v &= ~0x02;
            if (pressed & ARC_RIGHT) v &= ~0x04;
            if (pressed & ARC_DOWN) v &= ~0x08;
            if (pressed & ARC_COIN) v &= ~0x20;
            return v;
        case 0x40:
            if (pressed & ARC_START) v &= ~0x20;
            if (pressed & ARC_START2) v &= ~0x40;
            return v;
        case 0x80:
            return arc.dip[0];
        default:
            return 0;
        }
    }
    return 0xBF; // Open bus at 4800-4bff
}

static void wr(uint16_t a, uint8_t d)
{
    if ((a & 0x5000) != 0x5000)
        return;
    a &= 0xFF;
    if (a < 0x40)
    {
        switch (a & 7)
        {
        case 0:
            S->irq_mask = d & 1;
            if (!S->irq_mask)
                z80_irq(CPU, false);
            break;
        case 1: S->wsg.enable = d & 1; break;
        case 3: S->flip = d & 1; break;
        }
    }
    else if (a < 0x60)
        wsg_write(&S->wsg, a - 0x40, d);
    else if (a < 0x70)
        S->pos[a - 0x60] = d;
}

static void out(uint16_t port, uint8_t d)
{
    if ((port & 0xFF) == 0)
        CPU->r.irq_vector = d;
}

static uint8_t swap_bits(uint8_t v) // 0,4,5,7,6,3,2,1
{
    return (v & 1) << 7 | (v >> 4 & 1) << 6 | (v >> 5 & 1) << 5 | (v >> 7 & 1) << 4 | (v >> 6 & 1) << 3 |
           (v >> 3 & 1) << 2 | (v >> 2 & 1) << 1 | (v >> 1 & 1);
}

static int swap_addr(int i, const uint8_t *order, int n)
{
    int a = 0;
    while (n--)
        a = a << 1 | (i >> *order++ & 1);
    return a;
}

// The Ms. Pac-Man daughterboard: three scrambled ROMs laid over the Pac-Man program.
// The bootlegs run the unscrambled result from plain ROMs, so the board's on/off trap is not needed.
static bool mspacman_decode(void)
{
    static const uint8_t o12[] = {11, 3, 7, 9, 10, 8, 6, 5, 4, 2, 1, 0};
    static const uint8_t o5[] = {8, 7, 5, 9, 10, 6, 3, 4, 2, 1, 0};
    static const uint16_t patches[][2] = {
        {0x0410, 0x8008}, {0x08e0, 0x81d8}, {0x0a30, 0x8118}, {0x0bd0, 0x80d8}, {0x0c20, 0x8120}, {0x0e58, 0x8168},
        {0x0ea8, 0x8198}, {0x1000, 0x8020}, {0x1008, 0x8010}, {0x1288, 0x8098}, {0x1348, 0x8048}, {0x1688, 0x8088},
        {0x16b0, 0x8188}, {0x16d8, 0x80c8}, {0x16f8, 0x81c8}, {0x19a8, 0x80a8}, {0x19b8, 0x81a8}, {0x2060, 0x8148},
        {0x2108, 0x8018}, {0x21a0, 0x81a0}, {0x2298, 0x80a0}, {0x23e0, 0x80e8}, {0x2418, 0x8000}, {0x2448, 0x8058},
        {0x2470, 0x8140}, {0x2488, 0x8080}, {0x24b0, 0x8180}, {0x24d8, 0x80c0}, {0x24f8, 0x81c0}, {0x2748, 0x8050},
        {0x2780, 0x8090}, {0x27b8, 0x8190}, {0x2800, 0x8028}, {0x2b20, 0x8100}, {0x2b30, 0x8110}, {0x2bf0, 0x81d0},
        {0x2cc0, 0x80d0}, {0x2cd8, 0x80e0}, {0x2cf0, 0x81e0}, {0x2d60, 0x8160}};
    uint8_t *rom = arc.rom[R_CPU], *src = arc_alloc(0x4000, false);
    if (!src)
        return false;
    memcpy(src, rom + 0x8000, 0x4000);
    for (int i = 0; i < 0x1000; i++)
        rom[0x3000 + i] = swap_bits(src[0x3000 + swap_addr(i, o12, 12)]);
    for (int i = 0; i < 0x800; i++)
    {
        rom[0x8000 + i] = swap_bits(src[0x0000 + swap_addr(i, o5, 11)]);
        rom[0x8800 + i] = swap_bits(src[0x1800 + swap_addr(i, o12 + 1, 11)]);
        rom[0x9000 + i] = swap_bits(src[0x1000 + swap_addr(i, o12 + 1, 11)]);
        rom[0x9800 + i] = rom[0x1800 + i];
    }
    memcpy(rom + 0xA000, rom + 0x2000, 0x1000);
    memcpy(rom + 0xB000, src + 0x3000, 0x1000); // Not reached by the program
    for (size_t i = 0; i < sizeof(patches) / sizeof(patches[0]); i++)
        memcpy(rom + patches[i][0], rom + patches[i][1], 8);
    free(src);
    return true;
}

static void map(void)
{
    uint8_t *rom = arc.rom[R_CPU];
    bool high = arc.game->variant != V_PACMAN;
    CPU->read = rd, CPU->write = wr, CPU->out = out;
    z80_map(CPU, 0x0000, 0x3FFF, rom, NULL);
    z80_map(CPU, 0x8000, 0xBFFF, high ? rom + 0x8000 : rom, NULL);
    for (int m = 0; m < 4; m++)
    {
        uint16_t base = 0x4000 | (m & 1) << 13 | (m & 2) << 14;
        z80_map(CPU, base, base + 0x3FF, S->vram, S->vram);
        z80_map(CPU, base + 0x400, base + 0x7FF, S->cram, S->cram);
        z80_map(CPU, base + 0xC00, base + 0xFFF, S->ram, S->ram);
    }
}

static bool init(void)
{
    static const arc_gfx_layout_t tile_layout = {
        8, 8, 2, 256, {0, 4}, {64, 65, 66, 67, 0, 1, 2, 3}, {0, 8, 16, 24, 32, 40, 48, 56}, 128};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 2, 64, {0, 4},
        {64, 65, 66, 67, 128, 129, 130, 131, 192, 193, 194, 195, 0, 1, 2, 3},
        {0, 8, 16, 24, 32, 40, 48, 56, 256, 264, 272, 280, 288, 296, 304, 312}, 512};
    if (!arc_decode_gfx(&tiles, arc.rom[R_GFX], &tile_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_GFX] + 0x1000, &sprite_layout))
        return false;
    if (arc.game->variant == V_MSPACMAN && !mspacman_decode())
        return false;
    for (int i = 0; i < 32; i++)
        arc.palette[i] = arc_rgb332(arc.rom[R_PROM][i]);
    for (int i = 0; i < 256; i++)
        lut[i] = arc.rom[R_PROM][0x20 + i] & 0x0F;
    map();
    return true;
}

static void reset(void) {}

// 18.432 MHz / 6 = 3.072 MHz, 264 lines of 192 cycles. The interrupt comes as the beam leaves the picture.
static void IRAM_ATTR frame(uint32_t buttons)
{
    pressed = buttons;
    if (S->irq_mask)
        z80_irq(CPU, true);
    z80_run(CPU, 264 * 192);
}

static void render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 287, 223}, middle = {16, 0, 271, 223};
    for (int row = 0; row < 28; row++)
        for (int col = 0; col < 36; col++)
        {
            int r = row + 2, c = col - 2;
            int i = (c & 0x20) ? r + ((c & 0x1F) << 5) : c + (r << 5);
            int x = col * 8, y = row * 8;
            if (s->flip)
                x = 280 - x, y = 216 - y;
            arc_draw(fb, pitch, &full, &tiles, s->vram[i], lut + (s->cram[i] & 0x1F) * 4, s->flip, s->flip, x, y);
        }
    const uint8_t *code = s->ram + 0x3F0;
    for (int o = 14; o >= 0; o -= 2)
    {
        int x = 272 - s->pos[o + 1], y = s->pos[o] - 31 + (o <= 4); // The first three sit one line lower
        const uint8_t *pens = lut + (code[o + 1] & 0x1F) * 4;
        for (int wrap = 0; wrap <= 256; wrap += 256)
            arc_draw_mask(fb, pitch, &middle, &sprites, code[o] >> 2, pens, 0, code[o] & 1, code[o] & 2, x - wrap, y);
    }
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    wsg_mix(&S->wsg, arc.rom[R_SOUND], mix, count, arc.sample_rate);
    for (int i = 0; i < count; i++)
        out[i] = mix[i];
}

static const arc_dip_t dips[] = {
    {"Lives", "1|2|3|5", 0, 0x0C, {0x00, 0x04, 0x08, 0x0C}},
    {"Bonus life", "10000|15000|20000|None", 0, 0x30, {0x00, 0x10, 0x20, 0x30}},
    {"Difficulty", "Normal|Hard", 0, 0x40, {0x40, 0x00}},
    {0},
};

static const arc_board_t board = {
    .width = 288, .height = 224, .rotate = 90, .fps = 60.606f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio,
    .dips = dips, .dip_default = {0xC9},
};

#define PROMS(n1, n2, n3)                                                                                      \
    {n1, 0x2fc650bd, R_PROM, 0x00, 0x20}, {n2, 0x3eb3a8e4, R_PROM, 0x20, 0x100},                               \
    {n3, 0xa9cc86bf, R_SOUND, 0x00, 0x100}, {0}

static const arc_rom_t puckman_roms[] = {
    {"pm1_prg1.6e", 0xf36e88ab, R_CPU, 0x0000, 0x800}, {"pm1_prg2.6k", 0x618bd9b3, R_CPU, 0x0800, 0x800},
    {"pm1_prg3.6f", 0x7d177853, R_CPU, 0x1000, 0x800}, {"pm1_prg4.6m", 0xd3e8914c, R_CPU, 0x1800, 0x800},
    {"pm1_prg5.6h", 0x6bf4f625, R_CPU, 0x2000, 0x800}, {"pm1_prg6.6n", 0xa948ce83, R_CPU, 0x2800, 0x800},
    {"pm1_prg7.6j", 0xb6289b26, R_CPU, 0x3000, 0x800}, {"pm1_prg8.6p", 0x17a88c13, R_CPU, 0x3800, 0x800},
    {"pm1_chg1.5e", 0x2066a0b7, R_GFX, 0x0000, 0x800}, {"pm1_chg2.5h", 0x3591b89d, R_GFX, 0x0800, 0x800},
    {"pm1_chg3.5f", 0x9e39323a, R_GFX, 0x1000, 0x800}, {"pm1_chg4.5j", 0x1b1d9096, R_GFX, 0x1800, 0x800},
    PROMS("pm1-1.7f", "pm1-4.4a", "pm1-3.1m")};

static const arc_rom_t pacman_roms[] = {
    {"pacman.6e", 0xc1e6ab10, R_CPU, 0x0000, 0x1000}, {"pacman.6f", 0x1a6fb2d4, R_CPU, 0x1000, 0x1000},
    {"pacman.6h", 0xbcdd1beb, R_CPU, 0x2000, 0x1000}, {"pacman.6j", 0x817d94e3, R_CPU, 0x3000, 0x1000},
    {"pacman.5e", 0x0c944964, R_GFX, 0x0000, 0x1000}, {"pacman.5f", 0x958fedf9, R_GFX, 0x1000, 0x1000},
    PROMS("82s123.7f", "82s126.4a", "82s126.1m")};

static const arc_rom_t mspacman_roms[] = {
    {"pacman.6e", 0xc1e6ab10, R_CPU, 0x0000, 0x1000}, {"pacman.6f", 0x1a6fb2d4, R_CPU, 0x1000, 0x1000},
    {"pacman.6h", 0xbcdd1beb, R_CPU, 0x2000, 0x1000}, {"pacman.6j", 0x817d94e3, R_CPU, 0x3000, 0x1000},
    {"u5", 0xf45fbbcd, R_CPU, 0x8000, 0x0800}, {"u6", 0xa90e7000, R_CPU, 0x9000, 0x1000},
    {"u7", 0xc82cd714, R_CPU, 0xb000, 0x1000},
    {"5e", 0x5c281d01, R_GFX, 0x0000, 0x1000}, {"5f", 0x615af909, R_GFX, 0x1000, 0x1000},
    PROMS("82s123.7f", "82s126.4a", "82s126.1m")};

static const arc_rom_t mspacmab_roms[] = {
    {"boot1", 0xd16b31b7, R_CPU, 0x0000, 0x1000}, {"boot2", 0x0d32de5e, R_CPU, 0x1000, 0x1000},
    {"boot3", 0x1821ee0b, R_CPU, 0x2000, 0x1000}, {"boot4", 0x165a9dd8, R_CPU, 0x3000, 0x1000},
    {"boot5", 0x8c3e6de6, R_CPU, 0x8000, 0x1000}, {"boot6", 0x368cb165, R_CPU, 0x9000, 0x1000},
    {"5e", 0x5c281d01, R_GFX, 0x0000, 0x1000}, {"5f", 0x615af909, R_GFX, 0x1000, 0x1000},
    PROMS("82s123.7f", "82s126.4a", "82s126.1m")};

#define SIZES(cpu) {[R_CPU] = cpu, [R_GFX] = 0x2000, [R_PROM] = 0x120, [R_SOUND] = 0x100}
const arc_game_t arc_puckman = {"puckman", NULL, "Puck Man", &board, V_PACMAN, puckman_roms, SIZES(0x4000)};
const arc_game_t arc_pacman = {"pacman", "puckman", "Pac-Man", &board, V_PACMAN, pacman_roms, SIZES(0x4000)};
const arc_game_t arc_mspacman = {"mspacman", "pacman", "Ms. Pac-Man", &board, V_MSPACMAN, mspacman_roms, SIZES(0xC000)};
const arc_game_t arc_mspacmab = {"mspacmab", "mspacman", "Ms. Pac-Man (bootleg)", &board, V_MSPACMAB, mspacmab_roms, SIZES(0xC000)};
