// Amstar/Centuri Phoenix board: an Intel 8085A with no interrupts, two layers of characters (one that scrolls, one in
// front of it), and a sound board of 555s, counters and noise beside a chip that plays two tunes by itself.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/phoenix/phoenix.cpp, phoenix_v.cpp, phoenix_a.cpp and src/devices/sound/tms36xx.cpp
// (BSD-3-Clause, Richard Davies, Juergen Buchmueller, Derrick Renaud).
//
// The 8085 program runs on the Z80 core, as Space Invaders' 8080 program does: see docs/lafvin/arcade.md, Known gaps.
#include <math.h>
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_BACK, R_FRONT, R_PROMS };

#define LINE_CYCLES 176 // 2.75 MHz, 352 pixels a line at 5.5 MHz
#define LINES       256
#define SHOWN       208 // Lines on the screen; the rest is the vertical blank the program waits for

typedef struct
{
    float phase; // Part of the present half that has gone by
    uint8_t high;
} timer_t;       // 555 running free

typedef struct
{
    float left;  // Clocks until the output changes over
    uint8_t out;
} note_t;        // A 4-bit counter loaded with the note, and a flip-flop behind it

typedef struct
{
    float step, level, phase; // Changes a sample, 0 to 1, part of the present half gone by
    uint8_t out;
} voice_t;

typedef struct
{
    float siren, filter, wobble;  // Capacitors C7, C5, C22
    note_t note[2];
    timer_t ic44, ic51;
    float hp1, hp2, hp_out;       // Coupling capacitors
    float c24, c25;               // Noise: how far the two capacitors are charged, 0 to 1
    float noise_t, slow_t;
    uint32_t shift;
    uint8_t slow_bit;
    voice_t voice[2][2];          // The tune chip: the notes take turns between two pairs of voices
    float note_t;                 // Seconds to the next note
    uint8_t tune, place, pair;
} sound_t;

typedef struct
{
    uint8_t video[2][0x1000]; // One page for each player: front characters at 000, back ones at 800, work memory behind
    uint8_t page, bank, scroll, sound_a, sound_b, blank;
    sound_t snd;
} state_t;

#define S    ((state_t *)arc.state)
#define MAIN (&arc.cpu[0])

static arc_gfx_t back, front;
static uint32_t pressed;
static void sound_init(void);

static void map_page(void)
{
    uint8_t *page = S->video[S->page];
    z80_map(MAIN, 0x4000, 0x4FFF, page, page);
}

static uint8_t rd(uint16_t a)
{
    if (a >= 0x7000 && a < 0x7400)
        return ~((pressed & ARC_COIN ? 0x01 : 0) | (pressed & ARC_START ? 0x02 : 0) | (pressed & ARC_START2 ? 0x04 : 0) |
                 (pressed & ARC_FIRE ? 0x10 : 0) | (pressed & ARC_RIGHT ? 0x20 : 0) | (pressed & ARC_LEFT ? 0x40 : 0) |
                 (pressed & ARC_FIRE2 ? 0x80 : 0)); // The shield
    if (a >= 0x7800 && a < 0x7C00)
        return (arc.dip[0] & 0x7F) | (S->blank ? 0 : 0x80);
    return 0;
}

static void wr(uint16_t a, uint8_t d)
{
    state_t *s = S;
    switch (a >> 10)
    {
    case 0x5000 >> 10:
        s->bank = d >> 1 & 1;
        if (s->page != (d & 1))
            s->page = d & 1, map_page();
        break;
    case 0x5800 >> 10: s->scroll = d; break;
    case 0x6000 >> 10: s->sound_a = d; break;
    case 0x6800 >> 10:
        s->sound_b = d;
        if (s->snd.tune != d >> 6)
            s->snd.tune = d >> 6, s->snd.place = 0;
        break;
    }
}

static int clamp255(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

static void colours(const uint8_t *prom)
{
    // On each gun 100 ohm up to 5 V and 270 ohm to ground; the first PROM pulls it down through 270 ohm and the second one
    // directly (1 ohm in MAME). White is then well under 5 V, so MAME stretches the brightness: the same sums here
    int level[4], low = 255000, high = 0;
    uint8_t rgb[256][3];
    for (int i = 0; i < 4; i++)
    {
        double pull = (i & 1 ? 0 : 1 / 270.0) + (i & 2 ? 0 : 1);
        level[i] = (int)((0.05 + 0.05 * pull) / (0.01 + 1 / 270.0 + pull) * 51 + 0.4);
    }
    for (int i = 0; i < 256; i++)
    {
        uint8_t a = prom[i & 0x7F], b = prom[0x100 + (i & 0x7F)];
        for (int gun = 0; gun < 3; gun++)
        {
            static const uint8_t line[3] = {0, 2, 1}; // Red, green, blue
            rgb[i][gun] = level[(a >> line[gun] & 1) | (b >> line[gun] & 1) << 1];
        }
        int y = 299 * rgb[i][0] + 587 * rgb[i][1] + 114 * rgb[i][2];
        low = y < low ? y : low, high = y > high ? y : high;
    }
    for (int i = 0; i < 128; i++)
    {
        const uint8_t *c = rgb[(i & 0x60) | (i & 3) << 3 | (i >> 2 & 7)];
        int y = 299 * c[0] + 587 * c[1] + 114 * c[2];
        int u = (c[2] - y / 1000) * 492 / 1000, v = (c[0] - y / 1000) * 877 / 1000;
        int to = high > low ? (y - low) * 256 / (high - low) : y / 1000;
        arc.palette[i] = clamp255(to + 1140 * v / 1000) << 16 | clamp255(to - 395 * u / 1000 - 581 * v / 1000) << 8 |
                         clamp255(to + 2032 * u / 1000);
    }
    arc.palette_dirty = true;
}

static bool init(void)
{
    static const arc_gfx_layout_t layout = {8, 8, 2, 256, {256 * 64, 0}, {7, 6, 5, 4, 3, 2, 1, 0}, {0, 8, 16, 24, 32, 40, 48, 56}, 64};
    if (!arc_decode_gfx(&back, arc.rom[R_BACK], &layout) || !arc_decode_gfx(&front, arc.rom[R_FRONT], &layout))
        return false;
    colours(arc.rom[R_PROMS]);
    sound_init();
    MAIN->read = rd, MAIN->write = wr;
    z80_map(MAIN, 0x0000, 0x3FFF, arc.rom[R_CPU], NULL);
    map_page();
    return true;
}

static void reset(void)
{
    S->snd.c24 = 1; // The noise is off
    S->snd.note[0].left = S->snd.note[1].left = 16;
    map_page();
}

static void frame(uint32_t buttons)
{
    pressed = buttons;
    S->blank = 1; // The frame starts as the beam leaves the picture
    z80_run(MAIN, (LINES - SHOWN) * LINE_CYCLES);
    S->blank = 0;
    z80_run(MAIN, SHOWN * LINE_CYCLES);
}

static void render(uint8_t *fb, int pitch)
{
    static const arc_clip_t full = {0, 0, 255, SHOWN - 1};
    const state_t *s = S;
    const uint8_t *cells = s->video[s->page];
    uint8_t pens[16][4];
    for (int i = 0; i < 64; i++)
        pens[i >> 2][i & 3] = s->bank << 6 | i;
    for (int i = 0; i < 26 * 32; i++)
    {
        uint8_t code = cells[0x800 + i];
        int x = ((i & 31) * 8 - s->scroll) & 0xFF, y = i >> 5 << 3;
        arc_draw(fb, pitch, &full, &back, code, pens[code >> 5], false, false, x, y);
        if (x > 248)
            arc_draw(fb, pitch, &full, &back, code, pens[code >> 5], false, false, x - 256, y);
    }
    for (int i = 0; i < 26 * 32; i++)
    {
        uint8_t code = cells[i];
        arc_draw_mask(fb, pitch, &full, &front, code, pens[8 | code >> 5], -1, false, false, (i & 31) * 8, i >> 5 << 3);
    }
}

// ---- Sound ----
// The stages follow MAME's phoenix_a.cpp (its discrete circuit list, its noise) and tms36xx.cpp, with their part values.

#define CHARGE(rc) (1 - exp(-dt / (rc)))
static struct
{
    float dt, siren[2], filter, wobble, hp1, hp2, hp_out, c24[2], c25[2], ic51[2], ic44[4][2];
    float note[40], decay[2];
} k;

static void sound_init(void)
{
    double dt = 1.0 / arc.sample_rate;
    k.dt = dt;
    k.siren[0] = CHARGE(100e3 * 33e3 / 133e3 * 6.8e-6);
    double r = 470 * 33e3 / 33470;
    k.siren[1] = CHARGE(100e3 * r / (100e3 + r) * 6.8e-6);
    k.filter = CHARGE(100e3 / 11 * 0.047e-6);
    k.wobble = CHARGE(1 / (1 / 5100.0 + 1 / 7600.0) * 100e-6);
    k.hp1 = CHARGE(57e3 * 10e3 / 67e3 * 10e-6);
    k.hp2 = CHARGE(30e3 * 10e3 / 40e3 * 10e-6);
    k.hp_out = CHARGE(100e3 * 10e-6);
    k.c24[0] = CHARGE(1330 * 6.8e-6), k.c24[1] = CHARGE(20e3 * 6.8e-6);
    k.c25[0] = CHARGE(47e3 * 6.8e-6), k.c25[1] = CHARGE(1330 * 6.8e-6);
    k.ic51[1] = dt / (M_LN2 * 1020e3 * 1e-6), k.ic51[0] = dt / (M_LN2 * 510e3 * 1e-6);
    for (int i = 0; i < 4; i++)
    {
        double c = 0.01e-6 + (i & 1 ? 0.47e-6 : 0) + (i & 2 ? 1e-6 : 0);
        k.ic44[i][1] = dt / (M_LN2 * 147e3 * c), k.ic44[i][0] = dt / (M_LN2 * 100e3 * c);
    }
    for (int i = 1; i < 40; i++)
        k.note[i] = 372 * dt * pow(2, i / 12.0);
    k.decay[0] = dt / 0.50, k.decay[1] = dt / 1.05;
}

// Runs for one sample and gives back the part of it that the output was high for
static inline float timer_step(timer_t *t, const float step[2])
{
    float left = 1, sum = 0;
    for (;;)
    {
        float rest = (1 - t->phase) / step[t->high];
        if (left < rest)
        {
            t->phase += left * step[t->high];
            return t->high ? sum + left : sum;
        }
        if (t->high)
            sum += rest;
        left -= rest, t->high ^= 1, t->phase = 0;
    }
}

static inline float note_step(note_t *n, float clocks, int data)
{
    if (data == 15) // The counter's carry stops its own clock
        return n->out;
    float level = n->out;
    n->left -= clocks;
    while (n->left <= 0)
    {
        n->out ^= 1;
        level += (n->out ? -n->left : n->left) / clocks;
        n->left += 16 - data;
    }
    return level;
}

// Clocks in a sample from a 555 on 5 V with 1 nF and two equal resistors, its limits set by the voltage on pin 5
static float clock_rate(float volts, float ohms)
{
    return k.dt / (ohms * 1e-9f * (2 * logf((5 - volts / 2) / (5 - volts)) + (float)M_LN2));
}

// The tune chip (MM6221AA): semitones above its lowest A, for the melody and the bass; 0 lets the last one ring on.
// Tune 1 is never heard in the game and nobody has written down what it sounds like: MAME's stand-in
static const uint8_t tunes[3][2][96] = {
    {{27, 34, 27, 34, 27, 34, 27, 34, 27, 34, 27, 34, 27, 34, 27, 34, 27, 34, 27, 34, 27, 34, 27, 34, 27, 34, 27, 34, 27, 34, 27, 34},
     {[0] = 15, [8] = 39, [16] = 15, [24] = 39}},
    {{29, 28, 29, 28, 29, 24, 27, 25, 22, 5, 10, 13, 17, 22, 24, 5, 12, 17, 21, 24, 25, 5, 10, 13,
      29, 28, 29, 28, 29, 24, 27, 25, 22, 5, 10, 13, 17, 22, 24, 5, 12, 17, 25, 24, 0, 5, 10, 0},
     {[44] = 22}},
    {{24, 0, 24, 0, 24, 0, 24, 0, 22, 0, 20, 0, 20, 0, 19, 0, 17, 0, 17, 0, 20, 0, 24, 0, 29, 0, 0, 0, 0, 0, 29, 0,
      27, 0, 25, 0, 25, 0, 24, 0, 22, 0, 22, 0, 24, 0, 25, 0, 24, 0, 25, 0, 24, 0, 28, 0, 25, 0, 24, 0, 24, 0, 22, 0,
      20, 0, 20, 0, 19, 0, 17, 0, 19, 0, 19, 0, 19, 0, 19, 0, 20, 0, 19, 0, 17, 0, 20, 0, 24, 0, 29, 0, 0, 0, 0, 0},
     {5, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 8, 0, 8, 0, 8, 0, 12, 0, 0, 0, 0, 0, 5, 0, 5, 8, 12, 17, 5, 0,
      0, 0, 0, 0, 13, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 8, 0, 0, 0,
      0, 0, 5, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 13, 0, 0, 0, 8, 0, 5, 0, 12, 0, 8, 0, 5, 0, 0, 0, 0, 0}},
};

static inline float tune_step(sound_t *s)
{
    float sum = 0;
    s->note_t -= k.dt;
    if (s->note_t <= 0)
    {
        s->note_t += 0.21f;
        if (s->place < 96)
        {
            s->pair ^= 1;
            for (int i = 0; i < 2; i++)
                if (tunes[s->tune - 1][i][s->place])
                    s->voice[s->pair][i].step = k.note[tunes[s->tune - 1][i][s->place]], s->voice[s->pair][i].level = 1;
            s->place++;
        }
    }
    for (int i = 0; i < 4; i++)
    {
        voice_t *v = &s->voice[i >> 1][i & 1];
        if (v->level <= 0)
            continue;
        float level = v->out ? 0.5f : -0.5f;
        v->phase += v->step;
        if (v->phase >= 1)
            v->phase -= 1, v->out ^= 1, level += (v->out ? v->phase : -v->phase) / v->step;
        sum += level * v->level;
        v->level -= k.decay[i & 1];
    }
    return sum;
}

static void audio(int16_t *out, int count)
{
    sound_t *s = &S->snd;
    int a = S->sound_a, b = S->sound_b;
    const float *ic44 = k.ic44[a >> 4 & 3];
    // Pins 5 of the two 555s: the first follows C7, the second C22 and whether IC44 is high
    float rate1 = 0, rate2 = 0, rate2_high = 0;
    const float g2 = 1 / (1 / 10e3f + 1 / 5.1e3f + 1 / 5e3f + 1 / 10e3f);
    const float g1 = 1 / (1 / 10e3f + 1 / 10.2e3f + 1 / 5e3f + 1 / 10e3f);
    const float g_mix = 1 / (1 / 57e3f + 1 / 30e3f + 2 / 20e3f + 1 / 10e3f);
    const float siren_to = b & 0x10 ? 0.5533f : 3.3534f, siren_k = k.siren[b >> 4 & 1];
    const float to24 = a & 0x40 ? 0 : 1, k24 = k.c24[a >> 6 & 1], to25 = a & 0x80 ? 1 : 0, k25 = k.c25[a >> 7];
    for (int n = 0; n < count; n++)
    {
        s->siren += (siren_to - s->siren) * siren_k;
        if ((n & 7) == 0)
        {
            rate1 = clock_rate(s->siren < 0.25f ? 0.25f : s->siren, 47e3f);
            rate2 = clock_rate((s->wobble / 5.1e3f + 1e-3f) * g2, 20e3f);
            rate2_high = clock_rate((s->wobble / 5.1e3f + 1.4e-3f) * g2, 20e3f) - rate2;
        }
        // Effect 1: shield, birds blowing up, the sirens, the big ship
        float v1 = 3.4f * note_step(&s->note[0], rate1, b & 15);
        s->filter += (v1 / 1.1f - s->filter) * k.filter;
        if (b & 0x20)
            v1 = s->filter;
        // Effect 2: birds flying and being hit
        float high = timer_step(&s->ic44, ic44), slow = 4 * timer_step(&s->ic51, k.ic51);
        float joint = (high * 0.4e-3f + slow / 10.2e3f + 1e-3f) * g1;
        s->wobble += ((slow + joint) / 2 - s->wobble) * k.wobble;
        float v2 = (a & 0x20 ? 1.7f : 3.4f) * note_step(&s->note[1], rate2 + rate2_high * high, a & 15);
        // The mixer and its capacitors
        s->hp1 += (v1 - s->hp1) * k.hp1;
        s->hp2 += (v2 - s->hp2) * k.hp2;
        float v = ((v1 - s->hp1) / 57e3f + (v2 - s->hp2) / 30e3f) * g_mix;
        s->hp_out += (v - s->hp_out) * k.hp_out;
        float sum = (v - s->hp_out) * 40000 * 0.6f;

        // Noise: two capacitors set both the level and the speed of the shift register
        s->c24 += (to24 - s->c24) * k24;
        s->c25 += (to25 - s->c25) * k25;
        float level24 = 1 - s->c24, level25 = s->c25;
        s->noise_t += (588 + 6325 * 0.5f * (level24 + level25)) * k.dt;
        if (s->noise_t >= 1)
        {
            s->noise_t -= 1;
            s->shift = s->shift << 1 | (~(s->shift >> 16 ^ s->shift >> 17) & 1);
        }
        s->slow_t += 400 * k.dt;
        if (s->slow_t >= 1)
            s->slow_t -= 1, s->slow_bit = s->shift & 1;
        sum += ((s->shift & 1 ? -level24 : level24) + (s->slow_bit ? -level25 : level25)) * (32767 * 0.4f / 4);

        if (s->tune)
            sum += tune_step(s) * (32767 * 0.5f / 4);
        out[n] = sum > 32767 ? 32767 : sum < -32768 ? -32768 : (int16_t)sum;
    }
}

static const arc_dip_t dips[] = {
    {"Lives", "3|4|5|6", 0, 0x03, {0x00, 0x01, 0x02, 0x03}},
    {"Bonus lives", "3000, 30000|4000, 40000|5000, 50000|6000, 60000", 0, 0x0C, {0x00, 0x04, 0x08, 0x0C}},
    {"Coins", "1 coin 1 game|2 coins 1 game", 0, 0x10, {0x00, 0x10}},
    {0},
};

static const arc_board_t board = {
    .width = 256, .height = SHOWN, .rotate = 90, .fps = 61.035156f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio, .restored = map_page,
    .dips = dips, .dip_default = {0x60},
};

static const arc_rom_t phoenix_roms[] = {
    {"ic45", 0x9f68086b, R_CPU, 0x0000, 0x0800},        {"ic46", 0x273a4a82, R_CPU, 0x0800, 0x0800},
    {"ic47", 0x3d4284b9, R_CPU, 0x1000, 0x0800},        {"ic48", 0xcb5d9915, R_CPU, 0x1800, 0x0800},
    {"h5-ic49.5a", 0xa105e4e7, R_CPU, 0x2000, 0x0800},  {"h6-ic50.6a", 0xac5e9ec1, R_CPU, 0x2800, 0x0800},
    {"h7-ic51.7a", 0x2eab35b4, R_CPU, 0x3000, 0x0800},  {"h8-ic52.8a", 0xaff8e9c5, R_CPU, 0x3800, 0x0800},
    {"ic23.3d", 0x3c7e623f, R_BACK, 0x0000, 0x0800},    {"ic24.4d", 0x59916d3b, R_BACK, 0x0800, 0x0800},
    {"b1-ic39.3b", 0x53413e8f, R_FRONT, 0x0000, 0x0800}, {"b2-ic40.4b", 0x0be2ba91, R_FRONT, 0x0800, 0x0800},
    {"mmi6301.ic40", 0x79350b25, R_PROMS, 0x0000, 0x0100}, {"mmi6301.ic41", 0xe176b768, R_PROMS, 0x0100, 0x0100},
    {0}};

const arc_game_t arc_phoenix = {"phoenix", NULL, "Phoenix", &board, 0, phoenix_roms,
                                {[R_CPU] = 0x4000, [R_BACK] = 0x1000, [R_FRONT] = 0x1000, [R_PROMS] = 0x200}};
