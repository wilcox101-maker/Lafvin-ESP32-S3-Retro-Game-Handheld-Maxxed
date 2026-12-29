// Intel MCS-48 microcontroller core (8035, 8039, 8048 and Fujitsu's MB8884) for the arcade boards.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#pragma once

#include <stdbool.h>
#include <stdint.h>

// Everything that belongs in a save state. No pointers in here.
typedef struct
{
    uint16_t pc, prevpc, a11;
    uint8_t a, psw, p1, p2, timer, prescaler, t1_history;
    uint8_t f1, tirq_enabled, xirq_enabled, counting; // counting: 0 off, 1 timer, 2 counter on T1
    uint8_t timer_flag, timer_overflow, irq_in_progress, irq_line, irq_polled;
    uint8_t ram[64];
    int32_t cycles; // What is left of the current slice (negative: overshoot)
} mcs48_regs_t;

typedef struct
{
    mcs48_regs_t *r;            // In the board's state
    const uint8_t *rom;         // 4 KB: both memory banks
    uint8_t (*bus_r)(void);     // INS A,BUS
    uint8_t (*ext_r)(uint8_t address); // MOVX A,@R
    void (*ext_w)(uint8_t address, uint8_t data);
    uint8_t (*port_r)(int port); // The pins of port 1 or 2
    void (*port_w)(int port, uint8_t data);
    bool (*test_r)(int pin);     // T0, T1
} mcs48_t;

void mcs48_reset(mcs48_t *c);
// One cycle is 15 clocks of the crystal. Overshoot carries over to the next call.
void mcs48_run(mcs48_t *c, int cycles);
static inline void mcs48_irq(mcs48_t *c, bool level) { c->r->irq_line = level; }
