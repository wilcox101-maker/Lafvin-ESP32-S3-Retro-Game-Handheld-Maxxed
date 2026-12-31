// The 6522 VIA, as far as a VIC-20 uses it: ports, both timers, the CA1 input. The shift register only keeps its value.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <string.h>
#include "internal.h"

enum {CA2 = 1, CA1 = 2, CB2 = 8, CB1 = 16, T2 = 32, T1 = 64};

static void update_irq(via_t *v, int cycle)
{
    bool on = v->ifr & v->ier & 0x7F;
    if (on && !v->irq)
    {
        v->irq_from = cycle;
        if (v == &vic.c.via[0]) // Its line goes to the processor's NMI, which wants the edge
            vic.c.nmi = 1, vic.c.nmi_from = cycle;
    }
    v->irq = on;
}

static void flag(via_t *v, uint8_t bit, int cycle) { v->ifr |= bit; update_irq(v, cycle); }
static void unflag(via_t *v, uint8_t bits) { v->ifr &= ~bits; update_irq(v, vic.c.now - 1); }

void via_reset(via_t *v)
{
    memset(v, 0, sizeof(*v));
    v->ca1 = 1;
    v->t1_latch = v->t1_count = v->t2_count = 0xFFFF;
}

int32_t via_next(const via_t *v)
{
    int32_t t1 = v->t1_armed ? v->t1_start + v->t1_count + 1 : NEVER, t2 = v->t2_armed ? v->t2_start + v->t2_count + 1 : NEVER;
    return t1 < t2 ? t1 : t2;
}

// Timer 1 runs through zero, shows FFFFh for a cycle and takes its latch again, whether it repeats or not
void via_catch_up(via_t *v, int cycle)
{
    int32_t end;
    if (v->t2_armed && (end = v->t2_start + v->t2_count + 1) <= cycle)
        v->t2_armed = 0, flag(v, T2, end);
    while ((end = v->t1_start + v->t1_count + 1) <= cycle)
    {
        if (v->t1_armed)
            flag(v, T1, end);
        else // Nobody waits: leave out the rounds that are over
            end += (cycle - end) / (v->t1_latch + 2) * (v->t1_latch + 2);
        if (!(v->acr & 0x40))
            v->t1_armed = 0;
        v->t1_start = end + 1;
        v->t1_count = v->t1_latch;
    }
}

void via_ca1(via_t *v, bool level, int cycle)
{
    if (level != v->ca1 && level == (v->pcr & 1))
        flag(v, CA1, cycle);
    v->ca1 = level;
}

uint8_t via_read(via_t *v, int reg, uint8_t in_a, uint8_t in_b)
{
    int cycle = vic.c.now - 1;
    via_catch_up(v, cycle);
    switch (reg)
    {
    case 0: unflag(v, CB1 | CB2); return (v->orb & v->ddrb) | (in_b & ~v->ddrb);
    case 1: unflag(v, CA1 | CA2); // fallthrough
    case 15: return (v->ora & v->ddra) | (in_a & ~v->ddra);
    case 2: return v->ddrb;
    case 3: return v->ddra;
    case 4: unflag(v, T1); find_event(); return v->t1_count - (cycle - v->t1_start);
    case 5: return (uint16_t)(v->t1_count - (cycle - v->t1_start)) >> 8;
    case 6: return v->t1_latch;
    case 7: return v->t1_latch >> 8;
    case 8: unflag(v, T2); return v->t2_count - (cycle - v->t2_start);
    case 9: return (uint16_t)(v->t2_count - (cycle - v->t2_start)) >> 8;
    case 10: return v->sr;
    case 11: return v->acr;
    case 12: return v->pcr;
    case 13: return v->ifr | (v->irq ? 0x80 : 0);
    default: return v->ier | 0x80;
    }
}

void via_write(via_t *v, int reg, uint8_t value)
{
    int cycle = vic.c.now - 1;
    via_catch_up(v, cycle);
    switch (reg)
    {
    case 0: v->orb = value; unflag(v, CB1 | CB2); break;
    case 1: unflag(v, CA1 | CA2); // fallthrough
    case 15: v->ora = value; break;
    case 2: v->ddrb = value; break;
    case 3: v->ddra = value; break;
    case 4: case 6: v->t1_latch = (v->t1_latch & 0xFF00) | value; break;
    case 7: v->t1_latch = (v->t1_latch & 0xFF) | value << 8; unflag(v, T1); break;
    case 5:
        v->t1_latch = (v->t1_latch & 0xFF) | value << 8;
        v->t1_count = v->t1_latch, v->t1_start = cycle + 1, v->t1_armed = 1;
        unflag(v, T1);
        break;
    case 8: v->t2_latch = value; break;
    case 9:
        v->t2_count = v->t2_latch | value << 8, v->t2_start = cycle + 1, v->t2_armed = 1;
        unflag(v, T2);
        break;
    case 10: v->sr = value; break;
    case 11: v->acr = value; break;
    case 12: v->pcr = value; break;
    case 13: unflag(v, value & 0x7F); break;
    case 14:
        if (value & 0x80)
            v->ier |= value & 0x7F;
        else
            v->ier &= ~value;
        update_irq(v, cycle);
        break;
    }
    find_event();
}
