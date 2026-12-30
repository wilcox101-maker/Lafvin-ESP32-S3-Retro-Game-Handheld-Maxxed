// Z80 CPU core for the arcade boards.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0-or-later (see COPYING in the repository root).
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifndef Z80_GUEST
// smsplus, in the same program, has a Z80 with the same function names
#define z80_init  arc_z80_init
#define z80_reset arc_z80_reset
#define z80_run   arc_z80_run
#define z80_map   arc_z80_map
#endif

#define Z80_PAGE_BITS 10 // 1 KB pages
#define Z80_PAGES     (1 << (16 - Z80_PAGE_BITS))

typedef union
{
    uint16_t w;
    struct
    {
        uint8_t l, h; // Every supported host (Xtensa, x86, ARM, RISC-V) is little endian
    } b;
} z80_pair_t;

// Everything that belongs in a save state. No pointers in here.
typedef struct
{
    z80_pair_t af, bc, de, hl, ix, iy, sp, pc, wz;
    z80_pair_t af2, bc2, de2, hl2;
    uint8_t i, r, r7, im;
    uint8_t iff1, iff2, halted, after_ei;
    uint8_t irq_line;    // Level: stays up until the board lowers it
    uint8_t irq_hold;    // 1: the board lowers the line when the CPU acknowledges
    uint8_t nmi_pending; // Edge
    uint8_t irq_vector;  // What the board puts on the bus at acknowledge
    int32_t cycles;      // What is left of the current slice (negative: overshoot)
} z80_regs_t;

#ifndef Z80_GUEST // A guest of z80.c (see there) has its own z80_t, with these registers in it
typedef struct z80_s
{
    z80_regs_t r;
    const uint8_t *rd[Z80_PAGES]; // NULL: call read()
    uint8_t *wr[Z80_PAGES];       // NULL: call write()
    uint8_t (*read)(uint16_t addr);
    void (*write)(uint16_t addr, uint8_t data);
    uint8_t (*in)(uint16_t port);
    void (*out)(uint16_t port, uint8_t data);
    uint8_t (*irq_ack)(void); // Optional: called when an interrupt is taken, returns the vector
    void (*reti)(void);       // Optional: called on RETI
} z80_t;

void z80_init(z80_t *c);
void z80_reset(z80_t *c);
// Adds `cycles` to the CPU's budget and runs until it is used up. Overshoot carries over to the next call.
void z80_run(z80_t *c, int cycles);
void z80_map(z80_t *c, uint16_t start, uint16_t end, const uint8_t *rd, uint8_t *wr);
static inline void z80_nmi(z80_t *c) { c->r.nmi_pending = 1; }
static inline void z80_irq(z80_t *c, bool level) { c->r.irq_line = level, c->r.irq_hold = 0; }
static inline void z80_irq_hold(z80_t *c) { c->r.irq_line = c->r.irq_hold = 1; }
#endif
