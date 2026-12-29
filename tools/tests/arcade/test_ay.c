// The AY-3-8910 mixer against a plain one that steps the chip one tick at a time: random registers, clocks and
// block lengths must give the same samples and leave the chip in the same state.
// cc -O2 -fsanitize=address,undefined -I retro-core/components/arcade tools/tests/arcade/test_ay.c && ./a.out
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sound.c" // For its volume table

static void plain_env(ay_t *s)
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

static void plain_mix(ay_t *s, int clock, int32_t *mix, int count, int rate, const uint16_t *volume)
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
                s->env_cnt = 0, plain_env(s);
            for (int c = 0; c < 3; c++)
            {
                if (++s->tone_cnt[c] >= period[c])
                    s->tone_cnt[c] = 0, s->tone_out[c] ^= 1;
                if ((s->tone_out[c] | (r[7] >> c)) & (s->noise_out | (r[7] >> (c + 3))) & 1)
                    sum += volume[(r[8 + c] & 16) ? s->env_vol : r[8 + c]];
            }
        }
        if (n)
            s->held = sum / n;
        mix[i] += s->held;
    }
}

int main(void)
{
    static const int clocks[] = {1789772, 1500000, 3072000, 1536000, 894886}, rates[] = {32000, 22050, 44100, 15700};
    static int32_t a[600], b[600];
    long calls = 0;
    for (int seed = 0; seed < 3000; seed++)
    {
        srand(seed);
        ay_t x, y;
        ay_reset(&x);
        int clock = clocks[rand() % 5], rate = rates[rand() % 4], style = rand() % 4;
        for (int call = 0; call < 400; call++, calls++)
        {
            for (int writes = rand() % 4; writes--;)
            {
                int reg = rand() % 16, v = rand() & 255;
                if (reg == 13 && rand() % 3)
                    continue;
                if (style == 1 && (reg & 1) && reg < 6)
                    v &= 1; // Notes
                if (style == 2 && reg < 6)
                    v = (reg & 1) ? 0 : v & 3; // Tones that flip several times a sample
                if (style == 3 && (reg == 11 || reg == 12))
                    v = reg == 12 ? 0 : v & 7; // A fast envelope
                x.latch = reg;
                ay_write(&x, v);
            }
            y = x;
            int count = 1 + rand() % 599, load = rand() % 3;
            memset(a, 0, sizeof(a)), memset(b, 0, sizeof(b));
            plain_mix(&x, clock, a, count, rate, ay_volume[load]);
            ay_mix_load(&y, clock, b, count, rate, load);
            if (memcmp(a, b, sizeof(a)) || memcmp(&x, &y, sizeof(x)))
            {
                printf("ay: seed %d, call %d: %s differ\n", seed, call, memcmp(a, b, sizeof(a)) ? "samples" : "counters");
                return 1;
            }
        }
    }
    printf("ay: ok, %ld calls\n", calls);
    return 0;
}
