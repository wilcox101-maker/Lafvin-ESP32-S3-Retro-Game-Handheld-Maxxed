// Midway 8080 black and white board, as built for Space Invaders (PCB 739): an Intel 8080, 7 KB of picture
// memory that is the screen, a shift register chip, and a sound board of op-amps, 555s and one SN76477.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/midw8080/mw8080bw.cpp, mw8080bw_v.cpp, mw8080bw_a.cpp and src/devices/machine/mb14241.cpp
// (BSD-3-Clause, Nicola Salmoria, Tormod Tjaberg, Mirko Buffoni, Michael Strutts, Zsolt Vasvari, Derrick Renaud).
//
// The 8080 program runs on the Z80 core. The two differ where the Z80 changed things: parity after arithmetic,
// decimal adjust after a subtraction, and the opcodes the Z80 gave new meanings. Space Invaders uses none of them
// (see docs/lafvin/arcade.md, Known gaps), and its memory matches MAME's 8080 after a played game.
#include <math.h>
#include <string.h>
#include "arcade.h"

enum { R_CPU };

#define LINE_CYCLES 128 // 1.9968 MHz, 320 pixels a line at 4.992 MHz
#define LINES       262 // 224 of them, and 260 pixels, are on the screen

// The sound board, part by part as MAME's discrete sound system and its SN76477 model work them out
// (src/devices/sound/disc_wav.hxx, disc_mth.hxx, disc_flt.hxx, disc_dev.hxx, sn76477.cpp; BSD-3-Clause, K.Wilkins,
// Derrick Renaud, Zsolt Vasvari). Voltages in volts, one step for each output sample.
typedef struct
{
    float cap;
    uint8_t ff;
} osc_t; // Op-amp oscillator: a capacitor ramping between two thresholds

typedef struct
{
    float cap1, cap2, out;
} shot_t; // Op-amp one-shot

typedef struct
{
    float cap;
    uint8_t ff;
} timer_t; // 555 running free

typedef struct
{
    float slf, vco; // SN76477: the saucer
    uint8_t slf_ff, vco_ff;
    uint32_t lfsr; // Noise shift register, clocked at 7515 Hz
    float noise_t;
    float sh_amp; // Saucer hit
    osc_t sh_lfo, sh_vco;
    timer_t th; // The fleet's four notes
    float th_f1, th_f2;
    timer_t bo; // Extra base
    float bo_t;
    uint8_t bo_sq;
    shot_t ih_shot; // Invader hit
    float ih_amp;
    osc_t ih_lfo, ih_vco;
    shot_t ex_shot; // The player's base blowing up
    float ex_cap, ex_f1, ex_f2;
    shot_t mi_shot; // The player's shot
    float mi_amp, mi_hp, mi_cap;
    osc_t mi_vco;
    float mix_hp, amp_hp;
} sound_t;

typedef struct
{
    uint8_t ram[0x2000];
    uint16_t shift;
    uint8_t shift_count, p1, p2;
    sound_t snd;
} state_t;

#define S    ((state_t *)arc.state)
#define MAIN (&arc.cpu[0])

static uint32_t pressed;
static void sound_init(void);
static void sound_reset(sound_t *s);

static uint8_t in(uint16_t port)
{
    uint8_t stick = 0;
    if (pressed & ARC_FIRE) stick |= 0x10;
    if (pressed & ARC_LEFT) stick |= 0x20;
    if (pressed & ARC_RIGHT) stick |= 0x40;
    switch (port & 3)
    {
    case 0: return 0x08 | stick;
    case 1: return 0x08 | stick | (pressed & ARC_COIN ? 0 : 0x01) | (pressed & ARC_START2 ? 0x02 : 0) | (pressed & ARC_START ? 0x04 : 0);
    case 2: return (arc.dip[0] & 0x8B) | stick;
    default: return S->shift >> S->shift_count; // Fujitsu MB14241: 15 bits, read through a window of 8
    }
}

static void out(uint16_t port, uint8_t d)
{
    state_t *s = S;
    switch (port & 7)
    {
    case 2: s->shift_count = ~d & 7; break;
    case 4: s->shift = (s->shift >> 8) | (uint16_t)d << 7; break;
    case 3: s->p1 = d; break;
    case 5: s->p2 = d; break;
    }
}

static bool init(void)
{
    arc.palette[0] = 0x000000, arc.palette[1] = 0xFFFFFF, arc.palette[2] = 0x20FF20, arc.palette[3] = 0xFF2020;
    arc.palette_dirty = true;
    MAIN->in = in, MAIN->out = out;
    sound_init();
    for (int half = 0; half < 0x10000; half += 0x8000) // A15 is not decoded
    {
        z80_map(MAIN, half, half + 0x1FFF, arc.rom[R_CPU], NULL);
        z80_map(MAIN, half + 0x2000, half + 0x3FFF, S->ram, S->ram);
        z80_map(MAIN, half + 0x6000, half + 0x7FFF, S->ram, S->ram);
    }
    return true;
}

static void reset(void) { sound_reset(&S->snd); }

// The line counter asks for an interrupt twice a picture, and only if the 8080 has interrupts enabled at that
// moment: RST 08 at line 96 and RST 10 as the beam leaves the picture
static void interrupt(uint8_t vector)
{
    if (MAIN->r.iff1)
        MAIN->r.irq_vector = vector, z80_irq_hold(MAIN);
    else
        z80_irq(MAIN, false);
}

static void ARC_HOT frame(uint32_t buttons)
{
    pressed = buttons;
    z80_run(MAIN, (LINES - 224 + 96) * LINE_CYCLES); // The frame starts as the beam leaves the picture
    interrupt(0xCF);
    z80_run(MAIN, 128 * LINE_CYCLES);
    interrupt(0xD7);
}

// Each line is 32 bytes, lowest bit first; the shift register that sends them out is loaded four pixels late, so
// the picture sits four pixels to the right and is 260 wide. The colours are strips of film stuck on the monitor:
// MAME's invaders.lay gives the cabinet's (red for the saucer's row, green for the player's end of the screen).
static void ARC_HOT render(uint8_t *fb, int pitch)
{
    const uint8_t *ram = S->ram + 0x400;
    bool film = !(arc.dip[1] & 1);
    for (int y = 0; y < 224; y++, ram += 32)
    {
        uint8_t *line = fb + y * pitch;
        memset(line, 0, 4);
        for (int x = 0; x < 256; x++)
        {
            int at = x + 4, pen = ram[x >> 3] >> (x & 7) & 1;
            if (pen && film)
            {
                if (at >= 198 && at < 228)
                    pen = 3;
                else if ((at >= 20 && at < 76) || (at < 20 && y >= 16 && y < 134))
                    pen = 2;
            }
            line[at] = pen;
        }
    }
}

#define VBE  0.5f  // What a Norton op-amp's inputs sit at
#define VMAX 11.5f // As high as its output goes on 12 V
#define K(r) ((r) * 1e3f)
#define M(r) ((r) * 1e6f)
#define U(c) ((c) * 1e-6f)
#define P(c) ((c) * 1e-12f)

static struct
{
    float dt;
    float slf_up, slf_down, vco_step;
    float shot_e2, ih_e1c, ih_e1d, ex_e1c, ex_e1d, mi_e1c, mi_e1d;
    float th_charge[16], th_discharge, th_e_charge[16], th_e_discharge, th_bleed, th_f1, th_f2;
    float bo_charge, bo_discharge, bo_e_charge, bo_e_discharge;
    float ex_charge, ex_decay, ex_f1, ex_f2, mi_charge, mi_decay, mi_noise, mi_hp, amp_hp;
} k;

static float rc(float seconds) { return 1.0f - expf(-k.dt / seconds); }

static void sound_init(void)
{
    static const float thump[4] = {K(40), K(68), K(82), K(100)}; // R126 + R127, R128, R129, R130
    k.dt = 1.0f / arc.sample_rate;
    k.slf_up = 2.04f / (0.5885f * K(120) * U(1) + 0.001300f) * k.dt;
    k.slf_down = 2.04f / (0.5413f * K(120) * U(1) + 0.001343f) * k.dt;
    k.vco_step = 0.64f * 2 * 2.39f / (K(8.2) * U(0.1)) * k.dt;
    k.shot_e2 = rc(K(100) * P(470));
    k.ih_e1c = rc(K(500) * U(0.1)), k.ih_e1d = rc(M(1) * U(0.1));
    k.ex_e1c = rc(K(500) * U(2.2)), k.ex_e1d = rc(M(1) * U(2.2));
    k.mi_e1c = rc(K(500) * U(1)), k.mi_e1d = rc(M(1) * U(1));
    for (int i = 0; i < 16; i++)
    {
        float g = 0;
        for (int b = 0; b < 4; b++)
            if (i >> b & 1)
                g += 1.0f / thump[b];
        k.th_charge[i] = g ? (1.0f / g + K(75)) * U(0.1) : 0; // The time constant; 0: no resistor, no oscillation
        k.th_e_charge[i] = g ? rc(k.th_charge[i]) : 0;
    }
    k.th_discharge = K(75) * U(0.1), k.th_e_discharge = rc(k.th_discharge), k.th_bleed = rc(M(10) * U(0.1));
    k.th_f1 = rc(100 * U(4.7)), k.th_f2 = rc(200 * U(10));
    k.bo_charge = K(147) * U(1), k.bo_discharge = K(47) * U(1);
    k.bo_e_charge = rc(k.bo_charge), k.bo_e_discharge = rc(k.bo_discharge);
    k.ex_charge = rc(1.0f / (1.0f / K(10) + 1.0f / K(680)) * U(1)), k.ex_decay = rc(K(680) * U(1));
    k.ex_f1 = rc(K(5.6) * U(0.1)), k.ex_f2 = rc(K(12.4) * U(0.1));
    k.mi_charge = rc(1.0f / (1.0f / K(1) + 1.0f / K(560)) * U(0.1)), k.mi_decay = rc(K(560) * U(0.1));
    k.mi_noise = rc(K(1330) * U(0.1)), k.mi_hp = rc(K(150) * U(0.001)), k.amp_hp = rc(K(100) * U(0.1));
}

static void sound_reset(sound_t *s)
{
    memset(s, 0, sizeof(*s));
    s->slf = s->vco = 0.33f;
    s->lfsr = 0x1FFFF;
    s->sh_lfo.ff = s->ih_lfo.ff = s->mi_vco.ff = 1; // The ones whose capacitor charges while the output is high
    s->th.ff = s->bo.ff = 1;
    s->bo_t = 1.0f / 960;
}

// The capacitor gains `up` amps to the high threshold and loses `down` amps to the low one; a step that crosses a
// threshold goes on in the other direction for the rest of its time. Returns the output as a square wave.
static inline float osc_step(osc_t *o, float up, float down, float low, float high, float c, bool up_when_high)
{
    float dt = k.dt, v = o->cap;
    bool ff = o->ff;
    int toggles = 0;
    while (dt > 0 && up > 0 && down > 0)
    {
        if (ff == up_when_high)
        {
            v += up * dt / c, dt = 0;
            if (v > high)
                dt = c * (v - high) / up, v = high, ff = !up_when_high, toggles++;
        }
        else
        {
            v -= down * dt / c, dt = 0;
            if (v < low)
                dt = c * (low - v) / down, v = low, ff = up_when_high, toggles++;
        }
    }
    float out = toggles >= 2 ? (o->ff ? 0 : VMAX) : ff * VMAX;
    o->cap = v < 0 ? 0 : v > VMAX ? VMAX : v, o->ff = ff;
    return out;
}

// One-shot: R 4.7M, 100k, 1M, 1M, 2.2M and 470 pF on all three; the capacitor that times it differs
static inline float shot_step(shot_t *s, float trigger, float charge, float discharge)
{
    float i_pos = (trigger - s->cap2) / K(100) + s->out / M(2.2);
    s->cap2 += (trigger - s->cap2) * k.shot_e2;
    float i_neg = (s->cap1 - VBE) / M(1);
    i_neg = (i_neg < 0 ? 0 : i_neg) + VMAX / M(4.7);
    s->out = i_pos > i_neg ? VMAX : 0;
    if (s->cap1 > s->out)
    {
        if (s->cap1 > s->out + 0.6f)
            s->cap1 = s->out + 0.6f; // Straight out through the diode
        else
            s->cap1 += (s->out - s->cap1) * discharge;
    }
    else
        s->cap1 += ((s->out - VBE) * 0.5f + VBE - s->cap1) * charge;
    return s->out;
}

// 555 on 5 V, charging to `supply` through r1 + r2 (time constant `charge`) and emptying through r2.
// Returns the part of this sample that the output was high for.
static inline float timer_step(timer_t *t, float charge, float discharge, float e_charge, float e_discharge, float supply, float bleed)
{
    const float threshold = 5.0f * 2 / 3, trigger = 5.0f / 3;
    float dt = k.dt, v = t->cap, x = 0;
    bool ff = t->ff;
    do
    {
        if (ff)
        {
            if (charge == 0) // No charging resistor: the capacitor only leaks
            {
                v -= v * bleed, dt = 0;
                break;
            }
            float before = v;
            v += (supply - v) * (dt == k.dt ? e_charge : 1.0f - expf(-dt / charge)), dt = 0;
            if (v >= threshold)
                dt = charge * logf(1.0f / (1.0f - (v - threshold) / (supply - before))), x = dt, v = threshold, ff = false;
        }
        else
        {
            float before = v;
            v -= v * (dt == k.dt ? e_discharge : 1.0f - expf(-dt / discharge)), dt = 0;
            if (v <= trigger)
            {
                if (v < trigger)
                    dt = discharge * logf(1.0f / (1.0f - (trigger - v) / before));
                x = dt, v = trigger, ff = true;
            }
        }
    } while (dt > 0);
    t->cap = v, t->ff = ff;
    x /= k.dt;
    if (x == 0)
        x = 1.0f;
    return ff ? x : 1.0f - x;
}

static inline float clamp(float v, float low, float high) { return v < low ? low : v > high ? high : v; }
static inline float positive(float v) { return v < 0 ? 0 : v; }

static void audio(int16_t *out, int count)
{
    sound_t *s = &S->snd;
    uint8_t p1 = S->p1, p2 = S->p2;
    float sample_c = arc.sample_rate * 1.0f;
    for (int n = 0; n < count; n++)
    {
        // The saucer: an SN76477 whose slow triangle (5.3 Hz) sweeps its tone
        s->slf = s->slf_ff ? s->slf - k.slf_down : s->slf + k.slf_up;
        s->slf = clamp(s->slf, 0.33f, 2.37f);
        if (s->slf >= 2.37f)
            s->slf_ff = 1;
        else if (s->slf <= 0.33f)
            s->slf_ff = 0;
        float top = s->slf + 0.35f;
        s->vco = s->vco_ff ? positive(s->vco - k.vco_step - 0.33f) + 0.33f : (s->vco + k.vco_step > top ? top : s->vco + k.vco_step);
        if (s->vco >= top)
            s->vco_ff = 1;
        else if (s->vco <= 0.33f)
            s->vco_ff = 0;
        float chip = (p1 & 1) ? (s->vco_ff ? 0.3837f : -0.3262f) : 0;

        // Noise for the explosion and the shot
        float cycles = (s->noise_t + k.dt) * 7515.0f;
        int clocks = (int)cycles;
        s->noise_t = (cycles - clocks) / 7515.0f;
        while (clocks-- > 0)
        {
            s->lfsr = (s->lfsr << 1 | (s->lfsr >> 17 & 1)) & 0x1FFFF;
            s->lfsr |= ((s->lfsr >> 4 ^ s->lfsr >> 16) & 1) << 17;
        }
        float noise = (s->lfsr >> 12 & 1) ? 12.0f : 0;

        // Saucer hit: a tone that wobbles at 10 Hz or so, its level following the port bit slowly up and down
        s->sh_amp = clamp(s->sh_amp + (((p2 & 0x10) ? 11.5f / K(100) : 0) - VMAX / M(1)) / (sample_c * U(1)), 0, VMAX);
        osc_step(&s->sh_lfo, 11.0f / K(470) - VMAX / M(1), VMAX / M(1), (VMAX / M(1) - VBE / K(120)) * K(100) + VBE,
                 (VMAX / M(1) + 11.0f / K(120)) * K(100) + VBE, U(0.1), true);
        float mod = s->sh_lfo.cap - VBE;
        float tone = osc_step(&s->sh_vco, mod / K(470) - mod / M(1), mod / M(1), (VMAX / M(1) - 11.0f / M(1)) * K(680) + VBE,
                              (VMAX / M(1) + VBE / M(1)) * K(680) + VBE, P(470), false);
        float saucer_hit = clamp((positive((s->sh_amp - VBE) / K(680)) - positive((tone - VBE) / K(680)) - VMAX / M(2.7)) * K(680), 0, VMAX);

        // The fleet: a 555 whose pitch the four port bits set, through two low-pass filters
        float fleet = 3.4f * timer_step(&s->th, k.th_charge[p2 & 15], k.th_discharge, k.th_e_charge[p2 & 15], k.th_e_discharge, 4.4f, k.th_bleed);
        s->th_f1 += (fleet - s->th_f1) * k.th_f1;
        s->th_f2 += (s->th_f1 - s->th_f2) * k.th_f2;

        // Extra base: 480 Hz, switched on and off by a slow 555
        float bonus = 0;
        s->bo_t -= k.dt;
        while (s->bo_t <= 0)
            s->bo_sq ^= 1, s->bo_t += 1.0f / 960;
        if (p1 & 0x10)
        {
            timer_step(&s->bo, k.bo_charge, k.bo_discharge, k.bo_e_charge, k.bo_e_discharge, 5.0f, 0);
            if (s->bo.ff && s->bo_sq)
                bonus = 3.4f;
        }
        else
            s->bo.ff = 1, s->bo.cap = 0;

        // Invader hit: a one-shot opens a chirp
        float shot = shot_step(&s->ih_shot, (p1 & 0x08) ? 5.0f : 0, k.ih_e1c, k.ih_e1d);
        s->ih_amp = clamp(s->ih_amp + (positive((shot - VBE) / K(10)) - VMAX / M(1)) / (sample_c * U(0.47)), 0, VMAX);
        osc_step(&s->ih_lfo, 11.0f / K(10) - VMAX / M(1), VMAX / M(1), (VMAX / M(1) - VBE / K(120)) * K(100) + VBE,
                 (VMAX / M(1) + 11.0f / K(120)) * K(100) + VBE, U(0.1), true);
        mod = s->ih_lfo.cap - VBE;
        osc_step(&s->ih_vco, mod / K(470) - mod / M(1), mod / M(1), (VMAX / M(1) - 11.0f / M(1)) * K(680) + VBE,
                 (VMAX / M(1) + VBE / M(1)) * K(680) + VBE, P(330), false);
        float invader_hit = clamp((positive((s->ih_amp - VBE) / K(680)) - positive((s->ih_vco.cap - VBE) / K(470)) - VMAX / M(2.7)) * K(680), 0, VMAX);

        // Explosion: a one-shot lets noise through an amplifier whose gain then dies away
        shot = shot_step(&s->ex_shot, (p1 & 0x04) ? 5.0f : 0, k.ex_e1c, k.ex_e1d);
        if (shot > 0)
            s->ex_cap += ((11.5f - 0.6f - VBE) * (K(680) / K(690)) + VBE - s->ex_cap) * k.ex_charge;
        else
            s->ex_cap += (VBE - s->ex_cap) * k.ex_decay;
        float boom = clamp(positive(positive((s->ex_cap - VBE) / K(680)) - VMAX / M(2.7) - positive((noise - VBE) / K(680))) * K(680), 0, VMAX);
        s->ex_f1 += (boom - s->ex_f1) * k.ex_f1;
        s->ex_f2 += (s->ex_f1 - s->ex_f2) * k.ex_f2;

        // The shot: a one-shot starts a tone that noise shakes and that falls as a capacitor charges
        shot = shot_step(&s->mi_shot, (p1 & 0x02) ? 5.0f : 0, k.mi_e1c, k.mi_e1d);
        s->mi_amp = clamp(s->mi_amp + (positive((shot - VBE) / K(10)) - VMAX / M(1.5)) / (sample_c * U(0.22)), 0, VMAX);
        float sweep = clamp(s->mi_amp - 0.5f, 0, 12.0f);
        float shake = noise - s->mi_hp;
        s->mi_hp += shake * k.mi_noise;
        shake *= K(330) / K(1330);
        float r1 = 1.0f / (1.0f / M(1) + 1.0f / K(330)) + M(1.5);
        float down = VMAX / M(3.3) + positive(shake - VBE) / r1 + (sweep - VBE) / M(4.7);
        tone = osc_step(&s->mi_vco, 11.0f / M(1) - down, down, (VMAX / M(1) - VBE / M(2.2)) * K(560) + VBE,
                        (VMAX / M(1) + 11.0f / M(2.2)) * K(560) + VBE, P(330), true);
        float missile = clamp((positive((sweep - VBE) / K(470)) - positive((tone - VBE) / K(560)) - VMAX / M(2.7)) * K(560), 0, VMAX);
        if (p1 & 0x02)
            s->mi_cap += ((5.0f - 0.6f - VBE) * (K(560) / K(561)) + VBE - s->mi_cap) * k.mi_charge;
        else
            s->mi_cap += (VBE - s->mi_cap) * k.mi_decay;
        missile = clamp(positive(positive((s->mi_cap - VBE) / K(560)) - VMAX / M(2.7) - positive((missile - VBE) / K(560))) * K(560), 0, VMAX);

        // The mixing amplifier and the capacitor to the power amplifier
        s->mix_hp += (missile - s->mix_hp) * k.mi_hp;
        float v = -(saucer_hit / K(200) + s->th_f2 / K(10.2) + bonus / K(150) + invader_hit / K(200) + s->ex_f2 / K(14.4) +
                    (missile - s->mix_hp) / K(150)) * K(100);
        s->amp_hp += (v - s->amp_hp) * k.amp_hp;
        v = clamp(((v - s->amp_hp) * 2500.0f + chip * 32767.0f) * 0.5f, -32767.0f, 32767.0f);
        out[n] = (p1 & 0x20) ? (int16_t)v : 0; // Port bit 5 mutes the amplifier
    }
}

static const arc_dip_t dips[] = {
    {"Lives", "3|4|5|6", 0, 0x03, {0x00, 0x01, 0x02, 0x03}},
    {"Bonus base", "1500|1000", 0, 0x08, {0x00, 0x08}},
    {"Coin text in the demo", "On|Off", 0, 0x80, {0x00, 0x80}},
    {"Colour film", "On|Off", 1, 0x01, {0x00, 0x01}},
    {0},
};

static const arc_board_t board = {
    .width = 260, .height = 224, .rotate = 270, .fps = 59.541985f, .state_size = sizeof(state_t),
    .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio,
    .dips = dips, .dip_default = {0x00, 0x00},
};

static const arc_rom_t invaders_roms[] = {
    {"9316b-0869_m739h.h1", 0x734f5ad8, R_CPU, 0x0000, 0x0800}, {"9316b-0856_m739g.g1", 0x6bfaca4a, R_CPU, 0x0800, 0x0800},
    {"9316b-0855_m739f.f1", 0x0ccead96, R_CPU, 0x1000, 0x0800}, {"9316b-0854_m739e.e1", 0x14e538b0, R_CPU, 0x1800, 0x0800},
    {0}};

const arc_game_t arc_invaders = {"invaders", NULL, "Space Invaders", &board, 0, invaders_roms, {[R_CPU] = 0x2000}};
