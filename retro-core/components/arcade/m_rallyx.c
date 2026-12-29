// Namco Rally-X board: Rally-X and New Rally-X. One Z80, Namco's three-voice sound, a playfield that scrolls
// both ways beside a fixed radar column, and small "dots" for the radar blips.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/namco/rallyx.cpp and rallyx_v.cpp (BSD-3-Clause, Nicola Salmoria); how a flipped
// tilemap is placed: src/emu/tilemap.cpp (BSD-3-Clause, Aaron Giles).
// Not here: the crash sound. The board makes it with a circuit of its own, and MAME plays a recording instead.
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_GFX = 3, R_DOTS, R_PROM, R_SOUND };
enum { V_RALLYX, V_NRALLYX };

#define W 288
#define H 224

typedef struct
{
    uint8_t vram[0x1000], ram[0x800]; // vram: radar codes, playfield codes, radar colours, playfield colours
    uint8_t dot_attr[16];
    uint8_t scroll_x, scroll_y, latch;
    wsg_t wsg;
} state_t;

#define S   ((state_t *)arc.state)
#define CPU (&arc.cpu[0])

static arc_gfx_t tiles, sprites;
static uint8_t lut[256];
static uint8_t *above; // For each pixel of the picture: 1 a tile that covers sprites, 2 a sprite
static uint32_t pressed;

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0xFF;
    switch (a)
    {
    case 0xA000:
        if (pressed & ARC_FIRE) v &= ~0x02;
        if (pressed & ARC_LEFT) v &= ~0x04;
        if (pressed & ARC_RIGHT) v &= ~0x08;
        if (pressed & ARC_DOWN) v &= ~0x10;
        if (pressed & ARC_UP) v &= ~0x20;
        if (pressed & ARC_START) v &= ~0x40;
        if ((pressed & ARC_COIN) && (S->latch & 0x40)) v &= ~0x80; // The coin slot is shut until the game opens it
        return v;
    case 0xA080:
        if (pressed & ARC_START2) v &= ~0x40;
        return v; // Bit 0 high: upright cabinet
    case 0xA100:
        return arc.dip[0];
    }
    return 0;
}

static void wr(uint16_t a, uint8_t d)
{
    if ((a & 0xFFF0) == 0xA000)
        S->dot_attr[a & 15] = d;
    else if ((a & 0xFFE0) == 0xA100)
        wsg_write(&S->wsg, a & 0x1F, d);
    else if (a == 0xA130)
        S->scroll_x = d;
    else if (a == 0xA140)
        S->scroll_y = d;
    else if ((a & 0xFFF8) == 0xA180) // 0 crash sound, 1 interrupt on, 2 sound on (not wired up in New Rally-X), 3 flip
    {
        int bit = 1 << (a & 7);
        S->latch = (d & 1) ? S->latch | bit : S->latch & ~bit;
        if (bit == 2 && !(d & 1))
            z80_irq(CPU, false);
    }
}

static void out(uint16_t port, uint8_t d)
{
    if ((port & 0xFF) == 0)
        CPU->r.irq_vector = d;
}

static void map(void)
{
    CPU->read = rd, CPU->write = wr, CPU->out = out;
    z80_map(CPU, 0x0000, 0x3FFF, arc.rom[R_CPU], NULL);
    z80_map(CPU, 0x8000, 0x8FFF, S->vram, S->vram);
    z80_map(CPU, 0x9800, 0x9FFF, S->ram, S->ram);
}

static bool init(void)
{
    static const arc_gfx_layout_t tile_layout = {
        8, 8, 2, 256, {0, 4}, {64, 65, 66, 67, 0, 1, 2, 3}, {0, 8, 16, 24, 32, 40, 48, 56}, 128};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 2, 64, {0, 4},
        {64, 65, 66, 67, 128, 129, 130, 131, 192, 193, 194, 195, 0, 1, 2, 3},
        {0, 8, 16, 24, 32, 40, 48, 56, 256, 264, 272, 280, 288, 296, 304, 312}, 512};
    static const int rg[3] = {1000, 470, 220};
    uint8_t *rom = arc.rom[R_CPU];
    if (arc.game->variant == V_NRALLYX)
    {
        // New Rally-X's four program ROMs each hold two halves that sit 4 KB apart. The files are read in behind
        // the program's own space and the halves copied to where the Z80 finds them.
        static const uint8_t place[4][2] = {{0x00, 0x10}, {0x08, 0x18}, {0x20, 0x30}, {0x28, 0x38}};
        for (int file = 0; file < 4; file++)
            for (int half = 0; half < 2; half++)
                memcpy(rom + place[file][half] * 0x100, rom + 0x4000 + file * 0x1000 + half * 0x800, 0x800);
    }
    above = arc_alloc(W * H, false);
    if (!above || !arc_decode_gfx(&tiles, arc.rom[R_GFX], &tile_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_GFX], &sprite_layout))
        return false;
    for (int i = 0; i < 32; i++)
    {
        // As Pac-Man's, but blue has 1k to ground as well, so it never reaches full brightness
        uint8_t v = arc.rom[R_PROM][i];
        float blue = ((v & 0x40 ? 1 / 470.f : 0) + (v & 0x80 ? 1 / 220.f : 0)) / (1 / 470.f + 1 / 220.f + 1 / 1000.f);
        arc.palette[i] = arc_resistors(rg, 3, v & 7) << 16 | arc_resistors(rg, 3, (v >> 3) & 7) << 8 |
                         (uint8_t)(255 * blue + 0.5f);
    }
    for (int i = 0; i < 256; i++)
        lut[i] = arc.rom[R_PROM][0x20 + i] & 0x0F;
    map();
    return true;
}

static void reset(void) { S->wsg.enable = 1; }

// 18.432 MHz / 6 = 3.072 MHz, 264 lines of 192 cycles. The interrupt comes as the beam leaves the picture and
// stays until the program switches it off.
static void ARC_HOT frame(uint32_t buttons)
{
    pressed = buttons;
    if (S->latch & 0x02)
        z80_irq(CPU, true);
    z80_run(CPU, 264 * 192);
}

// One 8x8 character at every place it shows inside the clip; one whose colour has bit 5 set covers sprites
static void ARC_HOT tile(uint8_t *fb, int pitch, const arc_clip_t *clip, const state_t *s, int at, bool flip, int x, int y)
{
    uint8_t attr = s->vram[at + 0x800];
    arc_draw(fb, pitch, clip, &tiles, s->vram[at], lut + (attr & 0x3F) * 4, !(attr & 0x40) ^ flip, !!(attr & 0x80) ^ flip, x, y);
    if (!(attr & 0x20))
        return;
    int x0 = x < clip->x0 ? clip->x0 : x, x1 = x + 7 > clip->x1 ? clip->x1 : x + 7;
    for (int row = y < 0 ? 0 : y; row <= y + 7 && row < H; row++)
        if (x0 <= x1)
            memset(above + row * W + x0, 1, x1 - x0 + 1);
}

// The radar blips: 4x4 shapes from a PROM. Colour 3 is see-through.
static void ARC_HOT dots(uint8_t *fb, int pitch, const state_t *s, bool second)
{
    for (int offs = 0x14; offs < 0x20; offs++)
    {
        uint8_t attr = s->dot_attr[offs & 15];
        int x = s->vram[0x20 + offs] + ((~attr & 1) << 8) - ((s->latch & 0x08) ? 3 : 0), y = 253 - s->vram[0x820 + offs] - 16;
        const uint8_t *shape = arc.rom[R_DOTS] + (((attr & 0x0E) >> 1) ^ 7) * 16;
        for (int row = 0; row < 4; row++)
            for (int col = 0; col < 4; col++)
            {
                int px = x + col, py = y + row, v = shape[row * 4 + col] & 3;
                if (v == 3 || px < 0 || px >= W || py < 0 || py >= H)
                    continue;
                uint8_t *p = fb + py * pitch + px;
                if (!second)
                    *p = 16 + v;
                else if (above[py * W + px] & 2) // Over a sprite the blip only switches to the second sixteen colours
                    *p = 16 | (*p & 15);
            }
    }
}

static void ARC_HOT render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    bool flip = s->latch & 0x08;
    const arc_clip_t field = {flip ? 64 : 0, 0, flip ? W - 1 : 223, H - 1}, radar = {flip ? 0 : 224, 0, flip ? 63 : W - 1, H - 1};
    memset(above, 0, W * H);
    // The playfield is 256 pixels each way and comes round again; 224 columns of it show
    for (int row = 0; row < 32; row++)
        for (int col = 0; col < 32; col++)
        {
            int x, y;
            if (!flip)
                x = (col * 8 + 3 - s->scroll_x) & 255, y = (row * 8 - s->scroll_y) & 255;
            else
                x = (248 - col * 8 + 29 + s->scroll_x) & 255, y = (248 - row * 8 + s->scroll_y) & 255;
            for (int wy = y - 16; wy > -8; wy -= 256)
                for (int wx = x - 256; wx < W; wx += 256)
                    tile(fb, pitch, &field, s, 0x400 + row * 32 + col, flip, wx, wy);
        }
    // The radar: eight columns of the first kilobyte, the last four of them shown first
    for (int row = 2; row < 30; row++)
        for (int col = 0; col < 8; col++)
        {
            int x = flip ? (24 - col * 8) & 63 : 224 + ((col - 4) & 7) * 8;
            tile(fb, pitch, &radar, s, row * 32 + col, flip, x, (flip ? 248 - row * 8 : row * 8) - 16);
        }
    dots(fb, pitch, s, false);
    // Sprites: the last one in the list is drawn first and stays on top
    for (int offs = 0x1E; offs >= 0x14; offs -= 2)
    {
        int x = s->vram[offs + 1] + ((s->vram[0x800 + offs + 1] & 0x80) << 1), y = 241 - s->vram[0x800 + offs] - 16;
        const uint8_t *pens = lut + (s->vram[0x800 + offs + 1] & 0x3F) * 4;
        const uint8_t *src = sprites.pixels + (s->vram[offs] >> 2) * 256;
        bool fx = s->vram[offs] & 1, fy = s->vram[offs] & 2;
        for (int row = 0; row < 16; row++)
        {
            int py = y + row;
            if (py < 0 || py >= H)
                continue;
            for (int col = 0; col < 16; col++)
            {
                int px = x + col;
                uint8_t c = pens[src[(fy ? 15 - row : row) * 16 + (fx ? 15 - col : col)]];
                if (px < 0 || px >= W || !c || above[py * W + px])
                    continue;
                fb[py * pitch + px] = c, above[py * W + px] = 2;
            }
        }
    }
    dots(fb, pitch, s, true);
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    wsg_mix(&S->wsg, arc.rom[R_SOUND], mix, count, arc.sample_rate);
    for (int i = 0; i < count; i++)
        out[i] = mix[i] > 32767 ? 32767 : mix[i];
}

#define COINS {"Coins per game", "1|2|Two games a coin|Free play", 0, 0xC0, {0xC0, 0x40, 0x80, 0x00}}
#define BOARD(name, dip, ...)                                                                                   \
    static const arc_dip_t name##_dips[] = {__VA_ARGS__, {0}};                                                  \
    static const arc_board_t name##_board = {                                                                   \
        .width = W, .height = H, .rotate = 0, .fps = 60.606f, .state_size = sizeof(state_t),                    \
        .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = map,        \
        .dips = name##_dips, .dip_default = {dip}}

BOARD(rallyx, 0xCB, COINS,
      {"Cars and rank", "1 medium|1 hard|2 easy|2 medium|2 hard|3 easy|3 medium|3 hard", 0, 0x38,
       {0x10, 0x28, 0x00, 0x18, 0x30, 0x08, 0x20, 0x38}},
      {"Bonus car", "None|First|Second|Third", 0, 0x06, {0x00, 0x02, 0x04, 0x06}});
BOARD(nrallyx, 0xC3, COINS,
      {"Cars and rank", "1 medium|1 hard|2 medium|2 hard|3 easy|3 medium|3 hard|4 easy", 0, 0x38,
       {0x10, 0x28, 0x18, 0x30, 0x00, 0x20, 0x38, 0x08}},
      {"Bonus car", "None|First|Second|Third", 0, 0x06, {0x00, 0x02, 0x04, 0x06}});

#define REST(palette, crc1, table, crc2)                                                                        \
    {"rx1-6.8m", 0x3c16f62c, R_DOTS, 0x00, 0x100}, {palette, crc1, R_PROM, 0x00, 0x20},                         \
    {table, crc2, R_PROM, 0x20, 0x100}, {"rx1-5.3p", 0x4bad7017, R_SOUND, 0x00, 0x100}, {0}

static const arc_rom_t rallyx_roms[] = {
    {"1b", 0x5882700d, R_CPU, 0x0000, 0x1000},         {"rallyxn.1e", 0xed1eba2b, R_CPU, 0x1000, 0x1000},
    {"rallyxn.1h", 0x4f98dd1c, R_CPU, 0x2000, 0x1000}, {"rallyxn.1k", 0x9aacccf0, R_CPU, 0x3000, 0x1000},
    {"8e", 0x277c1de5, R_GFX, 0x0000, 0x1000},         REST("rx1-1.11n", 0xc7865434, "rx1-7.8p", 0x834d4fda)};

// The program files go in behind the 16 KB the Z80 sees; init() sorts them
static const arc_rom_t nrallyx_roms[] = {
    {"nrx_prg1.1d", 0xba7de9fc, R_CPU, 0x4000, 0x1000}, {"nrx_prg2.1e", 0xeedfccae, R_CPU, 0x5000, 0x1000},
    {"nrx_prg3.1k", 0xb4d5d34a, R_CPU, 0x6000, 0x1000}, {"nrx_prg4.1l", 0x7da5496d, R_CPU, 0x7000, 0x1000},
    {"nrx_chg1.8e", 0x1fff38a4, R_GFX, 0x0000, 0x0800}, {"nrx_chg2.8d", 0x85d9fffd, R_GFX, 0x0800, 0x0800},
    REST("nrx1-1.11n", 0xa0a49017, "nrx1-7.8p", 0x4e46f485)};

#define SIZES(cpu) {[R_CPU] = cpu, [R_GFX] = 0x1000, [R_DOTS] = 0x100, [R_PROM] = 0x120, [R_SOUND] = 0x100}
const arc_game_t arc_rallyx = {"rallyx", NULL, "Rally-X", &rallyx_board, V_RALLYX, rallyx_roms, SIZES(0x4000)};
const arc_game_t arc_nrallyx = {"nrallyx", NULL, "New Rally-X", &nrallyx_board, V_NRALLYX, nrallyx_roms, SIZES(0x8000)};
