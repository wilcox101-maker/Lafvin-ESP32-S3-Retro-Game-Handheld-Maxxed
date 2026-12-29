// Konami Time Pilot board: a Z80 for the game, a Z80 with two AY-3-8910s for the sound. Pooyan's board is the same
// idea with the addresses moved, sixteen-colour graphics and one colour PROM.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/konami/timeplt.cpp and src/mame/shared/timeplt_a.cpp (BSD-3-Clause, Nicola Salmoria),
// src/mame/konami/pooyan.cpp (BSD-3-Clause, Allard van der Bas).
// The capacitors that the sound program switches into the output filters are not there.
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_SOUND, R_TILES = 3, R_SPRITES, R_PROMS };
enum { V_TIMEPLT, V_POOYAN };

#define LINES       256      // 60 pictures a second
#define LINE_CYCLES 200      // 3.072 MHz
#define SOUND_CLOCK 1789772  // 14.31818 MHz / 8, for the sound CPU and both sound chips
#define TIMER_LOOP  5120     // Sound CPU cycles in one round of the note timer
#define FIRST_LINE  16       // Lines 16 to 239 are on the screen
#define SPR_FIRST   0x10     // The part of each sprite memory that the board reads
#define SPR_BYTES   0x30

typedef struct
{
    uint8_t ram[0x800], colour[0x400], video[0x400], spr[2][0x100], sound_ram[0x400];
    uint8_t latch[9], nmi_line, line, command;
    uint32_t sound_frac, sound_total; // Cycles handed to the sound CPU: fraction of the current line; place in the timer
    ay_t ay[2];
} state_t;

#define S     ((state_t *)arc.state)
#define MAIN  (&arc.cpu[0])
#define SOUND (&arc.cpu[1])

static arc_gfx_t tiles, sprites;
static uint32_t pressed;
static uint8_t char_pens[256], sprite_pens[256];
static bool pooyan;
// Which bit of the board's latch does what (8: this board has no such bit)
static uint8_t l_nmi, l_flip, l_sound, l_mute, l_video;
// The program moves sprites while the picture is being drawn (the clouds are shown twice that way), so the sprite
// memory is kept as it was at each line. Not part of a save state: the first picture after loading one may be off.
static uint8_t (*line_sprites)[2][SPR_BYTES];

// ---- Main CPU ----

static uint8_t inputs(int which)
{
    uint8_t v = 0xFF;
    switch (which)
    {
    case 0:
        if (pressed & ARC_COIN) v &= ~0x01;
        if (pressed & ARC_START) v &= ~0x08;
        if (pressed & ARC_START2) v &= ~0x10;
        return v;
    case 1:
        if ((pressed & ARC_LEFT) && !pooyan) v &= ~0x01;
        if ((pressed & ARC_RIGHT) && !pooyan) v &= ~0x02;
        if (pressed & ARC_UP) v &= ~0x04;
        if (pressed & ARC_DOWN) v &= ~0x08;
        if (pressed & ARC_FIRE) v &= ~0x10;
        return v;
    case 3: return arc.dip[0];
    }
    return 0xFF; // Second player's controls, for a table cabinet
}

static void latch_w(int bit, uint8_t d)
{
    state_t *s = S;
    d &= 1;
    if (bit == l_nmi && !d)
        s->nmi_line = 0;
    if (bit == l_sound && d && !s->latch[bit]) // A flip-flop, cleared when the sound CPU takes the interrupt
        z80_irq_hold(SOUND);
    s->latch[bit] = d;
}

static uint8_t rd(uint16_t a)
{
    if ((a & 0xF000) == 0xB000)
        return S->spr[a >> 10 & 1][a & 0xFF];
    if ((a & 0xF000) != 0xC000)
        return 0xFF;
    if (!(a & 0x0300))
        return S->line; // The line the beam is on
    if (!(a & 0x0200))
        return 0xFF;
    if (!(a & 0x0100))
        return arc.dip[1];
    return inputs(a >> 5 & 3);
}

static void wr(uint16_t a, uint8_t d)
{
    state_t *s = S;
    if ((a & 0xF000) == 0xB000)
        s->spr[a >> 10 & 1][a & 0xFF] = d;
    else if ((a & 0xF300) == 0xC000)
        s->command = d;
    else if (a >= 0xC300 && a <= 0xC30F) // An eight-bit latch, one bit per address pair
        latch_w(a >> 1 & 7, d);
}

// Pooyan: everything from A000 up that has address line 13 high is the switches, the sound command and the latch
static uint8_t rd_pooyan(uint16_t a)
{
    if ((a & 0xF000) == 0x9000)
        return S->spr[a >> 10 & 1][a & 0xFF];
    if ((a & 0xA000) != 0xA000 || (a & 0x0100))
        return 0xFF;
    return (a & 0x80) ? inputs(a >> 5 & 3) : arc.dip[1];
}

static void wr_pooyan(uint16_t a, uint8_t d)
{
    if ((a & 0xF000) == 0x9000)
        S->spr[a >> 10 & 1][a & 0xFF] = d;
    else if ((a & 0xA180) == 0xA100)
        S->command = d;
    else if ((a & 0xA180) == 0xA180)
        latch_w(a & 7, d);
}

#define NMI_ON   (S->latch[l_nmi])
#define FLIP     (!S->latch[l_flip])
#define MUTE     (S->latch[l_mute])
#define VIDEO_ON (l_video > 7 || S->latch[l_video])

// ---- Sound CPU ----

// A chain of counters from the sound CPU's clock: divide by 512, then by ten in the uneven way a 74LS90 counts.
// The sound program times its notes with it.
static uint8_t sound_timer(void)
{
    static const uint8_t steps[10] = {0x00, 0x10, 0x20, 0x30, 0x40, 0x90, 0xA0, 0xB0, 0xA0, 0xD0};
    return steps[(S->sound_total + TIMER_LOOP * 16 - SOUND->r.cycles) % TIMER_LOOP / 512];
}

static uint8_t sound_rd(uint16_t a)
{
    if ((a & 0xD000) != 0x4000) // 4000 and 6000: the chips' data
        return 0xFF;
    int chip = a >> 13 & 1, reg = S->ay[chip].latch;
    if (reg > 15)
        return 0xFF;
    if (chip == 0 && reg == 14)
        return S->command;
    if (chip == 0 && reg == 15)
        return sound_timer();
    return S->ay[chip].regs[reg];
}

static void sound_wr(uint16_t a, uint8_t d)
{
    if (a < 0x4000 || a >= 0x8000) // 8000 and up: the address itself sets the filters
        return;
    ay_t *ay = &S->ay[a >> 13 & 1];
    if (a & 0x1000)
        ay->latch = d;
    else if (ay->latch < 16)
        ay_write(ay, d);
}

static bool init(void)
{
#define STEP4(n) n, n + 1, n + 2, n + 3
#define COL8(n)  n, n + 8, n + 16, n + 24, n + 32, n + 40, n + 48, n + 56
#define HALF     (0x1000 * 8)
    static const arc_gfx_layout_t char_layout = {8, 8, 2, 512, {4, 0}, {STEP4(0), STEP4(64)}, {COL8(0)}, 128};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 2, 256, {4, 0}, {STEP4(0), STEP4(64), STEP4(128), STEP4(192)}, {COL8(0), COL8(256)}, 512};
    static const arc_gfx_layout_t char16_layout = {
        8, 8, 4, 256, {HALF + 4, HALF, 4, 0}, {STEP4(0), STEP4(64)}, {COL8(0)}, 128};
    static const arc_gfx_layout_t sprite16_layout = {
        16, 16, 4, 64, {HALF + 4, HALF, 4, 0}, {STEP4(0), STEP4(64), STEP4(128), STEP4(192)}, {COL8(0), COL8(256)}, 512};
    pooyan = arc.game->variant == V_POOYAN;
    if (!arc_decode_gfx(&tiles, arc.rom[R_TILES], pooyan ? &char16_layout : &char_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_SPRITES], pooyan ? &sprite16_layout : &sprite_layout))
        return false;
    const uint8_t *prom = arc.rom[R_PROMS];
    if (pooyan)
    {
        // 32 colours from one PROM through 1k, 470 and 220 ohm resistors against 1k to ground, which leaves blue,
        // with two resistors, a little short of full; two more PROMs pick sixteen for each character or sprite
        static const float mho[3] = {1 / 1000.f, 1 / 470.f, 1 / 220.f};
        float all = mho[0] + mho[1] + mho[2] + 1 / 1000.f, scale = 255 * all / (mho[0] + mho[1] + mho[2]);
        for (int i = 0; i < 32; i++)
        {
            float r = 0, g = 0, b = 0;
            for (int bit = 0; bit < 3; bit++)
            {
                if (prom[i] >> bit & 1) r += mho[bit] / all;
                if (prom[i] >> (bit + 3) & 1) g += mho[bit] / all;
                if (bit && (prom[i] >> (bit + 5) & 1)) b += mho[bit] / (all - mho[0]);
            }
            arc.palette[i] = (uint32_t)(r * scale + 0.5f) << 16 | (uint32_t)(g * scale + 0.5f) << 8 |
                             (uint32_t)(b * scale + 0.5f);
        }
        for (int i = 0; i < 256; i++)
            char_pens[i] = (prom[0x20 + i] & 0x0F) | 0x10, sprite_pens[i] = prom[0x120 + i] & 0x0F;
        l_nmi = 0, l_sound = 1, l_mute = 2, l_flip = 7, l_video = 8;
    }
    else
    {
        line_sprites = arc_alloc(224 * sizeof(*line_sprites), false);
        if (!line_sprites)
            return false;
        // 32 colours, five bits each, from two PROMs; two more PROMs pick four of them for each character or sprite
        for (int i = 0; i < 32; i++)
        {
            static const uint8_t weight[5] = {0x19, 0x24, 0x35, 0x40, 0x4D};
            uint32_t v = prom[i] << 8 | prom[i + 32], rgb = 0; // Bit 1 up: red, green, blue
            for (int gun = 0; gun < 3; gun++)
            {
                int level = 0;
                for (int bit = 0; bit < 5; bit++)
                    if (v >> (1 + gun * 5 + bit) & 1)
                        level += weight[bit];
                rgb = rgb << 8 | level;
            }
            arc.palette[i] = rgb;
        }
        for (int i = 0; i < 256; i++)
            sprite_pens[i] = prom[0x40 + i] & 0x0F;
        for (int i = 0; i < 128; i++)
            char_pens[i] = (prom[0x140 + i] & 0x0F) + 0x10;
        l_nmi = 0, l_flip = 1, l_sound = 2, l_mute = 3, l_video = 4;
    }
    arc.palette_dirty = true;

    int base = pooyan ? 0x8000 : 0xA000;
    MAIN->read = pooyan ? rd_pooyan : rd, MAIN->write = pooyan ? wr_pooyan : wr;
    z80_map(MAIN, 0x0000, pooyan ? 0x7FFF : 0x5FFF, arc.rom[R_CPU], NULL);
    z80_map(MAIN, base, base + 0x3FF, S->colour, S->colour);
    z80_map(MAIN, base + 0x400, base + 0x7FF, S->video, S->video);
    z80_map(MAIN, base + 0x800, base + 0xFFF, S->ram, S->ram);
    SOUND->read = sound_rd, SOUND->write = sound_wr;
    z80_map(SOUND, 0x0000, 0x2FFF, arc.rom[R_SOUND], NULL);
    for (int a = 0x3000; a < 0x4000; a += 0x400)
        z80_map(SOUND, a, a + 0x3FF, S->sound_ram, S->sound_ram);
    return true;
}

static void reset(void)
{
    ay_reset(&S->ay[0]), ay_reset(&S->ay[1]);
}

static void ARC_HOT frame(uint32_t buttons)
{
    state_t *s = S;
    pressed = buttons;
    if (NMI_ON && !s->nmi_line) // The beam leaves the picture: the line stays up until the program takes it down
        s->nmi_line = 1, z80_nmi(MAIN);
    for (int i = 0; i < LINES; i++)
    {
        s->line = (FIRST_LINE + 224 + i) & 0xFF;
        if (line_sprites && s->line >= FIRST_LINE && s->line < FIRST_LINE + 224)
        {
            memcpy(line_sprites[s->line - FIRST_LINE][0], s->spr[0] + SPR_FIRST, SPR_BYTES);
            memcpy(line_sprites[s->line - FIRST_LINE][1], s->spr[1] + SPR_FIRST, SPR_BYTES);
        }
        z80_run(MAIN, LINE_CYCLES);
        s->sound_frac += (uint32_t)(65536.0 * SOUND_CLOCK / 60 / LINES);
        int n = s->sound_frac >> 16;
        s->sound_frac &= 0xFFFF;
        s->sound_total = (s->sound_total + n) % TIMER_LOOP;
        z80_run(SOUND, n);
    }
}

static void ARC_HOT draw_tiles(uint8_t *fb, int pitch, int layer)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 255, 223};
    bool flip = FLIP;
    for (int row = 2; row < 30; row++)
        for (int col = 0; col < 32; col++)
        {
            uint8_t attr = s->colour[row * 32 + col];
            int code = s->video[row * 32 + col];
            const uint8_t *pens = char_pens + (attr & 0x0F) * 16;
            if (!pooyan)
            {
                if ((attr >> 4 & 1) != layer)
                    continue;
                code |= (attr & 0x20) << 3, pens = char_pens + (attr & 0x1F) * 4;
            }
            arc_draw(fb, pitch, &full, &tiles, code, pens, ((attr >> 6) & 1) != flip, (attr >> 7) != flip,
                     flip ? 248 - col * 8 : col * 8, (flip ? 248 - row * 8 : row * 8) - FIRST_LINE);
        }
}

static void ARC_HOT render(uint8_t *fb, int pitch)
{
    if (!VIDEO_ON)
    {
        for (int y = 0; y < 224; y++)
            memset(fb + y * pitch, char_pens[0], 256);
        return;
    }
    draw_tiles(fb, pitch, 0);
    if (pooyan) // The first drawn first; a sprite is see-through where its colour is the PROM's colour 0
    {
        static const arc_clip_t full = {0, 0, 255, 223};
        const uint8_t *a = S->spr[0] + SPR_FIRST, *b = S->spr[1] + SPR_FIRST;
        for (int n = 0; n < SPR_BYTES; n += 2)
            arc_draw_mask(fb, pitch, &full, &sprites, a[n + 1] & 0x3F, sprite_pens + (b[n] & 0x0F) * 16, 0,
                          !(b[n] & 0x40), b[n] & 0x80, a[n], 240 - b[n + 1] - FIRST_LINE);
        return;
    }
    // Sprites, the last drawn first, for each run of lines over which they stayed where they were
    for (int y0 = 0, y1; y0 < 224; y0 = y1)
    {
        for (y1 = y0 + 1; y1 < 224 && !memcmp(line_sprites[y1], line_sprites[y0], sizeof(*line_sprites)); y1++)
            ;
        arc_clip_t band = {0, y0, 255, y1 - 1};
        const uint8_t *a = line_sprites[y0][0], *b = line_sprites[y0][1];
        for (int n = SPR_BYTES - 2; n >= 0; n -= 2)
        {
            int y = 241 - b[n + 1] - FIRST_LINE;
            if (y > band.y1 || y + 15 < band.y0)
                continue;
            arc_draw_mask(fb, pitch, &band, &sprites, a[n + 1], sprite_pens + (b[n] & 0x3F) * 4, -1, !(b[n] & 0x40),
                          b[n] & 0x80, a[n], y);
        }
    }
    draw_tiles(fb, pitch, 1); // Characters marked as in front
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    ay_mix(&S->ay[0], SOUND_CLOCK, mix, count, arc.sample_rate);
    ay_mix(&S->ay[1], SOUND_CLOCK, mix, count, arc.sample_rate);
    for (int i = 0; i < count; i++)
    {
        int32_t v = MUTE ? 0 : mix[i] * 9 / 10; // MAME's level: three outputs a chip at 0.6 each
        out[i] = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
    }
}

static const arc_dip_t dips[] = {
    {"Lives", "3|4|5", 1, 0x03, {0x03, 0x02, 0x01}},
    {"Bonus life", "10000 50000|20000 60000", 1, 0x08, {0x08, 0x00}},
    {"Difficulty", "1|2|3|4|5|6|7|8", 1, 0x70, {0x70, 0x60, 0x50, 0x40, 0x30, 0x20, 0x10, 0x00}},
    {"Demo sound", "On|Off", 1, 0x80, {0x00, 0x80}},
    {0},
};

static const arc_board_t board = {
    .width = 256, .height = 224, .rotate = 90, .fps = 60.0f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio,
    .dips = dips, .dip_default = {0xFF, 0x4B},
};

#define TIMEPLT(name, p1, c1, p2, c2, p3, c3)                                                               \
    static const arc_rom_t name##_roms[] = {                                                               \
        {p1, c1, R_CPU, 0x0000, 0x2000},              {p2, c2, R_CPU, 0x2000, 0x2000},                     \
        {p3, c3, R_CPU, 0x4000, 0x2000},              {"tm7", 0xd66da813, R_SOUND, 0x0000, 0x1000},        \
        {"tm6", 0xc2507f40, R_TILES, 0x0000, 0x2000}, {"tm4", 0x7e437c3e, R_SPRITES, 0x0000, 0x2000},      \
        {"tm5", 0xe8ca87b9, R_SPRITES, 0x2000, 0x2000}, {"timeplt.b4", 0x34c91839, R_PROMS, 0x0000, 0x0020}, \
        {"timeplt.b5", 0x463b2b07, R_PROMS, 0x0020, 0x0020}, {"timeplt.e9", 0x4bbb2150, R_PROMS, 0x0040, 0x0100}, \
        {"timeplt.e12", 0xf7b7663e, R_PROMS, 0x0140, 0x0100}, {0}}

TIMEPLT(timeplt, "tm1", 0x1551f1b9, "tm2", 0x58636cb5, "tm3", 0xff4e0d83);
TIMEPLT(timepltc, "cd1y", 0x83ec72c2, "cd2y", 0x0dcf5287, "cd3y", 0xc789b912);
TIMEPLT(timeplta, "cd_e1.bin", 0xa4513b35, "cd_e2.bin", 0x38b0c72a, "cd_e3.bin", 0x83846870);

static const arc_dip_t pooyan_dips[] = {
    {"Lives", "3|4|5", 1, 0x03, {0x03, 0x02, 0x01}},
    {"Bonus life", "50000 80000|30000 70000", 1, 0x08, {0x08, 0x00}},
    {"Difficulty", "1|2|3|4|5|6|7|8", 1, 0x70, {0x70, 0x60, 0x50, 0x40, 0x30, 0x20, 0x10, 0x00}},
    {"Demo sound", "On|Off", 1, 0x80, {0x00, 0x80}},
    {0},
};

static const arc_board_t pooyan_board = {
    .width = 256, .height = 224, .rotate = 90, .fps = 60.0f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio,
    .dips = pooyan_dips, .dip_default = {0xFF, 0x7B},
};

#define POOYAN(name, p1, c1, p2, c2, p4, c4, g1, gc1, g2, gc2)                                              \
    static const arc_rom_t name##_roms[] = {                                                               \
        {p1, c1, R_CPU, 0x0000, 0x2000},               {p2, c2, R_CPU, 0x2000, 0x2000},                    \
        {"3.6a", 0xfe1a9e08, R_CPU, 0x4000, 0x2000},   {p4, c4, R_CPU, 0x6000, 0x2000},                    \
        {"xx.7a", 0xfbe2b368, R_SOUND, 0x0000, 0x1000}, {"xx.8a", 0xe1795b3d, R_SOUND, 0x1000, 0x1000},    \
        {g1, gc1, R_TILES, 0x0000, 0x1000},            {g2, gc2, R_TILES, 0x1000, 0x1000},                 \
        {"6.9a", 0xb2d8c121, R_SPRITES, 0x0000, 0x1000}, {"5.8a", 0x1097c2b6, R_SPRITES, 0x1000, 0x1000},  \
        {"pooyan.pr1", 0xa06a6d0e, R_PROMS, 0x0000, 0x0020}, {"pooyan.pr3", 0x8cd4cd60, R_PROMS, 0x0020, 0x0100}, \
        {"pooyan.pr2", 0x82748c0b, R_PROMS, 0x0120, 0x0100}, {0}}

POOYAN(pooyan, "1.4a", 0xbb319c63, "2.5a", 0xa1463d98, "4.7a", 0x9e0f9bcc, "8.10g", 0x931b29eb, "7.9g", 0xbbe6d6e4);
POOYAN(pootan, "poo_ic22.bin", 0x41b23a24, "poo_ic23.bin", 0xc9d94661, "poo_ic25.bin", 0x8ae459ef,
       "poo_ic13.bin", 0x0be802e4, "poo_ic14.bin", 0xcba29096);
// The Stern version has a third program ROM of its own as well
static const arc_rom_t pooyans_roms[] = {
    {"ic22_a4.cpu", 0x916ae7d7, R_CPU, 0x0000, 0x2000},  {"ic23_a5.cpu", 0x8fe38c61, R_CPU, 0x2000, 0x2000},
    {"ic24_a6.cpu", 0x2660218a, R_CPU, 0x4000, 0x2000},  {"ic25_a7.cpu", 0x3d2a10ad, R_CPU, 0x6000, 0x2000},
    {"xx.7a", 0xfbe2b368, R_SOUND, 0x0000, 0x1000},      {"xx.8a", 0xe1795b3d, R_SOUND, 0x1000, 0x1000},
    {"ic13_g10.cpu", 0x7433aea9, R_TILES, 0x0000, 0x1000}, {"ic14_g9.cpu", 0x87c1789e, R_TILES, 0x1000, 0x1000},
    {"6.9a", 0xb2d8c121, R_SPRITES, 0x0000, 0x1000},     {"5.8a", 0x1097c2b6, R_SPRITES, 0x1000, 0x1000},
    {"pooyan.pr1", 0xa06a6d0e, R_PROMS, 0x0000, 0x0020}, {"pooyan.pr3", 0x8cd4cd60, R_PROMS, 0x0020, 0x0100},
    {"pooyan.pr2", 0x82748c0b, R_PROMS, 0x0120, 0x0100}, {0}};

#define POOYAN_SIZES {[R_CPU] = 0x8000, [R_SOUND] = 0x3000, [R_TILES] = 0x2000, [R_SPRITES] = 0x2000, [R_PROMS] = 0x0220}
const arc_game_t arc_pooyan = {"pooyan", NULL, "Pooyan", &pooyan_board, V_POOYAN, pooyan_roms, POOYAN_SIZES};
const arc_game_t arc_pooyans = {"pooyans", "pooyan", "Pooyan (Stern)", &pooyan_board, V_POOYAN, pooyans_roms, POOYAN_SIZES};
const arc_game_t arc_pootan = {"pootan", "pooyan", "Pootan", &pooyan_board, V_POOYAN, pootan_roms, POOYAN_SIZES};

#define SIZES {[R_CPU] = 0x6000, [R_SOUND] = 0x3000, [R_TILES] = 0x2000, [R_SPRITES] = 0x4000, [R_PROMS] = 0x0240}
const arc_game_t arc_timeplt = {"timeplt", NULL, "Time Pilot", &board, 0, timeplt_roms, SIZES};
const arc_game_t arc_timepltc = {"timepltc", "timeplt", "Time Pilot (Centuri)", &board, 0, timepltc_roms, SIZES};
const arc_game_t arc_timeplta = {"timeplta", "timeplt", "Time Pilot (Atari)", &board, 0, timeplta_roms, SIZES};
