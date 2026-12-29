// The Z80 for Gwenesis: the arcade tab's core (retro-core/components/arcade/z80.c) with the Mega Drive's memory map.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0-or-later (see COPYING in the repository root).
//
// Nothing here or in the arcade core comes from the old one (cpus/Z80), which is not for commercial use. Build with
// MD_OLD_Z80=1 in the environment to get that one back. Only z80inst.c includes this file.
// Sources: Zilog Z80 CPU User Manual (UM0080) for the cycles, Sega's Genesis Software Manual for the memory map.
#pragma once

#define Z80_GUEST
#include "../../../../../retro-core/components/arcade/z80.h"

typedef struct
{
    z80_regs_t r;
    uint8_t op; // First byte of the current instruction
} z80_t;

static z80_t cpu;

static uint8_t RdZ80(uint16_t addr);
static void WrZ80(uint16_t addr, uint8_t value);

static inline __attribute__((always_inline)) uint8_t rm(z80_t *c, uint16_t a)
{
    return a < 0x4000 ? Z80_RAM[a & 0x1FFF] : RdZ80(a);
}
static inline __attribute__((always_inline)) void wm(z80_t *c, uint16_t a, uint8_t v)
{
    if (a < 0x4000)
        Z80_RAM[a & 0x1FFF] = v;
    else
        WrZ80(a, v);
}

#define Z80_RUN static void run
#define Z80_BEGIN(c, code) (c)->op = (code)
#define Z80_IN(c, port, n) 0 // Nothing is connected to the ports
#define Z80_OUT(c, port, v, n) ((void)(v))
#define Z80_IRQ_ACK(c) (c)->r.irq_vector = 0xFF
#define Z80_RETI(c)
#define Z80_IRQ_REFRESH 1
#define Z80_IRQ_STOPS 0
#define Z80_EXTRA_XYH 0
#define Z80_EXTRA_INI 0
#include "../../../../../retro-core/components/arcade/z80.c"

// Cycles left of the slice as the sound chips must see it during a memory access: at the end of the instruction. The
// core counts an instruction when it is done, so its own cycles are still missing.
static int cycles_left(void)
{
    int n;
    switch (cpu.op)
    {
    case 0x32: case 0x3A: n = 13; break;                       // LD (nn),A  LD A,(nn)
    case 0x22: case 0x2A: n = 16; break;                       // LD (nn),HL  LD HL,(nn)
    case 0x34: case 0x35: n = 11; break;                       // INC (HL)  DEC (HL)
    case 0x36: n = 10; break;                                  // LD (HL),n
    case 0xCB: n = (rm(&cpu, cpu.r.pc.w - 1) & 0xC0) == 0x40 ? 12 : 15; break;
    case 0xDD: case 0xFD: n = 19 - 4; break;                   // LD (IX+d),r and most others; the prefix is counted
    case 0xED: n = rm(&cpu, cpu.r.pc.w - 1) >= 0xA0 ? 0 : 20; break; // LDI and its relatives are; LD (nn),rr is not
    default: n = 7; break;                                     // LD (HL),r and all others that read or write a byte
    }
    return cpu.r.cycles - n;
}

static void cpu_reset(void)
{
    static bool ready;
    if (!ready)
        make_tables(), ready = true;
    memset(&cpu, 0, sizeof(cpu));
    cpu.r.sp.w = 0xF000;
}

// Runs for `cycles` and returns what is left of them: 0, or less when the last instruction went over the end
static int cpu_run(int cycles)
{
    cpu.r.cycles = 0;
    run(&cpu, cycles);
    return cpu.r.cycles;
}

static void cpu_irq(bool level) { cpu.r.irq_line = level; }

// Saved states keep the layout they had with the old core, so that they load with both
typedef struct
{
    uint16_t af, bc, de, hl, ix, iy, pc, sp, af2, bc2, de2, hl2;
    uint8_t iff; // 1 IFF1, 2 IM 1, 4 IM 2, 8 IFF2, 0x80 halted. Ours: 0x40 the instruction before was EI
    uint8_t i, r;
    int32_t period, left, wz, backup; // Ours: wz, which the old core did not have
    uint16_t request;                 // 0x00FF interrupt line up, 0xFFFF down
    uint8_t auto_reset, trap_bad;
    uint16_t trap;
    uint8_t trace;
    uint32_t user;
} cpu_saved_t;
_Static_assert(sizeof(cpu_saved_t) == 56, "saved states would change");

#define EACH_PAIR(X) X(af) X(bc) X(de) X(hl) X(ix) X(iy) X(sp) X(af2) X(bc2) X(de2) X(hl2)

static void cpu_save(cpu_saved_t *s)
{
    const z80_regs_t *r = &cpu.r;
    *s = (cpu_saved_t){.period = 1, .left = r->cycles, .wz = r->wz.w, .trap = 9};
#define X(n) s->n = r->n.w;
    EACH_PAIR(X)
#undef X
    s->pc = r->pc.w - (r->halted ? 1 : 0); // The old core stays on a HALT, the new one steps past it
    s->iff = (r->iff1 ? 1 : 0) | (r->im == 1 ? 2 : r->im == 2 ? 4 : 0) | (r->iff2 ? 8 : 0) | (r->after_ei ? 0x40 : 0)
        | (r->halted ? 0x80 : 0);
    s->i = r->i, s->r = (r->r & 0x7F) | r->r7;
    s->request = r->irq_line ? 0x00FF : 0xFFFF;
}

static void cpu_load(const cpu_saved_t *s)
{
    z80_regs_t *r = &cpu.r;
    memset(r, 0, sizeof(*r));
#define X(n) r->n.w = s->n;
    EACH_PAIR(X)
#undef X
    r->halted = s->iff >> 7;
    r->pc.w = s->pc + r->halted;
    r->wz.w = s->wz;
    r->iff1 = s->iff & 1, r->iff2 = (s->iff >> 3) & 1, r->after_ei = (s->iff >> 6) & 1;
    r->im = s->iff & 4 ? 2 : s->iff & 2 ? 1 : 0;
    r->i = s->i, r->r = s->r & 0x7F, r->r7 = s->r & 0x80;
    r->irq_line = s->request != 0xFFFF;
    r->cycles = s->left;
}
