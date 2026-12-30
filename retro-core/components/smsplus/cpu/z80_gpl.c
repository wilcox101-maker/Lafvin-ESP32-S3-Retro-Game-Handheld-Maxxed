// The Z80 for SMS Plus: the arcade tab's core (../../arcade/z80.c) behind the interface of the old one (z80.h).
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0-or-later (see COPYING in the repository root).
//
// Nothing here or in the arcade core comes from z80.c. Where the two could have differed in timing, this one follows
// the old one, because SMS Plus is tuned to it: a port handler sees the cycle count with the instruction's own cycles
// in it, and a slice may end right after an interrupt is taken. tools/tests/smsplus compares the two.
#include "shared.h"
#include "z80.h"

#if !SMS_OLD_Z80

#define Z80_GUEST
#include "../../arcade/z80.h"

typedef struct
{
    z80_regs_t r;
    int slice;    // Cycles asked for
    int ahead;    // Cycles of the current instruction that a port handler must see as used
    bool running; // Inside z80_execute
} z80_t;

unsigned char *cpu_readmap[64];
unsigned char *cpu_writemap[64];
int z80_cycle_count = 0;
Z80_Regs Z80; // The handlers live here all the time, the registers only between z80_regs_out and z80_regs_in
static z80_t cpu;

static inline __attribute__((always_inline)) uint8_t rm(z80_t *c, uint16_t a)
{
    return cpu_readmap[a >> 10][a & 0x3FF];
}
static inline __attribute__((always_inline)) void wm(z80_t *c, uint16_t a, uint8_t v)
{
    Z80.mem_write(a, v);
}
static inline uint8_t port_in(z80_t *c, uint16_t port, int cycles)
{
    c->ahead = cycles;
    return Z80.port_read(port);
}
static inline void port_out(z80_t *c, uint16_t port, uint8_t v, int cycles)
{
    c->ahead = cycles;
    Z80.port_write(port, v);
}

#define Z80_RUN static void IRAM_ATTR run
#define Z80_IN(c, port, n) port_in(c, port, n)
#define Z80_OUT(c, port, v, n) port_out(c, port, v, n)
#define Z80_IRQ_REFRESH 0
#define Z80_IRQ_STOPS 1
#define Z80_EXTRA_XYH 1 // The chip takes 8 and 16 cycles for these. The old core, like Genesis Plus GX, counts 9
#define Z80_EXTRA_INI 4 // and 20; kept, so that the timing of every game stays as it was
#define Z80_IRQ_ACK(c) (c)->r.irq_vector = Z80.irq_callback(0)
#define Z80_RETI(c)
// Fast RAM is short: these two stay in flash, where the old core had its CB instructions too
#define Z80_CB_CODE __attribute__((noinline))
#define Z80_COLD __attribute__((noinline))
#ifndef Z80_TABLES
#define Z80_TABLES extern // The arcade's, in the same program
#endif
#include "../../arcade/z80.c"

static UINT8 no_read(UINT16 addr) { return 0; }
static void no_write(UINT16 addr, UINT8 data) {}
static int no_irq(int line) { return 0xFF; }

void z80_init(int index, int clock, const void *config, int (*irq_callback)(int))
{
    make_tables();
    memset(&Z80, 0, sizeof(Z80));
    memset(&cpu, 0, sizeof(cpu));
    cpu.r.ix.w = cpu.r.iy.w = 0xFFFF;
    cpu.r.af.w = ZF;
    cpu.r.sp.w = 0xDFF0; // Set by the console's BIOS; Shadow Dancer and Ace of Aces count on it
    Z80.irq_callback = irq_callback ? irq_callback : no_irq;
    Z80.mem_read = Z80.port_read = no_read;
    Z80.mem_write = Z80.port_write = no_write;
}

void z80_reset(void)
{
    z80_regs_t *r = &cpu.r;
    r->pc.w = r->wz.w = 0;
    r->i = r->r = r->r7 = r->im = r->iff1 = r->iff2 = r->halted = r->after_ei = 0;
}

void z80_exit(void) {}

int IRAM_ATTR z80_execute(int cycles)
{
    z80_t *c = &cpu;
    c->slice = c->r.cycles = cycles;
    c->ahead = 0;
    c->running = true;
    if (Z80.nmi_pending)
    {
        Z80.nmi_pending = 0;
        c->r.halted = c->r.iff1 = 0;
        rst(c, 0x66);
        c->r.cycles -= 11;
    }
    run(c, 0);
    c->running = false;
    cycles -= c->r.cycles;
    z80_cycle_count += cycles;
    return cycles;
}

void z80_burn(int cycles)
{
    if (cycles > 0)
    {
        int n = (cycles + 3) / 4;
        cpu.r.r += n;
        cpu.r.cycles -= n * 4;
    }
}

void z80_set_irq_line(int irqline, int state)
{
    if (irqline != INPUT_LINE_NMI)
        cpu.r.irq_line = state;
    else
    {
        if (Z80.nmi_state == CLEAR_LINE && state != CLEAR_LINE)
            Z80.nmi_pending = 1;
        Z80.nmi_state = state;
    }
}

void z80_reset_cycle_count(void) { z80_cycle_count = 0; }

int z80_get_elapsed_cycles(void)
{
    return z80_cycle_count + (cpu.running ? cpu.slice - cpu.r.cycles + cpu.ahead : 0);
}

unsigned z80_get_pc(void)
{
    // The old core stays on a HALT instruction, and saved states have it that way; the arcade core steps past it
    return (uint16_t)(cpu.r.pc.w - (cpu.r.halted ? 1 : 0));
}

#define EACH_PAIR(X) X(sp) X(af) X(bc) X(de) X(hl) X(ix) X(iy) X(wz) X(af2) X(bc2) X(de2) X(hl2)

void z80_regs_out(void)
{
    const z80_regs_t *r = &cpu.r;
#define X(n) Z80.n.d = r->n.w;
    EACH_PAIR(X)
#undef X
    Z80.pc.d = z80_get_pc();
    Z80.r = r->r, Z80.r2 = r->r7, Z80.i = r->i, Z80.im = r->im;
    Z80.iff1 = r->iff1, Z80.iff2 = r->iff2, Z80.halt = r->halted;
    Z80.irq_state = r->irq_line, Z80.after_ei = r->after_ei;
}

void z80_regs_in(void)
{
    z80_regs_t *r = &cpu.r;
#define X(n) r->n.w = Z80.n.w.l;
    EACH_PAIR(X)
#undef X
    r->pc.w = Z80.pc.w.l + (Z80.halt ? 1 : 0);
    r->r = Z80.r, r->r7 = Z80.r2, r->i = Z80.i, r->im = Z80.im;
    r->iff1 = Z80.iff1, r->iff2 = Z80.iff2, r->halted = Z80.halt;
    r->irq_line = Z80.irq_state, r->after_ei = Z80.after_ei;
}

void z80_get_context(void *dst)
{
    z80_regs_out();
    if (dst)
        *(Z80_Regs *)dst = Z80;
}

void z80_set_context(void *src)
{
    if (src)
        Z80 = *(Z80_Regs *)src;
    z80_regs_in();
}

#endif // !SMS_OLD_Z80
