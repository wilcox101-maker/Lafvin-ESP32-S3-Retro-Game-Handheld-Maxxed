// Intel MCS-48 microcontroller core (8035, 8039, 8048 and Fujitsu's MB8884): all of the 8048's instructions.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// The instruction set is Intel's (MCS-48 Family User's Manual). Each instruction's effect and cycle count here was
// checked against MAME's src/devices/cpu/mcs48/mcs48.cpp (BSD-3-Clause, Dan Boris, Mirko Buffoni, Aaron Giles,
// Couriersud), which also settled what the manual leaves open: the order of interrupt check and instruction, when
// a timer overflow is kept, and what a return does to bit 11 during an interrupt.
#include "arcade.h"
#include "mcs48.h"

enum { F_C = 0x80, F_AC = 0x40, F_F0 = 0x20, F_BS = 0x10 };

#define R       (*c->r)
#define REG(n)  (R.ram[((R.psw & F_BS) ? 24 : 0) + (n)])
#define RAM(a)  (R.ram[(a) & 0x3F])

// Every cycle moves the timer: 32 cycles a count as a timer, one count per falling edge of T1 as a counter
static void burn(mcs48_t *c, int count)
{
    bool over = false;
    if (R.counting == 1)
    {
        uint8_t old = R.timer;
        R.prescaler += count;
        R.timer += R.prescaler >> 5;
        R.prescaler &= 0x1F;
        over = R.timer < old;
    }
    else if (R.counting == 2)
    {
        for (int i = 0; i < count; i++)
        {
            R.t1_history = (R.t1_history << 1) | c->test_r(1);
            if ((R.t1_history & 3) == 2 && ++R.timer == 0)
                over = true;
        }
    }
    if (over)
    {
        R.timer_flag = 1;
        if (R.tirq_enabled) // With the interrupt off, an overflow is not remembered
            R.timer_overflow = 1;
    }
    R.cycles -= count;
}

static uint8_t fetch(mcs48_t *c)
{
    uint8_t v = c->rom[R.pc & 0xFFF];
    R.pc = ((R.pc + 1) & 0x7FF) | (R.pc & 0x800); // The counter does not carry into bit 11
    return v;
}

static void push(mcs48_t *c)
{
    uint8_t sp = R.psw & 7;
    RAM(8 + 2 * sp) = R.pc;
    RAM(9 + 2 * sp) = ((R.pc >> 8) & 0x0F) | (R.psw & 0xF0);
    R.psw = (R.psw & 0xF0) | ((sp + 1) & 7);
}

static void pull(mcs48_t *c, bool with_psw)
{
    uint8_t sp = (R.psw - 1) & 7;
    uint16_t v = RAM(8 + 2 * sp) | RAM(9 + 2 * sp) << 8;
    R.psw = with_psw ? ((v >> 8) & 0xF0) | sp : (R.psw & 0xF0) | sp;
    R.pc = v & (R.irq_in_progress ? 0x7FF : 0xFFF);
}

static void jump(mcs48_t *c, uint16_t address) { R.pc = address | (R.irq_in_progress ? 0 : R.a11); }
static void call(mcs48_t *c, uint16_t address) { push(c), jump(c, address); }

static void jcc(mcs48_t *c, bool taken)
{
    uint16_t page = R.pc & 0xF00;
    uint8_t low = fetch(c);
    if (taken)
        R.pc = page | low;
}

static void add(mcs48_t *c, uint8_t v, uint8_t carry)
{
    uint16_t sum = R.a + v + carry, low = (R.a & 0x0F) + (v & 0x0F) + carry;
    R.psw = (R.psw & ~(F_C | F_AC)) | ((low << 2) & F_AC) | ((sum >> 1) & F_C);
    R.a = sum;
}

// The 8243 port expander hangs on the low half of port 2
static void expander(mcs48_t *c, int op, int port)
{
    c->port_w(2, R.p2 = (R.p2 & 0xF0) | (op << 2) | (port & 3));
    if (op != 0)
        c->port_w(2, R.p2 = (R.p2 & 0xF0) | (R.a & 0x0F));
    else
    {
        c->port_w(2, R.p2 |= 0x0F);
        R.a = c->port_r(2) & 0x0F;
    }
}

void mcs48_reset(mcs48_t *c)
{
    R.pc = 0, R.a11 = 0;
    R.psw &= F_C | F_AC;
    R.f1 = R.tirq_enabled = R.xirq_enabled = R.counting = R.timer_flag = 0;
    R.irq_in_progress = R.timer_overflow = R.irq_polled = 0;
    R.p1 = R.p2 = 0xFF;
    c->port_w(1, 0xFF), c->port_w(2, 0xFF);
}

static void interrupts(mcs48_t *c)
{
    if (R.irq_in_progress)
        return;
    if (R.irq_line && R.xirq_enabled)
    {
        burn(c, 2);
        R.irq_in_progress = 1;
        if (R.irq_polled) // A JNI that has just seen the line low is taken all the same
        {
            R.pc = ((R.prevpc + 1) & 0x7FF) | (R.prevpc & 0x800);
            jcc(c, true);
        }
        call(c, 0x03);
    }
    else if (R.timer_overflow && R.tirq_enabled)
    {
        burn(c, 2);
        R.irq_in_progress = 1;
        call(c, 0x07);
        R.timer_overflow = 0;
    }
}

void ARC_HOT mcs48_run(mcs48_t *c, int cycles)
{
    R.cycles += cycles;
    while (R.cycles > 0)
    {
        interrupts(c);
        R.irq_polled = 0;
        R.prevpc = R.pc;
        uint8_t op = fetch(c), n = op & 7, t;
        if ((op & 0x1F) == 0x04) // JMP
        {
            burn(c, 2), jump(c, fetch(c) | (op & 0xE0) << 3);
            continue;
        }
        if ((op & 0x1F) == 0x14) // CALL
        {
            burn(c, 2);
            t = fetch(c);
            call(c, t | (op & 0xE0) << 3);
            continue;
        }
        if ((op & 0x1F) == 0x12) // JBb
        {
            burn(c, 2), jcc(c, R.a >> (op >> 5) & 1);
            continue;
        }
        if (op & 0x08) // The register columns
        {
            switch (op >> 4)
            {
            case 0x1: burn(c, 1), REG(n)++; continue;
            case 0x2: burn(c, 1), t = R.a, R.a = REG(n), REG(n) = t; continue;
            case 0x4: burn(c, 1), R.a |= REG(n); continue;
            case 0x5: burn(c, 1), R.a &= REG(n); continue;
            case 0x6: burn(c, 1), add(c, REG(n), 0); continue;
            case 0x7: burn(c, 1), add(c, REG(n), R.psw >> 7); continue;
            case 0xA: burn(c, 1), REG(n) = R.a; continue;
            case 0xB: burn(c, 2), REG(n) = fetch(c); continue;
            case 0xC: burn(c, 1), REG(n)--; continue;
            case 0xD: burn(c, 1), R.a ^= REG(n); continue;
            case 0xE: burn(c, 2), jcc(c, --REG(n) != 0); continue;
            case 0xF: burn(c, 1), R.a = REG(n); continue;
            }
        }
        switch (op)
        {
        case 0x02: burn(c, 2); break; // OUTL BUS,A: nothing listens on these boards
        case 0x03: burn(c, 2), add(c, fetch(c), 0); break;
        case 0x05: burn(c, 1), R.xirq_enabled = 1; break;
        case 0x07: burn(c, 1), R.a--; break;
        case 0x08: burn(c, 2), R.a = c->bus_r(); break;
        case 0x09: burn(c, 2), R.a = c->port_r(1) & R.p1; break;
        case 0x0A: burn(c, 2), R.a = c->port_r(2) & R.p2; break;
        case 0x0C: case 0x0D: case 0x0E: case 0x0F: burn(c, 2), expander(c, 0, op); break;
        case 0x10: case 0x11: burn(c, 1), RAM(REG(op & 1))++; break;
        case 0x13: burn(c, 2), add(c, fetch(c), R.psw >> 7); break;
        case 0x15: burn(c, 1), R.xirq_enabled = 0; break;
        case 0x16: burn(c, 2), jcc(c, R.timer_flag), R.timer_flag = 0; break;
        case 0x17: burn(c, 1), R.a++; break;
        case 0x20: case 0x21: burn(c, 1), t = R.a, R.a = RAM(REG(op & 1)), RAM(REG(op & 1)) = t; break;
        case 0x23: burn(c, 2), R.a = fetch(c); break;
        case 0x25: burn(c, 1), R.tirq_enabled = 1; break;
        case 0x26: burn(c, 2), jcc(c, !c->test_r(0)); break;
        case 0x27: burn(c, 1), R.a = 0; break;
        case 0x30: case 0x31:
            burn(c, 1), t = RAM(REG(op & 1));
            RAM(REG(op & 1)) = (t & 0xF0) | (R.a & 0x0F), R.a = (R.a & 0xF0) | (t & 0x0F);
            break;
        case 0x35: burn(c, 1), R.tirq_enabled = 0, R.timer_overflow = 0; break;
        case 0x36: burn(c, 2), jcc(c, c->test_r(0)); break;
        case 0x37: burn(c, 1), R.a ^= 0xFF; break;
        case 0x39: burn(c, 2), c->port_w(1, R.p1 = R.a); break;
        case 0x3A: burn(c, 2), c->port_w(2, R.p2 = R.a); break;
        case 0x3C: case 0x3D: case 0x3E: case 0x3F: burn(c, 2), expander(c, 1, op); break;
        case 0x40: case 0x41: burn(c, 1), R.a |= RAM(REG(op & 1)); break;
        case 0x42: burn(c, 1), R.a = R.timer; break;
        case 0x43: burn(c, 2), R.a |= fetch(c); break;
        case 0x45:
            burn(c, 1);
            if (R.counting != 2)
                R.t1_history = c->test_r(1);
            R.counting = 2;
            break;
        case 0x46: burn(c, 2), jcc(c, !c->test_r(1)); break;
        case 0x47: burn(c, 1), R.a = R.a << 4 | R.a >> 4; break;
        case 0x50: case 0x51: burn(c, 1), R.a &= RAM(REG(op & 1)); break;
        case 0x53: burn(c, 2), R.a &= fetch(c); break;
        case 0x55: burn(c, 1), R.counting = 1, R.prescaler = 0; break;
        case 0x56: burn(c, 2), jcc(c, c->test_r(1)); break;
        case 0x57: // DA A
            burn(c, 1);
            if ((R.a & 0x0F) > 9 || (R.psw & F_AC))
            {
                if (R.a > 0xF9)
                    R.psw |= F_C;
                R.a += 0x06;
            }
            if ((R.a & 0xF0) > 0x90 || (R.psw & F_C))
                R.a += 0x60, R.psw |= F_C;
            break;
        case 0x60: case 0x61: burn(c, 1), add(c, RAM(REG(op & 1)), 0); break;
        case 0x62: burn(c, 1), R.timer = R.a; break;
        case 0x65: burn(c, 1), R.counting = 0; break;
        case 0x67: burn(c, 1), t = R.a & 1, R.a = R.a >> 1 | (R.psw & F_C), R.psw = (R.psw & ~F_C) | t << 7; break;
        case 0x70: case 0x71: burn(c, 1), add(c, RAM(REG(op & 1)), R.psw >> 7); break;
        case 0x76: burn(c, 2), jcc(c, R.f1); break;
        case 0x77: burn(c, 1), R.a = R.a >> 1 | R.a << 7; break;
        case 0x80: case 0x81: burn(c, 2), R.a = c->ext_r(REG(op & 1)); break;
        case 0x83: burn(c, 2), pull(c, false); break;
        case 0x85: burn(c, 1), R.psw &= ~F_F0; break;
        case 0x86: burn(c, 2), R.irq_polled = !R.irq_line, jcc(c, R.irq_line); break;
        case 0x88: burn(c, 2), fetch(c); break; // ORL BUS,#n
        case 0x89: burn(c, 2), c->port_w(1, R.p1 |= fetch(c)); break;
        case 0x8A: burn(c, 2), c->port_w(2, R.p2 |= fetch(c)); break;
        case 0x8C: case 0x8D: case 0x8E: case 0x8F: burn(c, 2), expander(c, 2, op); break;
        case 0x90: case 0x91: burn(c, 2), c->ext_w(REG(op & 1), R.a); break;
        case 0x93: burn(c, 2), R.irq_in_progress = 0, pull(c, true); break;
        case 0x95: burn(c, 1), R.psw ^= F_F0; break;
        case 0x96: burn(c, 2), jcc(c, R.a != 0); break;
        case 0x97: burn(c, 1), R.psw &= ~F_C; break;
        case 0x98: burn(c, 2), fetch(c); break; // ANL BUS,#n
        case 0x99: burn(c, 2), c->port_w(1, R.p1 &= fetch(c)); break;
        case 0x9A: burn(c, 2), c->port_w(2, R.p2 &= fetch(c)); break;
        case 0x9C: case 0x9D: case 0x9E: case 0x9F: burn(c, 2), expander(c, 3, op); break;
        case 0xA0: case 0xA1: burn(c, 1), RAM(REG(op & 1)) = R.a; break;
        case 0xA3: burn(c, 2), R.a = c->rom[((R.pc & 0xF00) | R.a) & 0xFFF]; break;
        case 0xA5: burn(c, 1), R.f1 = 0; break;
        case 0xA7: burn(c, 1), R.psw ^= F_C; break;
        case 0xB0: case 0xB1: burn(c, 2), RAM(REG(op & 1)) = fetch(c); break;
        case 0xB3: burn(c, 2), R.pc &= 0xF00, R.pc |= c->rom[(R.pc | R.a) & 0xFFF]; break;
        case 0xB5: burn(c, 1), R.f1 = !R.f1; break;
        case 0xB6: burn(c, 2), jcc(c, R.psw & F_F0); break;
        case 0xC5: burn(c, 1), R.psw &= ~F_BS; break;
        case 0xC6: burn(c, 2), jcc(c, R.a == 0); break;
        case 0xC7: burn(c, 1), R.a = R.psw | 0x08; break;
        case 0xD0: case 0xD1: burn(c, 1), R.a ^= RAM(REG(op & 1)); break;
        case 0xD3: burn(c, 2), R.a ^= fetch(c); break;
        case 0xD5: burn(c, 1), R.psw |= F_BS; break;
        case 0xD7: burn(c, 1), R.psw = R.a & ~0x08; break;
        case 0xE3: burn(c, 2), R.a = c->rom[0x300 | R.a]; break;
        case 0xE5: burn(c, 1), R.a11 = 0; break;
        case 0xE6: burn(c, 2), jcc(c, !(R.psw & F_C)); break;
        case 0xE7: burn(c, 1), R.a = R.a << 1 | R.a >> 7; break;
        case 0xF0: case 0xF1: burn(c, 1), R.a = RAM(REG(op & 1)); break;
        case 0xF5: burn(c, 1), R.a11 = 0x800; break;
        case 0xF6: burn(c, 2), jcc(c, R.psw & F_C); break;
        case 0xF7: burn(c, 1), t = R.a >> 7, R.a = R.a << 1 | R.psw >> 7, R.psw = (R.psw & ~F_C) | t << 7; break;
        default: burn(c, 1); break; // NOP, ENT0 CLK and the unused codes
        }
    }
}
