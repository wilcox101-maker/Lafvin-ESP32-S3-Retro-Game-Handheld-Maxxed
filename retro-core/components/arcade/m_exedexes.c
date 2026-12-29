// Capcom Exed Exes board: two Z80s, an AY-3-8910 and two SN76489s, two scrolling backgrounds whose maps sit in a
// ROM, 128 sprites, a character layer.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/capcom/exedexes.cpp (BSD-3-Clause, Richard Davies, Paul Swan).
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_SOUND, R_MAP, R_CHARS, R_BACK, R_FRONT, R_SPRITES, R_PROM };
enum { P_RGB = 0, P_CHAR = 0x300, P_BACK = 0x400, P_FRONT = 0x500, P_SPRITE = 0x600, P_BANK = 0x700, P_IRQ = 0x800 };
enum { M_FRONT = 0, M_BACK = 0x4000 }; // Inside R_MAP

#define LINES       262
#define LINE_CYCLES 192 // 12 MHz / 4 = 3 MHz for both CPUs, 384 pixels of 6 MHz per line
#define FIRST_LINE  240 // A frame is counted from where the beam leaves the picture
#define AY_CLOCK    1500000
#define SN_CLOCK    3000000
#define SEE_THROUGH 0xCF // The character colour that shows what is behind

typedef struct
{
    uint8_t ram[0x1000], spr[0x1000], text[0x800], sound_ram[0x800];
    uint8_t scroll[6], layers, text_on, latch; // scroll: front along the raster, front down it, back along it
    ay_t ay;
    sn_t sn[2];
} state_t;

#define S     ((state_t *)arc.state)
#define MAIN  (&arc.cpu[0])
#define SOUND (&arc.cpu[1])

static arc_gfx_t chars, back, front, sprites;
static uint8_t char_pens[256], back_pens[256], front_pens[16], spr_pens[256];
static uint8_t (*in_front)[32]; // One bit per pixel, 224 rows: the sprite there goes over the front background
static uint32_t pressed;

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0xFF;
    switch (a)
    {
    case 0xC000:
        if (pressed & ARC_START) v &= ~0x01;
        if (pressed & ARC_START2) v &= ~0x02;
        if (pressed & ARC_COIN) v &= ~0x40;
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
    return 0;
}

static void wr(uint16_t a, uint8_t d)
{
    switch (a)
    {
    case 0xC800: S->latch = d; break;
    case 0xC804: S->text_on = d >> 7; break; // Bits 0 to 3 are coin counters and coin locks
    case 0xD807: S->layers = d; break;
    default:
        if (a >= 0xD800 && a < 0xD806)
            S->scroll[a - 0xD800] = d;
    }
}

static uint8_t sound_rd(uint16_t a) { return a == 0x6000 ? S->latch : 0; }

static void sound_wr(uint16_t a, uint8_t d)
{
    switch (a)
    {
    case 0x8000: S->ay.latch = d; break;
    case 0x8001:
        if (S->ay.latch < 16)
            ay_write(&S->ay, d);
        break;
    case 0x8002: sn_write(&S->sn[0], d); break;
    case 0x8003: sn_write(&S->sn[1], d); break;
    }
}

static void map(void)
{
    MAIN->read = rd, MAIN->write = wr;
    z80_map(MAIN, 0x0000, 0xBFFF, arc.rom[R_CPU], NULL);
    z80_map(MAIN, 0xD000, 0xD7FF, S->text, S->text);
    z80_map(MAIN, 0xE000, 0xEFFF, S->ram, S->ram);
    z80_map(MAIN, 0xF000, 0xFFFF, S->spr, S->spr);
    SOUND->read = sound_rd, SOUND->write = sound_wr;
    z80_map(SOUND, 0x0000, 0x3FFF, arc.rom[R_SOUND], NULL);
    z80_map(SOUND, 0x4000, 0x47FF, S->sound_ram, S->sound_ram);
}

static bool init(void)
{
    static const arc_gfx_layout_t char_layout = {
        8, 8, 2, 512, {4, 0}, {0, 1, 2, 3, 8, 9, 10, 11}, {0, 16, 32, 48, 64, 80, 96, 112}, 128};
    static const arc_gfx_layout_t back_layout = {
        32, 32, 2, 64, {4, 0},
        {0, 1, 2, 3, 8, 9, 10, 11, 512, 513, 514, 515, 520, 521, 522, 523,
         1024, 1025, 1026, 1027, 1032, 1033, 1034, 1035, 1536, 1537, 1538, 1539, 1544, 1545, 1546, 1547},
        {0, 16, 32, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 224, 240,
         256, 272, 288, 304, 320, 336, 352, 368, 384, 400, 416, 432, 448, 464, 480, 496}, 2048};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 4, 256, {0x4000 * 8 + 4, 0x4000 * 8, 4, 0},
        {0, 1, 2, 3, 8, 9, 10, 11, 256, 257, 258, 259, 264, 265, 266, 267},
        {0, 16, 32, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 224, 240}, 512};
    if (!arc_decode_gfx(&chars, arc.rom[R_CHARS], &char_layout) ||
        !arc_decode_gfx(&back, arc.rom[R_BACK], &back_layout) ||
        !arc_decode_gfx(&front, arc.rom[R_FRONT], &sprite_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_SPRITES], &sprite_layout) ||
        !(in_front = arc_alloc(224 * 32, true)))
        return false;
    const uint8_t *prom = arc.rom[R_PROM];
    for (int i = 0; i < 256; i++)
    {
        arc.palette[i] = (prom[P_RGB + i] & 15) * 0x110000 | (prom[P_RGB + 0x100 + i] & 15) * 0x1100 |
                         (prom[P_RGB + 0x200 + i] & 15) * 0x11;
        // Characters use the last quarter of the colours, the back layer whatever its PROM says, the front layer
        // the second quarter, sprites the upper half with a second PROM picking the sixteen
        char_pens[i] = prom[P_CHAR + i] | 0xC0;
        back_pens[i] = prom[P_BACK + i];
        if (i < 16)
            front_pens[i] = prom[P_FRONT + i] | 0x40;
        spr_pens[i] = prom[P_SPRITE + i] | prom[P_BANK + i] << 4 | 0x80;
    }
    arc.palette_dirty = true;
    map();
    return true;
}

static void reset(void)
{
    ay_reset(&S->ay), sn_reset(&S->sn[0]), sn_reset(&S->sn[1]);
    for (int v = 0x9F; v <= 0xFF; v += 0x20) // The chips are silent until the program says otherwise
        sn_write(&S->sn[0], v), sn_write(&S->sn[1], v);
    S->layers = S->text_on = 0;
}

// A PROM on the board says on which lines the CPUs are interrupted: bit 3 the main one (bits 0 and 1 pick the
// restart it is handed), bit 2 the sound one
static void frame(uint32_t buttons)
{
    const uint8_t *irq_prom = arc.rom[R_PROM] + P_IRQ;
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
    const uint8_t *maps = arc.rom[R_MAP];
    // Back layer: 32x32 tiles, eight rows of them, 2048 pixels long
    if (s->layers & 0x10)
    {
        int scroll = (s->scroll[4] | s->scroll[5] << 8) & 2047;
        for (int col = scroll >> 5, n = 0; n < 9; n++, col = (col + 1) & 63)
        {
            int x = ((col << 5) - scroll) & 2047;
            if (x > 255)
                x -= 2048;
            for (int row = 0; row < 8; row++)
            {
                const uint8_t *t = maps + M_BACK + (col & 7) + (row << 3) + (col >> 3 << 7);
                arc_draw(fb, pitch, &full, &back, t[0] & 0x3F, back_pens + (t[64] & 0x3F) * 4, t[0] & 0x40, t[0] & 0x80,
                         x, row * 32 - 16);
            }
        }
    }
    else
        for (int y = 0; y < 224; y++)
            memset(fb + y * pitch, 0, 256);
    // Sprites: the first in the list wins. Bit 6 of the colour byte puts one behind the front layer, where it
    // still hides the sprites after it. So: sprites first, last to first, then the front layer around them.
    memset(in_front, 0, 224 * 32);
    if (s->layers & 0x40)
        for (int offs = 0xFE0; offs >= 0; offs -= 32)
        {
            const uint8_t *o = s->spr + offs;
            int sx = o[3] - ((o[1] & 0x80) << 1), sy = o[2] - 16;
            if (sx <= -16 || sy <= -16 || sy > 223)
                continue;
            const uint8_t *src = sprites.pixels + o[0] * 256, *pens = spr_pens + (o[1] & 0x0F) * 16;
            const bool flipx = o[1] & 0x10, flipy = o[1] & 0x20, behind = o[1] & 0x40;
            for (int r = 0; r < 16; r++)
            {
                int y = sy + r;
                if (y < 0 || y > 223)
                    continue;
                for (int c = 0; c < 16; c++)
                {
                    int x = sx + c, p = src[(flipy ? 15 - r : r) * 16 + (flipx ? 15 - c : c)];
                    if (!p || x < 0 || x > 255)
                        continue;
                    fb[y * pitch + x] = pens[p];
                    if (behind)
                        in_front[y][x >> 3] &= ~(1 << (x & 7));
                    else
                        in_front[y][x >> 3] |= 1 << (x & 7);
                }
            }
        }
    // Front layer: 16x16 tiles, 2048 pixels each way
    if (s->layers & 0x20)
    {
        int scroll_x = (s->scroll[0] | s->scroll[1] << 8) & 2047, scroll_y = (s->scroll[2] | s->scroll[3] << 8) & 2047;
        for (int y = 0; y < 224; y++)
        {
            int my = (y + 16 + scroll_y) & 2047, row = my >> 4;
            uint8_t *d = fb + y * pitch;
            const uint8_t *mask = in_front[y];
            for (int x = 0; x < 256;)
            {
                int mx = (x + scroll_x) & 2047, col = mx >> 4;
                const uint8_t *src = front.pixels + (my & 15) * 16 +
                    maps[M_FRONT + (col & 15) + ((row & 15) << 4) + ((col >> 4) << 8) + ((row >> 4) << 11)] * 256;
                for (int px = mx & 15; px < 16 && x < 256; px++, x++)
                    if (src[px] && !(mask[x >> 3] & 1 << (x & 7)))
                        d[x] = front_pens[src[px]];
            }
        }
    }
    if (s->text_on)
        for (int r = 2; r < 30; r++)
            for (int col = 0; col < 32; col++)
            {
                const uint8_t *t = s->text + r * 32 + col;
                arc_draw_mask(fb, pitch, &full, &chars, t[0] | (t[0x400] & 0x80) << 1, char_pens + (t[0x400] & 0x3F) * 4,
                              SEE_THROUGH, false, false, col * 8, r * 8 - 16);
            }
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count], sn[count];
    memset(mix, 0, sizeof(mix)), memset(sn, 0, sizeof(sn));
    ay_mix(&S->ay, AY_CLOCK, mix, count, arc.sample_rate);
    sn_mix(&S->sn[0], SN_CLOCK, sn, count, arc.sample_rate), sn_mix(&S->sn[1], SN_CLOCK, sn, count, arc.sample_rate);
    for (int i = 0; i < count; i++)
        out[i] = mix[i] * 3 / 20 + sn[i] * 12 / 25; // MAME's levels: 0.10 for the AY, 0.36 for each SN
}

static const arc_dip_t dips[] = {
    {"Lives", "1|2|3|5", 0, 0x0C, {0x08, 0x04, 0x0C, 0x00}},
    {"Bonus life", "50K 100K +250K|100K +250K|100K 250K +500K|250K 500K 2M 5M", 0, 0x03, {0x03, 0x02, 0x01, 0x00}},
    {"Language", "English|Japanese", 0, 0x20, {0x00, 0x20}},
    {"Continue", "Yes|No", 1, 0x40, {0x40, 0x00}},
    {"Demo sounds", "On|Off", 1, 0x80, {0x80, 0x00}},
    {0},
};

static const arc_board_t board = {
    .width = 256, .height = 224, .rotate = 270, .fps = 59.637f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = map,
    .dips = dips, .dip_default = {0xDF, 0xFF},
};

#define REST                                                                                                       \
    {"h01_ee08.bin", 0x96a65c1d, R_BACK, 0x0000, 0x4000},    {"a03_ee06.bin", 0x6039bdd1, R_FRONT, 0x0000, 0x4000},  \
    {"a02_ee05.bin", 0xb32d8252, R_FRONT, 0x4000, 0x4000},   {"j11_ee10.bin", 0xbc83e265, R_SPRITES, 0x0000, 0x4000},\
    {"j12_ee11.bin", 0x0e0f300d, R_SPRITES, 0x4000, 0x4000}, {"c01_ee07.bin", 0x3625a68d, R_MAP, M_FRONT, 0x4000},   \
    {"h04_ee09.bin", 0x6057c907, R_MAP, M_BACK, 0x2000},     {"06l_e-06.bin", 0x712ac508, R_PROM, P_IRQ, 0x100},     \
    {"02d_e-02.bin", 0x8d0d5935, R_PROM, P_RGB, 0x100},      {"03d_e-03.bin", 0xd3c17efc, R_PROM, P_RGB + 0x100, 0x100}, \
    {"04d_e-04.bin", 0x58ba964c, R_PROM, P_RGB + 0x200, 0x100}, {"06f_e-05.bin", 0x35a03579, R_PROM, P_CHAR, 0x100}, \
    {"l04_e-10.bin", 0x1dfad87a, R_PROM, P_BACK, 0x100},     {"c04_e-07.bin", 0x850064e0, R_PROM, P_FRONT, 0x100},   \
    {"l09_e-11.bin", 0x2bb68710, R_PROM, P_SPRITE, 0x100},   {"l10_e-12.bin", 0x173184ef, R_PROM, P_BANK, 0x100}, {0}

static const arc_rom_t exedexes_roms[] = {
    {"11m_ee04.bin", 0x44140dbd, R_CPU, 0x0000, 0x4000}, {"10m_ee03.bin", 0xbf72cfba, R_CPU, 0x4000, 0x4000},
    {"09m_ee02.bin", 0x7ad95e2f, R_CPU, 0x8000, 0x4000}, {"11e_ee01.bin", 0x73cdf3b2, R_SOUND, 0x0000, 0x4000},
    {"05c_ee00.bin", 0xcadb75bd, R_CHARS, 0x0000, 0x2000}, REST};

static const arc_rom_t savgbees_roms[] = {
    {"ee04e.11m", 0xc0caf442, R_CPU, 0x0000, 0x4000}, {"ee03e.10m", 0x9cd70ae1, R_CPU, 0x4000, 0x4000},
    {"ee02e.9m", 0xa04e6368, R_CPU, 0x8000, 0x4000},  {"ee01e.11e", 0x93d3f952, R_SOUND, 0x0000, 0x4000},
    {"ee00e.5c", 0x5972f95f, R_CHARS, 0x0000, 0x2000}, REST};

#define SIZES                                                                                                      \
    {[R_CPU] = 0xC000, [R_SOUND] = 0x4000, [R_MAP] = 0x6000, [R_CHARS] = 0x2000, [R_BACK] = 0x4000,                \
     [R_FRONT] = 0x8000, [R_SPRITES] = 0x8000, [R_PROM] = 0x900}
const arc_game_t arc_exedexes = {"exedexes", NULL, "Exed Exes", &board, 0, exedexes_roms, SIZES};
const arc_game_t arc_savgbees = {"savgbees", "exedexes", "Savage Bees", &board, 0, savgbees_roms, SIZES};
