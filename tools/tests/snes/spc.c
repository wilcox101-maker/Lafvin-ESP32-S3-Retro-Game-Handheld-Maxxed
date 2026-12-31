// A sound program's waiting loops are skipped (retro-core/components/free-snes/src/apu.c, apu_idleCycles). This makes
// random programs of such loops, in the forms games use, and changes the ports at random times. build.sh builds it with
// the skip and without, and both must print the same. Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0.
#include <stdio.h>
#include "src/snes.h"
#include "src/spc.h"
static unsigned opcodes;
static int count_opcode(Spc *spc) { opcodes++; return spc_runOpcode(spc); }
#undef spc_runOpcode
#define spc_runOpcode count_opcode
#include "src/apu.c"

static uint32_t seed, hash;
static uint32_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static void see(uint32_t v) { hash = (hash ^ v) * 16777619u; }
static void keep(void *ctx, void *data, size_t size) { for (size_t i = 0; i < size; i++) see(((uint8_t *)data)[i]); }
static uint8_t *ram; static int at;
static void put(int n, const int *b) { while (n--) ram[at++] = *b++; }
#define PUT(...) put(sizeof((int[]){__VA_ARGS__}) / sizeof(int), (int[]){__VA_ARGS__})

int main(void)
{
    static int16_t sound[DSP_SAMPLES_MAX * 2];
    Apu *a = apu_init();
    ram = a->ram;
    for (int run = 1; run <= 1000; run++)
    {
        seed = run * 2654435761u, hash = 2166136261u;
        apu_reset(a);
        apu_cpuWrite(a, 0xf1, 0);
        int echo = 0x30 + rnd() % 8;
        apu_cpuWrite(a, 0xf2, 0x6d), apu_cpuWrite(a, 0xf3, echo);
        apu_cpuWrite(a, 0xf2, 0x7d), apu_cpuWrite(a, 0xf3, rnd() % 3);
        apu_cpuWrite(a, 0xf2, 0x6c), apu_cpuWrite(a, 0xf3, run % 3 ? 0x00 : 0x20);
        for (int i = 0; i < 3; i++) apu_cpuWrite(a, 0xfa + i, rnd() % 4 ? rnd() % 24 : rnd());
        apu_cpuWrite(a, 0xf1, 1 + rnd() % 7);
        // One voice, so that the echo's memory and the voice's registers change
        for (int i = 0; i < 9 * 64; i++) apu_cpuWrite(a, 0x1000 + i, i % 9 ? rnd() : 0xb0 | (i == 9 * 63 ? 3 : 0));
        static const uint8_t voice[][2] = {{0x00, 100}, {0x01, 100}, {0x02, 0}, {0x03, 8}, {0x04, 0}, {0x05, 0x83}, {0x06, 0x4f},
            {0x0c, 100}, {0x1c, 100}, {0x2c, 80}, {0x3c, 80}, {0x0d, 60}, {0x0f, 90}, {0x4d, 1}, {0x5d, 2}, {0x4c, 1}};
        apu_cpuWrite(a, 0x200, 0), apu_cpuWrite(a, 0x201, 0x10), apu_cpuWrite(a, 0x202, 0), apu_cpuWrite(a, 0x203, 0x10);
        for (int i = 0; i < 16; i++) apu_cpuWrite(a, 0xf2, voice[i][0]), apu_cpuWrite(a, 0xf3, voice[i][1]);
        ram[0x300] = 0xfc, ram[0x301] = 0xdc, ram[0x302] = 0x6f;                    // a function: INC Y, DEC Y, RET
        ram[0x310] = 0xe5, ram[0x311] = 0xfd + rnd() % 3, ram[0x312] = 0, ram[0x313] = 0x6f; // reads a counter
        at = 0x400;
        for (int i = 0; i < 6; i++)
        {
            int timer = 0xfd + rnd() % 3, port = 0xf4 + rnd() % 4, var = 0x10 + rnd() % 8, bit = rnd() % 2 ? 0xf0 : 0xd0;
            switch (rnd() % 17)
            {
            case 0: PUT(0xec, timer, 0, 0xf0, 0xfb); break;                         // MOV Y,!timer; BEQ
            case 1: PUT(0xe4, timer, 0xf0, 0xfc, 0x60, 0x84, var, 0xc4, var); break;
            case 2: PUT(0xeb, timer, 0xf0, 0xfc); break;
            case 3: PUT(0xe5, port, 0, 0x65, port, 0, 0xd0, 0xf8, 0xc4, var); break; // the port twice the same
            case 4: PUT(0xe4, var, 0x64, port, 0xf0, 0xfc); break;                  // until the port changes
            case 5: PUT(0x3f, 0x00, 3, 0xe5, timer, 0, bit, 0xf8); break;           // with a call in it
            case 6: PUT(0x3f, 0x10, 3, 0xf0, 0xfb); break;
            case 7: PUT(0xec, timer, 0, 0xd0, 7, 0xf8, port, 0x3e, var, 0xf0, 0xf5, 0); break; // timer or port
            case 8: PUT(0xe4, timer, 0xd0, 4, 0xab, var, 0x2f, 0xf8); break;        // counts its laps: never skipped
            case 9: PUT(0xcd, rnd() % 40, 0x1d, 0xd0, 0xfd); break;                 // a delay
            case 10: PUT(0xe5, rnd(), echo, 0xc4, var, 0xeb, timer, 0xf0, 0xf7); break; // looks at the echo's memory
            case 11: PUT(0x8f, rnd() & 0x7f, 0xf2, 0xe4, 0xf3, 0xc4, var, 0xeb, timer, 0xf0, 0xf5); break; // and the chip
            case 12: PUT(0xeb, timer, 0xd0, 6, 0xe4, 0xfd + rnd() % 3, 0xf0, 0xf8, 0xc4, var); break; // two timers
            case 13: PUT(0xe4, var, 0xc4, port, 0xeb, timer, 0xf0, 0xf8, 0xcb, var); break; // tells the game in each lap
            case 14: PUT(0xe5, rnd(), echo, 0x64, var, 0xf0, 0xf9, 0xc4, var); break; // until the echo writes there
            case 15: PUT(0x8f, rnd() % 2 ? 8 : 9, 0xf2, 0xe4, 0xf3, 0x64, var, 0xf0, 0xfa, 0xc4, var); break; // the chip
            case 16: PUT(0xe5, rnd(), echo, 0x64, var, 0xd0, 4, 0xe4, timer, 0xf0, 0xf5, 0xc4, var); break;
            }
            if (rnd() % 3 == 0) PUT(0xab, var, 0xe4, var, 0xc4, port);
            if (rnd() % 6 == 0) PUT(0x8f, rnd() % 24, 0xfa + rnd() % 3);            // another timer length
            if (rnd() % 8 == 0) PUT(0x8f, 1 + rnd() % 7, 0xf1);
        }
        PUT(0x5f, 0, 4);
        apu_epoch++;
        a->spc->pc = 0x400;
        for (int frame = 0; frame < 6; frame++)
        {
            for (int left = 17066; left > 0;)
            {
                int n = 1 + (rnd() % 4 ? rnd() % 128 : rnd() % 3 ? rnd() % 8 : rnd() % 3000);
                apu_run(a, n), left -= n;
                see(a->spc->pc), see(a->spc->a), see(a->spc->y), see(a->cpuCyclesLeft);
                see(a->outPorts[rnd() % 4]);
                if (rnd() % 4 == 0) a->inPorts[rnd() % 4] = rnd() % 4, apu_epoch++;  // as RtlApuWrite
            }
            dsp_getSamples(a->dsp, sound, 534, 2);
            for (int i = 0; i < 534 * 2; i++) see((uint16_t)sound[i]);
            for (int i = 0; i < 0x100; i++) see(ram[i]);
            if (frame == 3) apu_saveload(a, keep, NULL);
        }
        printf("%d %08x\n", run, hash);
    }
    fprintf(stderr, "%u\n", opcodes);
}
