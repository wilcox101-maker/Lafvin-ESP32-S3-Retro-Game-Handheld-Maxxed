// Tehkan Pinball Action board: two Z80s, three AY-3-8910s, a Z80 CTC that times the music.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/tehkan/pbaction.cpp (BSD-3-Clause, Nicola Salmoria) and, for the CTC,
// src/devices/machine/z80ctc.cpp (BSD-3-Clause, Wilbert Pol). Only the plain set runs here: the others have an
// encrypted program.
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_SOUND, R_FG = 3, R_BG, R_SPRITES };
enum { CTC_INT = 1, CTC_SERVING = 2 };
// Bits of a CTC channel's control word, and one of this code's own
enum { C_IRQ = 0x80, C_COUNTER = 0x40, C_PRE256 = 0x20, C_RISING = 0x10, C_TRIGGER = 0x08, C_LOAD = 0x04,
       C_RESET = 0x02, C_CONTROL = 0x01, C_WAITING = 0x100 };

#define SLICES   250     // Per frame of 1/60 s: 266 2/3 cycles of the 4 MHz main CPU, 200 of the 3 MHz sound CPU
#define AY_CLOCK 1500000

typedef struct
{
    uint16_t mode, tconst, down;
    uint8_t input, state, running;
    uint32_t next, period; // In sound CPU cycles: the CTC runs from the same 3 MHz
} ctc_channel_t;

typedef struct
{
    uint8_t ram[0x1000], fg[0x400], fg_attr[0x400], bg[0x400], bg_attr[0x400], spr[0x80], pal[0x200];
    uint8_t sound_ram[0x800];
    uint8_t nmi_mask, nmi_line, flip, latch, ctc_vector, main_thirds;
    int16_t scroll;
    uint32_t sound_total;
    ctc_channel_t ctc[4];
    ay_t ay[3];
} state_t;

#define S     ((state_t *)arc.state)
#define MAIN  (&arc.cpu[0])
#define SOUND (&arc.cpu[1])

static arc_gfx_t fg_tiles, bg_tiles, sprites, big_sprites;
static uint32_t pressed;
static bool pal_changed;

// ---- Z80 CTC ----

static uint32_t sound_now(void) { return S->sound_total - SOUND->r.cycles; }

// The interrupt line follows the highest channel that asks, unless a higher one is still being served
static void ctc_line(void)
{
    bool ask = false;
    for (int ch = 0; ch < 4 && !(S->ctc[ch].state & CTC_SERVING); ch++)
        ask |= S->ctc[ch].state & CTC_INT;
    z80_irq(SOUND, ask);
}

static void ctc_zero(ctc_channel_t *c)
{
    if (c->mode & C_IRQ)
        c->state |= CTC_INT, ctc_line();
    c->down = c->tconst;
}

static void ctc_sync(void)
{
    uint32_t now = sound_now();
    for (int ch = 0; ch < 4; ch++)
        for (ctc_channel_t *c = &S->ctc[ch]; c->running && (int32_t)(now - c->next) >= 0; c->next += c->period)
            ctc_zero(c);
}

static void ctc_start(ctc_channel_t *c)
{
    c->period = ((c->mode & C_PRE256) ? 256 : 16) * c->tconst;
    c->next = sound_now() + c->period;
    c->running = 1;
}

static uint8_t ctc_read(int ch)
{
    const ctc_channel_t *c = &S->ctc[ch];
    ctc_sync();
    if (!c->running || (c->mode & C_WAITING))
        return c->down;
    return (c->next - sound_now()) / ((c->mode & C_PRE256) ? 256 : 16) + 1;
}

static void ctc_write(int ch, uint8_t d)
{
    ctc_channel_t *c = &S->ctc[ch];
    ctc_sync();
    if (c->mode & C_LOAD) // The byte after a control word that announced it: the time constant
    {
        c->tconst = d ? d : 0x100;
        c->mode &= ~(C_LOAD | C_RESET);
        c->running = 0;
        if (c->mode & C_COUNTER)
            ; // Counts pulses on its input
        else if (!(c->mode & C_TRIGGER))
            ctc_start(c);
        else
            c->mode |= C_WAITING;
        c->down = c->tconst;
    }
    else if (!(d & C_CONTROL))
    {
        if (ch == 0)
            S->ctc_vector = d & 0xF8;
    }
    else
    {
        if (d & C_RESET)
            c->down = ctc_read(ch);
        if ((d & C_RESET) || (!(c->mode & C_COUNTER) && (d & C_COUNTER)))
            c->running = 0;
        c->mode = d;
        if (!(d & C_IRQ) && (c->state & CTC_INT))
            c->state &= ~CTC_INT, ctc_line();
    }
}

static void ctc_input(int ch, bool level)
{
    ctc_channel_t *c = &S->ctc[ch];
    ctc_sync();
    if (level == c->input)
        return;
    c->input = level;
    if (!!(c->mode & C_RISING) != level)
        return;
    if ((c->mode & C_WAITING) && !(c->mode & C_COUNTER))
        ctc_start(c);
    c->mode &= ~C_WAITING;
    if ((c->mode & C_COUNTER) && --c->down == 0)
        ctc_zero(c);
}

static uint8_t ctc_ack(void)
{
    for (int ch = 0; ch < 4; ch++)
        if (S->ctc[ch].state & CTC_INT)
        {
            S->ctc[ch].state = CTC_SERVING;
            ctc_line();
            return S->ctc_vector + ch * 2;
        }
    return S->ctc_vector;
}

static void ctc_reti(void)
{
    for (int ch = 0; ch < 4; ch++)
        if (S->ctc[ch].state & CTC_SERVING)
        {
            S->ctc[ch].state &= ~CTC_SERVING;
            ctc_line();
            return;
        }
}

// ---- Main CPU ----

static uint8_t rd(uint16_t a)
{
    uint8_t v = 0;
    if (a >= 0xE000 && a < 0xE080)
        return S->spr[a - 0xE000];
    if (a >= 0xE400 && a < 0xE600)
        return S->pal[a - 0xE400];
    switch (a)
    {
    case 0xE600: // Four buttons, two a side. Which of 3 and 4 serves the ball and which shakes: see the docs
        if (pressed & ARC_LEFT) v |= 0x08;
        if (pressed & ARC_FIRE) v |= 0x10;
        if (pressed & ARC_FIRE2) v |= 0x01;
        if (pressed & ARC_UP) v |= 0x04;
        return v;
    case 0xE602:
        if (pressed & ARC_COIN) v |= 0x01;
        if (pressed & ARC_START) v |= 0x04;
        if (pressed & ARC_START2) v |= 0x08;
        return v;
    case 0xE604: return arc.dip[0];
    case 0xE605: return arc.dip[1];
    }
    return 0;
}

static void wr(uint16_t a, uint8_t d)
{
    if (a >= 0xE000 && a < 0xE080)
        S->spr[a - 0xE000] = d;
    else if (a >= 0xE400 && a < 0xE600)
        S->pal[a - 0xE400] = d, pal_changed = true;
    else if (a == 0xE600)
    {
        S->nmi_mask = d & 1;
        if (!S->nmi_mask)
            S->nmi_line = 0;
    }
    else if (a == 0xE604)
        S->flip = d & 1;
    else if (a == 0xE606)
        S->scroll = S->flip ? 3 - d : d - 3;
    else if (a == 0xE800) // A command for the sound CPU: a pulse on the CTC's first input tells it
        S->latch = d, ctc_input(0, false), ctc_input(0, true);
}

// ---- Sound CPU ----

static uint8_t sound_rd(uint16_t a) { return a == 0x8000 ? S->latch : 0; }
static void sound_wr(uint16_t a, uint8_t d) {}

static uint8_t sound_in(uint16_t port) { return (port & 0xFC) ? 0 : ctc_read(port & 3); }

static void sound_out(uint16_t port, uint8_t d)
{
    port &= 0xFF;
    if (port < 4)
        ctc_write(port, d);
    else if (port >= 0x10 && port < 0x40 && !(port & 0x0E))
    {
        ay_t *ay = &S->ay[(port >> 4) - 1];
        if (!(port & 1))
            ay->latch = d;
        else if (ay->latch < 16)
            ay_write(ay, d);
    }
}

static void map(void)
{
    MAIN->read = rd, MAIN->write = wr;
    z80_map(MAIN, 0x0000, 0xBFFF, arc.rom[R_CPU], NULL);
    z80_map(MAIN, 0xC000, 0xCFFF, S->ram, S->ram);
    z80_map(MAIN, 0xD000, 0xD3FF, S->fg, S->fg);
    z80_map(MAIN, 0xD400, 0xD7FF, S->fg_attr, S->fg_attr);
    z80_map(MAIN, 0xD800, 0xDBFF, S->bg, S->bg);
    z80_map(MAIN, 0xDC00, 0xDFFF, S->bg_attr, S->bg_attr);
    SOUND->read = sound_rd, SOUND->write = sound_wr, SOUND->in = sound_in, SOUND->out = sound_out;
    SOUND->irq_ack = ctc_ack, SOUND->reti = ctc_reti;
    z80_map(SOUND, 0x0000, 0x1FFF, arc.rom[R_SOUND], NULL);
    z80_map(SOUND, 0x4000, 0x47FF, S->sound_ram, S->sound_ram);
}

static bool init(void)
{
#define ROW8(n)  n, n + 1, n + 2, n + 3, n + 4, n + 5, n + 6, n + 7
#define COL8(n)  n, n + 8, n + 16, n + 24, n + 32, n + 40, n + 48, n + 56
    static const arc_gfx_layout_t fg_layout = {8, 8, 3, 1024, {0, 0x2000 * 8, 0x4000 * 8}, {ROW8(0)}, {COL8(0)}, 64};
    static const arc_gfx_layout_t bg_layout = {
        8, 8, 4, 2048, {0, 0x4000 * 8, 0x8000 * 8, 0xC000 * 8}, {ROW8(0)}, {COL8(0)}, 64};
    static const arc_gfx_layout_t sprite_layout = {
        16, 16, 3, 256, {0, 0x2000 * 8, 0x4000 * 8}, {ROW8(0), ROW8(64)}, {COL8(0), COL8(128)}, 256};
    static const arc_gfx_layout_t big_layout = { // 32 of them, in the second half of the same ROMs
        32, 32, 3, 32, {0, 0x2000 * 8, 0x4000 * 8},
        {ROW8(0), ROW8(64), ROW8(256), ROW8(320)}, {COL8(0), COL8(128), COL8(512), COL8(640)}, 1024};
    if (!arc_decode_gfx(&fg_tiles, arc.rom[R_FG], &fg_layout) || !arc_decode_gfx(&bg_tiles, arc.rom[R_BG], &bg_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_SPRITES], &sprite_layout) ||
        !arc_decode_gfx(&big_sprites, arc.rom[R_SPRITES] + 0x1000, &big_layout))
        return false;
    map();
    return true;
}

static void reset(void)
{
    for (int i = 0; i < 3; i++)
        ay_reset(&S->ay[i]);
    for (int ch = 0; ch < 4; ch++)
        S->ctc[ch].mode = C_RESET, S->ctc[ch].tconst = 0x100;
    pal_changed = true;
}

static void restored(void) { pal_changed = true; }

// Runs the sound CPU, stopping at every moment a CTC timer runs out so that its interrupt comes on time
static void run_sound(int cycles)
{
    while (cycles > 0)
    {
        ctc_sync();
        int step = cycles;
        uint32_t now = sound_now();
        for (int ch = 0; ch < 4; ch++)
            if (S->ctc[ch].running && (int32_t)(S->ctc[ch].next - now) < step)
                step = S->ctc[ch].next - now;
        if (step < 1)
            step = 1;
        S->sound_total += step;
        z80_run(SOUND, step);
        cycles -= step;
    }
    ctc_sync();
}

static void ARC_HOT frame(uint32_t buttons)
{
    pressed = buttons;
    if (S->nmi_mask && !S->nmi_line) // The beam leaves the picture
        S->nmi_line = 1, z80_nmi(MAIN);
    for (int i = 0; i < SLICES; i++)
    {
        S->main_thirds += 800 % 3;
        z80_run(MAIN, 800 / 3 + S->main_thirds / 3);
        S->main_thirds %= 3;
        run_sound(200);
    }
    if (pal_changed) // The program sets the colours: twelve bits each, red in the low four
    {
        for (int i = 0; i < 256; i++)
        {
            uint32_t v = S->pal[i * 2] | S->pal[i * 2 + 1] << 8;
            arc.palette[i] = ((v & 15) << 16 | (v >> 4 & 15) << 8 | (v >> 8 & 15)) * 17;
        }
        arc.palette_dirty = true, pal_changed = false;
    }
}

static void draw_layer(uint8_t *fb, int pitch, const arc_gfx_t *gfx, const uint8_t *codes, const uint8_t *attrs, bool fg)
{
    const state_t *s = S;
    static const arc_clip_t full = {0, 0, 255, 223};
    static uint8_t pens[256];
    if (!pens[1])
        for (int i = 0; i < 256; i++)
            pens[i] = i;
    for (int row = 2; row < 30; row++)
        for (int col = 0; col < 32; col++)
        {
            uint8_t attr = attrs[row * 32 + col];
            int code = codes[row * 32 + col] + 0x10 * (attr & (fg ? 0x30 : 0x70));
            const uint8_t *p = fg ? pens + (attr & 0x0F) * 8 : pens + 128 + (attr & 0x07) * 16;
            bool fx = (fg && (attr & 0x40)) != s->flip, fy = !!(attr & 0x80) != s->flip;
            int x = (s->flip ? 248 - col * 8 + s->scroll : col * 8 - s->scroll) & 0xFF;
            int y = (s->flip ? 248 - row * 8 : row * 8) - 16;
            for (int wrap = 0; wrap <= 256; wrap += 256)
            {
                if (x - wrap <= -8)
                    continue;
                if (fg)
                    arc_draw_mask(fb, pitch, &full, gfx, code, p, -1, fx, fy, x - wrap, y);
                else
                    arc_draw(fb, pitch, &full, gfx, code, p, fx, fy, x - wrap, y);
            }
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
    draw_layer(fb, pitch, &bg_tiles, s->bg, s->bg_attr, false);
    for (int o = 0x7C; o >= 0; o -= 4)
    {
        const uint8_t *p = s->spr + o;
        if (o > 0 && (p[-4] & 0x80)) // The entry before is a big one and uses this one's slot
            continue;
        bool big = p[0] & 0x80, fx = p[1] & 0x40, fy = p[1] & 0x80;
        int x = p[3], y = (big ? 225 : 241) - p[2];
        if (s->flip)
            x = (big ? 224 : 240) - x, y = (big ? 225 : 241) - y, fx = !fx, fy = !fy;
        arc_draw_mask(fb, pitch, &full, big ? &big_sprites : &sprites, big ? p[0] & 31 : p[0], pens + (p[1] & 0x0F) * 8,
                      -1, fx, fy, x + (s->flip ? s->scroll : -s->scroll), y - 16);
    }
    draw_layer(fb, pitch, &fg_tiles, s->fg, s->fg_attr, true);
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
    {"Balls", "2|3|4|5", 0, 0x30, {0x30, 0x00, 0x10, 0x20}},
    {"Demo sound", "On|Off", 0, 0x80, {0x00, 0x80}},
    {"Extra", "Easy|Hard", 1, 0x08, {0x00, 0x08}},
    {"Flippers", "Easy|Medium|Hard|Hardest", 1, 0x30, {0x00, 0x10, 0x20, 0x30}},
    {"Outlanes", "Easy|Medium|Hard|Hardest", 1, 0xC0, {0x00, 0x40, 0x80, 0xC0}},
    {0},
};

static const arc_board_t board = {
    .width = 256, .height = 224, .rotate = 90, .fps = 60.0f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = restored,
    .dips = dips, .dip_default = {0x40, 0x00},
};

static const arc_rom_t roms[] = {
    {"b-p7.bin", 0x8d6dcaae, R_CPU, 0x0000, 0x4000}, {"b-n7.bin", 0xd54d5402, R_CPU, 0x4000, 0x4000},
    {"b-l7.bin", 0xe7412d68, R_CPU, 0x8000, 0x2000}, {"a-e3.bin", 0x0e53a91f, R_SOUND, 0x0000, 0x2000},
    {"a-s6.bin", 0x9a74a8e1, R_FG, 0x0000, 0x2000}, {"a-s7.bin", 0x5ca6ad3c, R_FG, 0x2000, 0x2000},
    {"a-s8.bin", 0x9f00b757, R_FG, 0x4000, 0x2000}, {"a-j5.bin", 0x21efe866, R_BG, 0x0000, 0x4000},
    {"a-j6.bin", 0x7f984c80, R_BG, 0x4000, 0x4000}, {"a-j7.bin", 0xdf69e51b, R_BG, 0x8000, 0x4000},
    {"a-j8.bin", 0x0094cb8b, R_BG, 0xC000, 0x4000}, {"b-c7.bin", 0xd1795ef5, R_SPRITES, 0x0000, 0x2000},
    {"b-d7.bin", 0xf28df203, R_SPRITES, 0x2000, 0x2000}, {"b-f7.bin", 0xaf6e9817, R_SPRITES, 0x4000, 0x2000}, {0}};

const arc_game_t arc_pbaction = {
    "pbaction", NULL, "Pinball Action", &board, 0, roms,
    {[R_CPU] = 0xC000, [R_SOUND] = 0x2000, [R_FG] = 0x6000, [R_BG] = 0x10000, [R_SPRITES] = 0x6000}};
