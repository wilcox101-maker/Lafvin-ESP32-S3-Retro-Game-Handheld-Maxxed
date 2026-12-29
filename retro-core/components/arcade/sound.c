// Sound chips shared by several boards.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <string.h>
#include "arcade.h"

// ---- Namco 3-voice wavetable (register map and clocks: MAME devices/sound/namco.cpp, BSD-3-Clause) ----

void wsg_write(wsg_t *s, uint8_t reg, uint8_t data) { s->regs[reg & 0x1F] = data & 0x0F; }

void ARC_HOT wsg_mix(wsg_t *s, const uint8_t *prom, int32_t *mix, int count, int rate)
{
    if (!s->enable)
        return;
    for (int ch = 0; ch < 3; ch++)
    {
        const uint8_t *r = s->regs + ch * 5;
        uint32_t freq = (r[0x11] << 4) | (r[0x12] << 8) | (r[0x13] << 12) | (r[0x14] << 16) | (ch ? 0 : s->regs[0x10]);
        int vol = r[0x15];
        if (!vol || !freq)
            continue;
        const uint8_t *wave = prom + (r[0x05] & 7) * 32;
        // The chip adds freq to a 20-bit phase at 96 kHz; the top five bits pick the sample.
        // Here the phase is 32 bits wide, and four points per output sample keep high notes clean.
        uint32_t step = ((uint64_t)freq << 12) * 96000 / rate / 4, pos = s->counter[ch];
        for (int i = 0; i < count; i++)
        {
            int v = 0;
            for (int k = 0; k < 4; k++, pos += step)
                v += wave[pos >> 27] & 0x0F;
            mix[i] += (v - 32) * vol * 21; // Full scale of all three voices: about 30000
        }
        s->counter[ch] = pos;
    }
}

// ---- AY-3-8910 ----
// Volume steps. The data sheet's 3 dB a step is not what the chip's output stage gives into a real load, so these
// follow MAME's ay8910.cpp, one row per way a board loads the pins (all scaled to the same top step):
//  - plain: MAME's default table, from measured pin voltages into 1k (its ay8910_param and build_single_table)
//  - 10k: its transistor model into 10k (ay8910_mosfet_param, build_mosfet_resistor_table), as 1942 is wired
//  - Konami: the Scramble and Frogger sound board; MAME runs the pins into a model of the board's filter network,
//    so this row is that model's output measured at each step (test tone, ARC_AY_VOLUME=1..15)
static const uint16_t ay_volume[3][16] = {
    {0, 148, 193, 252, 343, 476, 639, 1040, 1283, 2101, 2909, 3863, 5161, 6539, 8656, 10922},
    {0, 441, 607, 862, 1206, 1686, 2302, 3332, 3799, 5267, 6415, 7254, 8276, 9230, 10100, 10922},
    {0, 208, 295, 426, 612, 896, 1289, 2031, 2414, 3768, 5002, 6007, 7307, 8596, 9786, 10922},
};

void ay_reset(ay_t *s)
{
    memset(s, 0, sizeof(*s));
    s->lfsr = 1;
}

void ay_write(ay_t *s, uint8_t data)
{
    static const uint8_t mask[16] = {255, 15, 255, 15, 255, 15, 31, 255, 31, 31, 31, 255, 255, 15, 255, 255};
    int reg = s->latch & 15;
    s->regs[reg] = data & mask[reg];
    if (reg == 13)
    {
        s->env_attack = (data & 4) ? 15 : 0;
        s->env_step = 15;
        s->env_hold = 0;
        s->env_cnt = 0;
        s->env_vol = s->env_step ^ s->env_attack;
    }
}

static void env_clock(ay_t *s)
{
    if (s->env_hold)
        return;
    if (s->env_step-- == 0)
    {
        uint8_t shape = s->regs[13];
        bool hold = !(shape & 8) || (shape & 1), alternate = (shape & 8) ? (shape & 2) : (shape & 4);
        if (hold)
        {
            if (alternate)
                s->env_attack ^= 15;
            s->env_hold = 1;
            s->env_step = 0;
        }
        else
        {
            if (alternate)
                s->env_attack ^= 15;
            s->env_step = 15;
        }
    }
    s->env_vol = s->env_step ^ s->env_attack;
}

// The chip steps at clock / 8, several steps to an output sample, and a sample is the mean of its steps. Stepping
// one at a time was the largest single cost of the boards with two of these chips (Time Pilot: 4 in 10 processor
// instructions on the PC). Between two events (a tone flipping, the noise shifting, the envelope stepping) the output
// does not change, so the steps are taken a run at a time, and a counter that cannot be heard (a silent or switched
// off voice, unused noise or envelope) is moved on once at the end. The samples are the same numbers as before.
#define AY_LEVEL() \
    do \
    { \
        level = 0; \
        for (int c = 0; c < 3; c++) \
            if ((s->tone_out[c] | (r[7] >> c)) & (s->noise_out | (r[7] >> (c + 3))) & 1) \
                level += volume[(r[8 + c] & 16) ? s->env_vol : r[8 + c]]; \
    } while (0)

void ARC_HOT ay_mix_load(ay_t *s, int clock, int32_t *mix, int count, int rate, int load)
{
    const uint8_t *r = s->regs;
    const uint16_t *volume = ay_volume[load];
    uint32_t limit[5]; // Tone A, B, C, noise, envelope: the count at which each acts
    for (int c = 0; c < 3; c++)
        limit[c] = r[c * 2] | (r[c * 2 + 1] << 8), limit[c] += !limit[c];
    limit[3] = (r[6] ? r[6] : 1) * 2;
    limit[4] = r[11] | (r[12] << 8);
    limit[4] = limit[4] ? limit[4] * 2 : 1;
    uint32_t cnt[5] = {s->tone_cnt[0], s->tone_cnt[1], s->tone_cnt[2], s->noise_cnt, s->env_cnt};
    uint32_t first[5]; // Steps until each next acts; a count already at its limit acts on the next step
    bool heard[5] = {0}, fired[5] = {0};
    for (int k = 0; k < 5; k++)
        first[k] = cnt[k] + 1 >= limit[k] ? 1 : limit[k] - cnt[k];
    for (int c = 0; c < 3; c++)
    {
        if (!(r[8 + c] & 31))
            continue; // Volume 0 without the envelope: silent whatever it does
        heard[c] = !((r[7] >> c) & 1);
        heard[3] |= !((r[7] >> (c + 3)) & 1);
        heard[4] |= (r[8 + c] & 16) != 0;
    }
    int which[5], used = 0;
    uint32_t left_to[5];
    for (int k = 0; k < 5; k++)
        if (heard[k])
            which[used] = k, left_to[used++] = first[k];

    uint32_t step = ((uint64_t)clock << 16) / 8 / rate; // Chip steps per output sample, 16.16
    uint32_t frac = s->frac, total = 0;
    int32_t level, held = s->held;
    AY_LEVEL();
    for (int i = 0; i < count; i++)
    {
        frac += step;
        uint32_t n = frac >> 16, left = n;
        frac &= 0xFFFF;
        if (n)
        {
            int32_t sum = 0;
            for (;;)
            {
                uint32_t run = left + 1;
                for (int a = 0; a < used; a++)
                    if (left_to[a] < run)
                        run = left_to[a];
                if (run > left) // Nothing changes before the sample ends
                {
                    sum += level * (int32_t)left;
                    for (int a = 0; a < used; a++)
                        left_to[a] -= left;
                    break;
                }
                sum += level * (int32_t)(run - 1);
                for (int a = 0; a < used; a++)
                {
                    if ((left_to[a] -= run))
                        continue;
                    int k = which[a];
                    left_to[a] = limit[k], fired[k] = true;
                    if (k < 3)
                        s->tone_out[k] ^= 1;
                    else if (k == 3)
                    {
                        s->lfsr = (s->lfsr >> 1) | (((s->lfsr ^ (s->lfsr >> 3)) & 1) << 16);
                        s->noise_out = s->lfsr & 1;
                    }
                    else
                        env_clock(s);
                }
                AY_LEVEL();
                sum += level; // The step on which they acted
                if (!(left -= run))
                    break;
            }
            held = sum / (int32_t)n;
            total += n;
        }
        mix[i] += held;
    }

    for (int a = 0; a < used; a++)
        cnt[which[a]] = fired[which[a]] ? limit[which[a]] - left_to[a] : cnt[which[a]] + total;
    for (int k = 0; k < 5; k++)
    {
        if (heard[k])
            continue;
        if (total < first[k])
        {
            cnt[k] += total;
            continue;
        }
        uint32_t acts = 1 + (total - first[k]) / limit[k];
        cnt[k] = (total - first[k]) % limit[k];
        if (k < 3)
            s->tone_out[k] ^= acts & 1;
        else if (k == 3)
        {
            while (acts--)
                s->lfsr = (s->lfsr >> 1) | (((s->lfsr ^ (s->lfsr >> 3)) & 1) << 16);
            s->noise_out = s->lfsr & 1;
        }
        else
            while (acts-- && !s->env_hold)
                env_clock(s);
    }
    s->tone_cnt[0] = cnt[0], s->tone_cnt[1] = cnt[1], s->tone_cnt[2] = cnt[2];
    s->noise_cnt = cnt[3], s->env_cnt = cnt[4];
    s->frac = frac, s->held = held;
}

// ---- SN76496 ----
// As MAME's devices/sound/sn76496.cpp runs it: 17-bit noise register, taps on bits 2 and 3, clock / 16 per step,
// and all four voices at full level with the longest period after power-on.

void sn_reset(sn_t *s)
{
    memset(s, 0, sizeof(*s));
    s->period[0] = s->period[1] = s->period[2] = 0x400;
    s->rng = 0x10000;
}

void sn_write(sn_t *s, uint8_t data)
{
    int r = s->last;
    if (data & 0x80)
    {
        r = s->last = (data >> 4) & 7;
        s->reg[r] = (s->reg[r] & 0x3F0) | (data & 0x0F);
    }
    else if (r & 1 || r == 6)
        s->reg[r] = (s->reg[r] & 0x3F0) | (data & 0x0F);
    else
        s->reg[r] = (s->reg[r] & 0x00F) | ((data & 0x3F) << 4);
    if (r == 6)
        s->rng = 0x10000;
    else if (!(r & 1))
        s->period[r >> 1] = s->reg[r] ? s->reg[r] : 0x400;
    if (r == 6 || r == 4)
    {
        if ((s->reg[6] & 3) == 3)
            s->period[3] = s->period[2] << 1;
        else if (r == 6)
            s->period[3] = 1 << (5 + (s->reg[6] & 3));
    }
}

void ARC_HOT sn_mix(sn_t *s, int clock, int32_t *mix, int count, int rate)
{
    static const uint16_t level[16] = {8191, 6506, 5168, 4105, 3261, 2590, 2057, 1634,
                                       1298, 1031, 819,  650,  516,  410,  326,  0}; // 2 dB a step
    uint32_t step = ((uint64_t)clock << 16) / 16 / rate;
    for (int i = 0; i < count; i++)
    {
        int32_t sum = 0, n = 0;
        for (s->frac += step; s->frac >= 0x10000; s->frac -= 0x10000, n++)
        {
            for (int c = 0; c < 3; c++)
                if (--s->count[c] <= 0)
                    s->out[c] ^= 1, s->count[c] = s->period[c];
            if (--s->count[3] <= 0)
            {
                bool bit = ((s->rng & 4) != 0) != ((s->rng & 8) && (s->reg[6] & 4));
                s->rng = (s->rng >> 1) | (bit ? 0x10000 : 0);
                s->out[3] = s->rng & 1;
                s->count[3] = s->period[3];
            }
            for (int c = 0; c < 4; c++)
                if (s->out[c])
                    sum += level[s->reg[c * 2 + 1] & 15];
        }
        if (n)
            s->held = sum / n * 3 / 4;
        mix[i] += s->held;
    }
}
