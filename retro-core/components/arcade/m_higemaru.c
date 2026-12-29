// Capcom Pirate Ship Higemaru board (84603-1): one Z80, two AY-3-8910s that it writes itself, one character
// layer and sixteen-colour sprites. A PROM says on which lines of the picture the Z80 is interrupted.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/capcom/higemaru.cpp (BSD-3-Clause, Mirko Buffoni).
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_CHARS = 3, R_SPRITES, R_PROMS, R_IRQ };

#define LINES       262     // 6 MHz pixel clock, 384 pixels a line: 59.64 pictures a second
#define LINE_CYCLES 192     // 3 MHz
#define AY_CLOCK    1500000 // 12 MHz / 8

typedef struct
{
    uint8_t video[0x400], colour[0x400], spr[0x400], ram[0x1000];
    uint8_t control;
    ay_t ay[2];
} state_t;

#define S    ((state_t *)arc.state)
#define MAIN (&arc.cpu[0])

static arc_gfx_t chars, sprites;
static uint8_t char_pens[128], sprite_pens[256];
static uint32_t pressed;

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0xFF;
    switch (a)
    {
    case 0xC000:
        if (pressed & ARC_RIGHT) v &= ~0x01;
        if (pressed & ARC_LEFT) v &= ~0x02;
        if (pressed & ARC_DOWN) v &= ~0x04;
        if (pressed & ARC_UP) v &= ~0x08;
        return v;
    case 0xC002:
        if (pressed & ARC_FIRE) v &= ~0x08;
        if (pressed & ARC_START2) v &= ~0x10;
        if (pressed & ARC_START) v &= ~0x20;
        if (pressed & ARC_COIN) v &= ~0x80;
        return v;
    case 0xC003: return arc.dip[0];
    case 0xC004: return arc.dip[1];
    }
    return 0xFF; // C001: the second player's stick, for a table cabinet
}

static void wr(uint16_t a, uint8_t d)
{
    switch (a)
    {
    case 0xC800: S->control = d; break; // Bit 7 flips the picture; bits 0 and 1 are coin counters
    case 0xC801: S->ay[0].latch = d; break;
    case 0xC803: S->ay[1].latch = d; break;
    case 0xC802:
    case 0xC804:
        if (S->ay[a == 0xC804].latch < 16)
            ay_write(&S->ay[a == 0xC804], d);
        break;
    }
}

static void map(void)
{
    MAIN->read = rd, MAIN->write = wr;
    z80_map(MAIN, 0x0000, 0x7FFF, arc.rom[R_CPU], NULL);
    z80_map(MAIN, 0xD000, 0xD3FF, S->video, S->video);
    z80_map(MAIN, 0xD400, 0xD7FF, S->colour, S->colour);
    z80_map(MAIN, 0xD800, 0xDBFF, S->spr, S->spr); // The sprite list is D880-D9FF
    z80_map(MAIN, 0xE000, 0xEFFF, S->ram, S->ram);
}

static bool init(void)
{
#define STEP4(n) n, n + 1, n + 2, n + 3
#define ROWS8(n) n, n + 16, n + 32, n + 48, n + 64, n + 80, n + 96, n + 112
#define HALF     (0x2000 * 8)
    static const arc_gfx_layout_t char_layout = {8, 8, 2, 512, {4, 0}, {STEP4(0), STEP4(8)}, {ROWS8(0)}, 128};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 4, 128, {HALF + 4, HALF, 4, 0}, {STEP4(0), STEP4(8), STEP4(256), STEP4(264)}, {ROWS8(0), ROWS8(128)}, 512};
    if (!arc_decode_gfx(&chars, arc.rom[R_CHARS], &char_layout) || !arc_decode_gfx(&sprites, arc.rom[R_SPRITES], &sprite_layout))
        return false;
    // 32 colours from one PROM: three bits of red, three of green, two of blue. Characters pick four of the first
    // sixteen, sprites sixteen of the second sixteen.
    const uint8_t *prom = arc.rom[R_PROMS];
    for (int i = 0; i < 32; i++)
    {
        uint8_t v = prom[i];
        int r = 0x21 * (v & 1) + 0x47 * (v >> 1 & 1) + 0x97 * (v >> 2 & 1);
        int g = 0x21 * (v >> 3 & 1) + 0x47 * (v >> 4 & 1) + 0x97 * (v >> 5 & 1);
        int b = 0x47 * (v >> 6 & 1) + 0x97 * (v >> 7 & 1);
        arc.palette[i] = r << 16 | g << 8 | b;
    }
    for (int i = 0; i < 128; i++)
        char_pens[i] = prom[0x20 + i] & 0x0F;
    for (int i = 0; i < 256; i++)
        sprite_pens[i] = (prom[0x120 + i] & 0x0F) | 0x10;
    arc.palette_dirty = true;
    map();
    return true;
}

static void reset(void)
{
    ay_reset(&S->ay[0]), ay_reset(&S->ay[1]);
}

// The PROM is read with the line number: bit 3 asks for an interrupt, bits 0 and 1 pick which restart the Z80
// is handed (the real PROM: RST 08 at line 109, RST 10 at line 240, where the picture ends).
static void ARC_HOT frame(uint32_t buttons)
{
    pressed = buttons;
    const uint8_t *prom = arc.rom[R_IRQ];
    for (int i = 0; i < LINES; i++)
    {
        uint8_t irq = prom[(240 + i) % LINES & 0xFF];
        if (irq & 8)
        {
            MAIN->r.irq_vector = 0xC7 | (irq << 3 & 0x18);
            z80_irq_hold(MAIN);
        }
        z80_run(MAIN, LINE_CYCLES);
    }
}

static void ARC_HOT render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 255, 223};
    bool flip = s->control & 0x80;
    for (int row = 2; row < 30; row++)
        for (int col = 0; col < 32; col++)
        {
            uint8_t attr = s->colour[row * 32 + col];
            arc_draw(fb, pitch, &full, &chars, s->video[row * 32 + col] | (attr & 0x80) << 1, char_pens + (attr & 0x1F) * 4,
                     !!(attr & 0x20) ^ flip, !!(attr & 0x40) ^ flip, flip ? 248 - col * 8 : col * 8,
                     (flip ? 248 - row * 8 : row * 8) - 16);
        }
    // 24 sprites of 16 bytes, the last drawn first; one that runs off the right edge comes back in on the left
    for (int offs = 0x1F0; offs >= 0x80; offs -= 16)
    {
        const uint8_t *p = s->spr + offs;
        int x = p[12], y = p[8];
        bool fx = p[4] & 0x10, fy = p[4] & 0x20;
        if (flip)
            x = 240 - x, y = 240 - y, fx = !fx, fy = !fy;
        const uint8_t *pens = sprite_pens + (p[4] & 0x0F) * 16, *src = sprites.pixels + (p[0] & 0x7F) * 256;
        for (int r = 0; r < 16; r++)
        {
            int py = y - 16 + r;
            if (py < 0 || py > 223)
                continue;
            for (int c = 0; c < 16; c++)
            {
                uint8_t v = src[(fy ? 15 - r : r) * 16 + (fx ? 15 - c : c)];
                int px = x + c >= 256 ? x + c - 256 : x + c;
                if (v != 15 && px >= 0) // Pixel value 15 is see-through
                    fb[py * pitch + px] = pens[v];
            }
        }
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
    {"Lives", "1|2|3|5", 0, 0xC0, {0x80, 0x40, 0xC0, 0x00}},
    {"Bonus life", "10K 50K|10K 60K|20K 60K|20K 70K|30K 70K|30K 80K|40K 100K|None", 1, 0x0E,
     {0x0E, 0x0C, 0x0A, 0x08, 0x06, 0x04, 0x02, 0x00}},
    {"Demo sounds", "On|Off", 1, 0x10, {0x10, 0x00}},
    {0},
};

static const arc_board_t board = {
    .width = 256, .height = 224, .rotate = 0, .fps = 59.637f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = map,
    .dips = dips, .dip_default = {0xFF, 0xFE},
};

static const arc_rom_t higemaru_roms[] = {
    {"hg4.p12", 0xdc67a7f9, R_CPU, 0x0000, 0x2000},     {"hg5.m12", 0xf65a4b68, R_CPU, 0x2000, 0x2000},
    {"hg6.p11", 0x5f5296aa, R_CPU, 0x4000, 0x2000},     {"hg7.m11", 0xdc5d455d, R_CPU, 0x6000, 0x2000},
    {"hg3.m1", 0xb37b88c8, R_CHARS, 0x0000, 0x2000},    {"hg1.c14", 0xef4c2f5d, R_SPRITES, 0x0000, 0x2000},
    {"hg2.e14", 0x9133f804, R_SPRITES, 0x2000, 0x2000}, {"hgb4.l9", 0x712ac508, R_IRQ, 0x0000, 0x0100},
    {"hgb3.l6", 0x629cebd8, R_PROMS, 0x0000, 0x0020},   {"hgb5.m4", 0xdbaa4443, R_PROMS, 0x0020, 0x0100},
    {"hgb1.h7", 0x07c607ce, R_PROMS, 0x0120, 0x0100},   {0}};

const arc_game_t arc_higemaru = {
    "higemaru", NULL, "Pirate Ship Higemaru", &board, 0, higemaru_roms,
    {[R_CPU] = 0x8000, [R_CHARS] = 0x2000, [R_SPRITES] = 0x4000, [R_PROMS] = 0x220, [R_IRQ] = 0x100}};
