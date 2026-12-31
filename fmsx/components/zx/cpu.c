// The arcade tab's Z80 on the Spectrum's bus.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// The video chip reads the memory at 4000h (on the 128K every odd bank) while it draws, and makes the processor wait.
// How long depends on where in the 8 T-states of its pattern an access falls: 6, 5, 4, 3, 2, 1, 0, 0. The core counts an
// instruction's own time when it ends, so an access inside one is placed at the right step only where that is cheap: reads
// at the start of the instruction, writes 4 later, and each further access after the one before. Over a stretch of code
// the waits come out right; the exact T-state of one write does not.
#include <string.h>
#include "internal.h"

static int32_t wait_at, wait_more; // The cycle count after the last wait, and the time since then in the same instruction

static inline __attribute__((always_inline)) int bus_wait(int now)
{
    static const uint8_t pattern[8] = {6, 5, 4, 3, 2, 1, 0, 0};
    unsigned t = now - (zx.first - 1);
    if (t >= 192u * zx.line_cycles)
        return 0;
    t %= (unsigned)zx.line_cycles;
    return t < 128 ? pattern[t & 7] : 0;
}

static void __attribute__((noinline)) slow_access(z80_t *c, int first)
{
    if (c->r.cycles != wait_at) // A new instruction
        wait_more = first;
    c->r.cycles -= bus_wait(zx_now() + wait_more);
    wait_at = c->r.cycles;
    wait_more += 3;
}

static inline __attribute__((always_inline)) uint8_t rm(z80_t *c, uint16_t a)
{
    if (c->slow[a >> 14])
        slow_access(c, 0);
    return c->rd[a >> 14][a & 0x3FFF];
}
static inline __attribute__((always_inline)) void wm(z80_t *c, uint16_t a, uint8_t v)
{
    uint8_t *p = c->wr[a >> 14];
    if (c->slow[a >> 14])
        slow_access(c, 4);
    if (p)
        p[a & 0x3FFF] = v;
}

static uint8_t port_in(z80_t *c, uint16_t port, int cycles);
static void port_out(z80_t *c, uint16_t port, uint8_t v, int cycles);

static void rom_trap(z80_t *c, uint8_t code);

// In flash, unlike the arcade's: it takes a sixth of the time there is, and the MSX keeps its internal memory
#define Z80_RUN static void run
#define Z80_IN(c, port, n) port_in(c, port, n)
#define Z80_OUT(c, port, v, n) port_out(c, port, v, n)
#define Z80_IRQ_ACK(c)
#define Z80_RETI(c) ((void)0)
#define Z80_IRQ_REFRESH 1
#define Z80_IRQ_STOPS 0
#define Z80_EXTRA_XYH 0
#define Z80_EXTRA_INI 0
#define Z80_ED_UNDEFINED(c, code) rom_trap(c, code)
#define Z80_TABLES extern // The arcade's, which the MSX has in this program
#include "../../../retro-core/components/arcade/z80.c"

// ---- Ports ----

// Nobody answers: the processor sees what the video chip is reading at that moment, and some games wait for it
static uint8_t floating_bus(int now)
{
    unsigned t = now - zx.first;
    if (t >= 192u * zx.line_cycles)
        return 0xFF;
    int y = t / zx.line_cycles, x = t % zx.line_cycles;
    if (x >= 128 || (x & 7) < 2 || (x & 7) > 5) // It fetches in the third to the sixth T-state of every eight
        return 0xFF;
    const uint8_t *screen = zx.ram + ((zx.c.paging & 8) ? 7 : 5) * 0x4000;
    int column = (x >> 3) * 2 + ((x & 7) > 3);
    if (x & 1)
        return screen[0x1800 + (y >> 3) * 32 + column];
    return screen[((y & 0xC0) << 5) | ((y & 7) << 8) | ((y & 0x38) << 2) | column];
}

static uint8_t port_in(z80_t *c, uint16_t port, int cycles)
{
    if (!(port & 1)) // The ULA also makes ports wait
    {
        c->r.cycles -= bus_wait(zx_now() + cycles - 3);
        int now = zx_now() + cycles;
        uint8_t keys = 0x1F;
        for (int row = 0; row < 8; row++)
            if (!(port & (0x100 << row)))
                keys &= zx.c.keys[row];
        tape_heard(now);
        bool ear = zx.c.tape.playing ? zx.c.tape.level : zx.c.speaker; // The speaker's bit comes back on the same pin
        return 0xA0 | (ear ? 0x40 : 0) | keys;
    }
    if (!(port & 0x20))
        return zx.c.joystick;
    if (zx.c.model == ZX_128K && (port & 0xC002) == 0xC000)
        return zx.c.ay.regs[zx.c.ay.latch & 15];
    return floating_bus(zx_now() + cycles - 1);
}

static void port_out(z80_t *c, uint16_t port, uint8_t v, int cycles)
{
    if (!(port & 1))
    {
        c->r.cycles -= bus_wait(zx_now() + cycles - 3);
        int now = zx_now() + cycles;
        if ((v & 7) != zx.c.border)
            zx_border_until(now);
        if (((v >> 4) & 1) != zx.c.speaker || ((v >> 3) & 1) != zx.c.mic)
            zx_audio_catch_up(now);
        zx.c.border = v & 7, zx.c.speaker = (v >> 4) & 1, zx.c.mic = (v >> 3) & 1;
    }
    if (zx.c.model != ZX_128K || (port & 2))
        return;
    if (!(port & 0x8000))
    {
        if (!(zx.c.paging & 0x20)) // Bit 5 locks it until a reset
            zx.c.paging = v, zx_map();
    }
    else if (port & 0x4000)
        zx.c.ay.latch = v & 15;
    else
    {
        zx_audio_catch_up(zx_now() + cycles);
        ay_write(&zx.c.ay, v);
    }
}

// ROM address 056Ch, inside LD-BYTES, holds ED FE in our copy instead of CALL LD-EDGE-1 (05E7h)
static void rom_trap(z80_t *c, uint8_t code)
{
    if (code != 0xFE || PC != 0x056E || tape_trap())
        return;
    push(c, 0x056F);
    PC = WZ = 0x05E7;
    c->r.cycles -= 17 - 8;
}

// ---- Outside ----

void zx_cpu_init(void) { make_tables(); }

void zx_cpu_reset(void)
{
    memset(&zx.cpu.r, 0, sizeof(zx.cpu.r));
    zx.cpu.r.af.w = zx.cpu.r.sp.w = 0xFFFF;
    zx.cpu.r.irq_vector = 0xFF;
}

void zx_cpu_run(int cycles) { run(&zx.cpu, cycles); }
