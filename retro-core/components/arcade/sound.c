// Sound chips shared by several boards.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <string.h>
#include "arcade.h"

// ---- Namco 3-voice wavetable (register map and clocks: MAME devices/sound/namco.cpp, BSD-3-Clause) ----

void wsg_write(wsg_t *s, uint8_t reg, uint8_t data) { s->regs[reg & 0x1F] = data & 0x0F; }

void IRAM_ATTR wsg_mix(wsg_t *s, const uint8_t *prom, int32_t *mix, int count, int rate)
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

// ---- AY-3-8910 (GI data sheet; volume steps of 3 dB per two levels) ----

static const uint16_t ay_volume[16] = {0,    85,   121,  171,  241,  341,  483,  683,
                                       965,  1365, 1931, 2730, 3861, 5461, 7723, 10922};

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

void IRAM_ATTR ay_mix(ay_t *s, int clock, int32_t *mix, int count, int rate)
{
    const uint8_t *r = s->regs;
    int period[3], np = r[6] ? r[6] : 1;
    for (int c = 0; c < 3; c++)
        period[c] = r[c * 2] | (r[c * 2 + 1] << 8), period[c] += !period[c];
    uint32_t ep = r[11] | (r[12] << 8);
    ep = ep ? ep * 2 : 1;
    uint32_t step = ((uint64_t)clock << 16) / 8 / rate; // Chip ticks (clock / 8) per output sample, 16.16
    for (int i = 0; i < count; i++)
    {
        int32_t sum = 0, n = 0;
        for (s->frac += step; s->frac >= 0x10000; s->frac -= 0x10000, n++)
        {
            if (++s->noise_cnt >= np * 2)
            {
                s->noise_cnt = 0;
                s->lfsr = (s->lfsr >> 1) | (((s->lfsr ^ (s->lfsr >> 3)) & 1) << 16);
                s->noise_out = s->lfsr & 1;
            }
            if (++s->env_cnt >= ep)
                s->env_cnt = 0, env_clock(s);
            for (int c = 0; c < 3; c++)
            {
                if (++s->tone_cnt[c] >= period[c])
                    s->tone_cnt[c] = 0, s->tone_out[c] ^= 1;
                if ((s->tone_out[c] | (r[7] >> c)) & (s->noise_out | (r[7] >> (c + 3))) & 1)
                    sum += ay_volume[(r[8 + c] & 16) ? s->env_vol : r[8 + c]];
            }
        }
        if (n)
            s->held = sum / n;
        mix[i] += s->held;
    }
}
