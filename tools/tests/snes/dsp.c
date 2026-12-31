// The sound chip's samples are made in batches (retro-core/components/free-snes/src/dsp.c, dsp_flush). This writes and
// reads registers and sound RAM at random between them and prints what comes out. build.sh builds it with batches of 32
// and of 1, and both must print the same. Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0.
#include <stdio.h>
#include "src/snes.h"
#include "src/apu.h"

static uint32_t seed, hash;
static uint32_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static void see(uint32_t v) { hash = (hash ^ v) * 16777619u; }
static void reg(Apu *a, int adr, int val) { apu_cpuWrite(a, 0xf2, adr), apu_cpuWrite(a, 0xf3, val); }
static void keep(void *ctx, void *data, size_t size) { for (size_t i = 0; i < size; i++) see(((uint8_t *)data)[i]); }

int main(void)
{
    static int16_t sound[DSP_SAMPLES_MAX * 2];
    Apu *a = apu_init();
    for (int run = 1; run <= 400; run++)
    {
        seed = run * 2654435761u, hash = 2166136261u;
        apu_reset(a);
        apu_cpuWrite(a, 0xf1, 0);
        // Samples from $1000 on with a directory at $0200 or among them; the echo is somewhere, sometimes on top of them
        int dir = run % 5 ? 2 : 0x10 + rnd() % 4, echo = run % 3 ? 0x60 + rnd() % 0x40 : dir + rnd() % 8;
        for (int i = 0; i < 0x4000; i++)
            apu_cpuWrite(a, 0x1000 + i, i % 9 ? rnd() : (rnd() % 13 << 4 | (rnd() & 0xc) | (rnd() % 6 ? 0 : rnd() & 3)));
        for (int i = 0; i < 64; i++)
        {
            int start = 0x1000 + rnd() % 0x700 * 9, loop = 0x1000 + rnd() % 0x700 * 9, at = dir * 256 + i * 4;
            apu_cpuWrite(a, at, start), apu_cpuWrite(a, at + 1, start >> 8);
            apu_cpuWrite(a, at + 2, loop), apu_cpuWrite(a, at + 3, loop >> 8);
        }
        for (int i = 0; i < 8; i++)
        {
            reg(a, i << 4, rnd()), reg(a, i << 4 | 1, rnd()), reg(a, i << 4 | 2, rnd()), reg(a, i << 4 | 3, rnd());
            reg(a, i << 4 | 4, rnd() & 63), reg(a, i << 4 | 5, rnd()), reg(a, i << 4 | 6, rnd()), reg(a, i << 4 | 7, rnd());
            reg(a, i << 4 | 15, rnd() % 3 ? rnd() : 0);
        }
        reg(a, 0x0c, 127), reg(a, 0x1c, 100), reg(a, 0x2c, rnd()), reg(a, 0x3c, rnd()), reg(a, 0x0d, rnd());
        reg(a, 0x2d, run % 4 ? 0 : rnd()), reg(a, 0x3d, run % 4 ? 0 : rnd()), reg(a, 0x4d, rnd()), reg(a, 0x5d, dir);
        reg(a, 0x6d, echo), reg(a, 0x7d, rnd() % 4), reg(a, 0x6c, run % 2 ? 0x00 : 0x20), reg(a, 0x4c, 0xff);
        for (int frame = 0; frame < 8; frame++)
        {
            for (int left = 534; left > 0;)
            {
                int n = rnd() % 60;
                if (n > left) n = left;
                dsp_cycles(a->dsp, n), left -= n;
                int what = rnd() % 16, adr = echo * 256 + rnd() % 0x800;
                if (what < 3) see(apu_cpuRead(a, adr));                 // the echo's memory
                else if (what < 5) apu_cpuWrite(a, adr, rnd());
                else if (what < 7) apu_cpuWrite(a, 0x1000 + rnd() % 0x4000, rnd());
                else if (what < 8) apu_cpuWrite(a, dir * 256 + rnd() % 256, rnd());
                else if (what < 10) apu_cpuWrite(a, 0xf2, rnd() & 127), see(apu_cpuRead(a, 0xf3));
                else if (what < 11) reg(a, 0x4c, rnd() & rnd());
                else if (what < 12) reg(a, 0x5c, rnd() & rnd() & rnd());
                else if (what < 13) reg(a, 0x6c, rnd() % 8 ? rnd() & 0x3f : rnd());
                else if (what < 14) apu_cpuWrite(a, 0xf2, rnd() & 127), apu_cpuWrite(a, 0xf3, apu_cpuRead(a, 0xf3)); // the same value again
                else { int r = rnd() & 127; if (r != 0x5d) reg(a, r, rnd()); }
            }
            dsp_getSamples(a->dsp, sound, 534, 2);
            for (int i = 0; i < 534 * 2; i++) see((uint16_t)sound[i]);
        }
        apu_saveload(a, keep, NULL);
        printf("%d %08x\n", run, hash);
    }
}
