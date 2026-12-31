// Z80 CPU core for the arcade boards.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0-or-later (see COPYING in the repository root).
//
// Written for speed on the ESP32-S3: paged memory so that ROM and RAM never go through a function call,
// and flags kept as one byte with lookup tables.
// Sources: Zilog Z80 CPU User Manual (UM0080), Sean Young's "The Undocumented Z80 Documented".
// tools/tests/arcade checks it with ZEXALL and, instruction by instruction, against superzazu/z80 (MIT).
//
// SMS Plus uses it too: smsplus/cpu/z80_gpl.c defines Z80_GUEST and the hooks below, then includes this file.
#include <string.h>
#ifndef Z80_GUEST
#include "arcade.h"
#include "z80.h"
#define Z80_TABLES
#define Z80_RUN void ARC_HOT z80_run         // How the main loop is declared
#define Z80_IN(c, port, n) (c)->in(port)     // n: cycles of this instruction not yet in r.cycles at that moment.
#define Z80_OUT(c, port, v, n) (c)->out(port, v) // The boards do not look at them.
#define Z80_IRQ_ACK(c) if ((c)->irq_ack) (c)->r.irq_vector = (c)->irq_ack()
#define Z80_RETI(c) ((c)->reti ? (c)->reti() : (void)0)
#define Z80_IRQ_REFRESH 1                    // Taking an interrupt counts one refresh cycle in R
#define Z80_EXTRA_XYH 0                      // Added to the 4 cycles of instructions on the halves of IX and IY
#define Z80_EXTRA_INI 0                      // Added to the 16 cycles of INI and its relatives
#define Z80_IRQ_STOPS 0                      // 1: leave when an interrupt itself uses up the slice
#endif

#ifndef Z80_CB_CODE
#define Z80_CB_CODE
#endif
#ifndef Z80_COLD
#define Z80_COLD
#endif
#ifndef Z80_BEGIN
#define Z80_BEGIN(c, code) // Called with the first byte of every instruction
#endif
#ifndef Z80_ED_UNDEFINED
#define Z80_ED_UNDEFINED(c, code) // Called for ED followed by a byte that means nothing: a machine can hang a trap there
#endif

#define CF 0x01
#define NF 0x02
#define PF 0x04
#define XF 0x08
#define HF 0x10
#define YF 0x20
#define ZF 0x40
#define SF 0x80

#ifndef Z80_TABLES
#define Z80_TABLES static // "extern" in a guest that lives in the same program as the arcade: fast RAM is short
#endif
#define SZ z80_flags_sz
#define SZP z80_flags_szp
Z80_TABLES uint8_t SZ[256];  // Sign, zero and the two undocumented bits
Z80_TABLES uint8_t SZP[256]; // The same with parity

#define A  c->r.af.b.h
#define F  c->r.af.b.l
#define B  c->r.bc.b.h
#define C  c->r.bc.b.l
#define D  c->r.de.b.h
#define E  c->r.de.b.l
#define H  c->r.hl.b.h
#define L  c->r.hl.b.l
#define AF c->r.af.w
#define BC c->r.bc.w
#define DE c->r.de.w
#define HL c->r.hl.w
#define SP c->r.sp.w
#define PC c->r.pc.w
#define WZ c->r.wz.w

#define INLINE static inline __attribute__((always_inline))

#ifndef Z80_GUEST // A guest brings its own rm() and wm()
INLINE uint8_t rm(z80_t *c, uint16_t a)
{
    const uint8_t *p = c->rd[a >> Z80_PAGE_BITS];
    return p ? p[a & ((1 << Z80_PAGE_BITS) - 1)] : c->read(a);
}

INLINE void wm(z80_t *c, uint16_t a, uint8_t v)
{
    uint8_t *p = c->wr[a >> Z80_PAGE_BITS];
    if (p)
        p[a & ((1 << Z80_PAGE_BITS) - 1)] = v;
    else
        c->write(a, v);
}
#endif

INLINE uint8_t fetch(z80_t *c) { return rm(c, PC++); }
INLINE uint16_t fetch16(z80_t *c)
{
    uint8_t l = fetch(c);
    return l | (fetch(c) << 8);
}
INLINE uint16_t rm16(z80_t *c, uint16_t a) { return rm(c, a) | (rm(c, a + 1) << 8); }
INLINE void wm16(z80_t *c, uint16_t a, uint16_t v) { wm(c, a, v), wm(c, a + 1, v >> 8); }
INLINE void push(z80_t *c, uint16_t v)
{
    wm(c, --SP, v >> 8);
    wm(c, --SP, v);
}
INLINE uint16_t pop(z80_t *c)
{
    uint8_t l = rm(c, SP++);
    return l | (rm(c, SP++) << 8);
}

INLINE void add8(z80_t *c, uint8_t v, int carry)
{
    unsigned r = A + v + carry;
    F = SZ[r & 0xFF] | (r >> 8) | ((A ^ v ^ r) & HF) | (((A ^ v ^ 0x80) & (v ^ r) & 0x80) >> 5);
    A = r;
}
INLINE void sub8(z80_t *c, uint8_t v, int carry)
{
    unsigned r = A - v - carry;
    F = SZ[r & 0xFF] | ((r >> 8) & CF) | NF | ((A ^ v ^ r) & HF) | (((A ^ v) & (A ^ r) & 0x80) >> 5);
    A = r;
}
INLINE void cp8(z80_t *c, uint8_t v)
{
    unsigned r = A - v;
    F = (SZ[r & 0xFF] & (SF | ZF)) | (v & (XF | YF)) | ((r >> 8) & CF) | NF | ((A ^ v ^ r) & HF) |
        (((A ^ v) & (A ^ r) & 0x80) >> 5);
}
INLINE void and8(z80_t *c, uint8_t v) { A &= v, F = SZP[A] | HF; }
INLINE void xor8(z80_t *c, uint8_t v) { A ^= v, F = SZP[A]; }
INLINE void or8(z80_t *c, uint8_t v) { A |= v, F = SZP[A]; }
INLINE void alu(z80_t *c, int op, uint8_t v)
{
    switch (op & 7)
    {
    case 0: add8(c, v, 0); break;
    case 1: add8(c, v, F & CF); break;
    case 2: sub8(c, v, 0); break;
    case 3: sub8(c, v, F & CF); break;
    case 4: and8(c, v); break;
    case 5: xor8(c, v); break;
    case 6: or8(c, v); break;
    case 7: cp8(c, v); break;
    }
}
INLINE uint8_t inc8(z80_t *c, uint8_t v)
{
    v++;
    F = (F & CF) | SZ[v] | ((v & 0x0F) ? 0 : HF) | (v == 0x80 ? PF : 0);
    return v;
}
INLINE uint8_t dec8(z80_t *c, uint8_t v)
{
    v--;
    F = (F & CF) | SZ[v] | NF | ((v & 0x0F) == 0x0F ? HF : 0) | (v == 0x7F ? PF : 0);
    return v;
}
INLINE void add16(z80_t *c, uint16_t *d, uint16_t v)
{
    unsigned r = *d + v;
    WZ = *d + 1;
    F = (F & (SF | ZF | PF)) | ((r >> 16) & CF) | (((*d ^ v ^ r) >> 8) & HF) | ((r >> 8) & (XF | YF));
    *d = r;
}

INLINE void jr(z80_t *c)
{
    int8_t d = fetch(c);
    PC += d;
    WZ = PC;
}
INLINE void rst(z80_t *c, uint16_t a)
{
    push(c, PC);
    PC = WZ = a;
}
INLINE bool cond(z80_t *c, int n)
{
    static const uint8_t mask[4] = {ZF, CF, PF, SF};
    return !(F & mask[n >> 1]) == !(n & 1);
}

static void daa(z80_t *c)
{
    uint8_t a = A, fix = 0, carry = F & CF;
    if ((F & HF) || (a & 0x0F) > 9)
        fix = 6;
    if (carry || a > 0x99)
        fix |= 0x60, carry = CF;
    a = (F & NF) ? A - fix : A + fix;
    F = SZP[a] | carry | (F & NF) | ((A ^ a) & HF);
    A = a;
}

// CB group on a value: rotates, shifts, RES and SET. BIT is handled by the callers.
static uint8_t cbop(z80_t *c, uint8_t op, uint8_t v)
{
    uint8_t cy;
    if (op >= 0xC0)
        return v | (1 << ((op >> 3) & 7));
    if (op >= 0x80)
        return v & ~(1 << ((op >> 3) & 7));
    switch (op >> 3)
    {
    case 0: cy = v >> 7, v = (v << 1) | cy; break;          // RLC
    case 1: cy = v & 1, v = (v >> 1) | (cy << 7); break;    // RRC
    case 2: cy = v >> 7, v = (v << 1) | (F & CF); break;    // RL
    case 3: cy = v & 1, v = (v >> 1) | (F << 7); break;     // RR
    case 4: cy = v >> 7, v = v << 1; break;                 // SLA
    case 5: cy = v & 1, v = (v >> 1) | (v & 0x80); break;   // SRA
    case 6: cy = v >> 7, v = (v << 1) | 1; break;           // SLL (undocumented)
    default: cy = v & 1, v = v >> 1; break;                 // SRL
    }
    F = SZP[v] | cy;
    return v;
}

// B C D E H L - A, by opcode field
INLINE uint8_t *reg(z80_t *c, int n)
{
    switch (n & 7)
    {
    case 0: return &B;
    case 1: return &C;
    case 2: return &D;
    case 3: return &E;
    case 4: return &H;
    case 5: return &L;
    default: return &A;
    }
}

INLINE void bit(z80_t *c, uint8_t op, uint8_t v, uint8_t xy)
{
    uint8_t r = v & (1 << ((op >> 3) & 7));
    F = (F & CF) | HF | (r ? (r & SF) : (ZF | PF)) | (xy & (XF | YF));
}

Z80_CB_CODE static void exec_cb(z80_t *c)
{
    uint8_t op = fetch(c);
    c->r.r++;
    if ((op & 7) == 6)
    {
        uint8_t v = rm(c, HL);
        if ((op >> 6) == 1)
        {
            bit(c, op, v, WZ >> 8);
            c->r.cycles -= 12;
            return;
        }
        wm(c, HL, cbop(c, op, v));
        c->r.cycles -= 15;
        return;
    }
    uint8_t *p = reg(c, op);
    if ((op >> 6) == 1)
        bit(c, op, *p, *p);
    else
        *p = cbop(c, op, *p);
    c->r.cycles -= 8;
}

INLINE void ldx(z80_t *c, int d)
{
    uint8_t v = rm(c, HL);
    wm(c, DE, v);
    HL += d, DE += d, BC--;
    v += A;
    F = (F & (SF | ZF | CF)) | (BC ? PF : 0) | (v & XF) | ((v << 4) & YF);
}
INLINE void cpx(z80_t *c, int d)
{
    uint8_t v = rm(c, HL), r = A - v, h = (A ^ v ^ r) & HF;
    HL += d, BC--, WZ += d;
    F = (F & CF) | (SZ[r] & (SF | ZF)) | NF | h | (BC ? PF : 0);
    r -= h >> 4;
    F |= (r & XF) | ((r << 4) & YF);
}
INLINE void iox(z80_t *c, uint8_t v, unsigned k)
{
    F = SZ[B] | (k > 255 ? (HF | CF) : 0) | (SZP[(k & 7) ^ B] & PF) | ((v >> 6) & NF);
}
INLINE void inx(z80_t *c, int d)
{
    uint8_t v = Z80_IN(c, BC, 0);
    c->r.cycles -= Z80_EXTRA_INI;
    WZ = BC + d;
    B--;
    wm(c, HL, v);
    HL += d;
    iox(c, v, v + ((C + d) & 0xFF));
}
INLINE void outx(z80_t *c, int d)
{
    uint8_t v = rm(c, HL);
    B--;
    WZ = BC + d;
    Z80_OUT(c, BC, v, 0);
    HL += d;
    iox(c, v, v + L);
}

static void exec_ed(z80_t *c)
{
    uint8_t op = fetch(c);
    c->r.r++;
    if (op >= 0x40 && op < 0x80)
    {
        uint16_t *rp = (op & 0x30) == 0x00 ? &BC : (op & 0x30) == 0x10 ? &DE : (op & 0x30) == 0x20 ? &HL : &SP;
        switch (op & 0x0F)
        {
        case 0x0: case 0x8: // IN r,(C)
        {
            uint8_t v = Z80_IN(c, BC, 12);
            WZ = BC + 1;
            F = (F & CF) | SZP[v];
            if (((op >> 3) & 7) != 6)
                *reg(c, op >> 3) = v;
            c->r.cycles -= 12;
            return;
        }
        case 0x1: case 0x9: // OUT (C),r
            Z80_OUT(c, BC, ((op >> 3) & 7) == 6 ? 0 : *reg(c, op >> 3), 12);
            WZ = BC + 1;
            c->r.cycles -= 12;
            return;
        case 0x2: case 0xA: // SBC / ADC HL,rr
        {
            unsigned h = HL, v = *rp, r;
            WZ = h + 1;
            if (op & 8)
            {
                r = h + v + (F & CF);
                F = (((h ^ v ^ 0x8000) & (v ^ r) & 0x8000) >> 13);
            }
            else
            {
                r = h - v - (F & CF);
                F = NF | (((h ^ v) & (h ^ r) & 0x8000) >> 13);
            }
            F |= ((r >> 16) & CF) | (((h ^ v ^ r) >> 8) & HF) | ((r >> 8) & (SF | XF | YF)) | ((r & 0xFFFF) ? 0 : ZF);
            HL = r;
            c->r.cycles -= 15;
            return;
        }
        case 0x3: // LD (nn),rr
            WZ = fetch16(c);
            wm16(c, WZ++, *rp);
            c->r.cycles -= 20;
            return;
        case 0xB: // LD rr,(nn)
            WZ = fetch16(c);
            *rp = rm16(c, WZ++);
            c->r.cycles -= 20;
            return;
        case 0x4: case 0xC: // NEG
        {
            uint8_t v = A;
            A = 0;
            sub8(c, v, 0);
            c->r.cycles -= 8;
            return;
        }
        case 0x5: case 0xD: // RETN / RETI
            c->r.iff1 = c->r.iff2;
            PC = WZ = pop(c);
            if (op == 0x4D) // Zilog's peripheral chips watch for this one to end their interrupt
                Z80_RETI(c);
            c->r.cycles -= 14;
            return;
        case 0x6: case 0xE: // IM
        {
            static const uint8_t im[4] = {0, 0, 1, 2};
            c->r.im = im[(op >> 3) & 3];
            c->r.cycles -= 8;
            return;
        }
        default:
            switch (op)
            {
            case 0x47: c->r.i = A; c->r.cycles -= 9; return;
            case 0x4F: c->r.r = A, c->r.r7 = A & 0x80; c->r.cycles -= 9; return;
            case 0x57: A = c->r.i; goto ldair;
            case 0x5F: A = (c->r.r & 0x7F) | c->r.r7;
            ldair:
                F = (F & CF) | SZ[A] | (c->r.iff2 ? PF : 0);
                c->r.cycles -= 9;
                return;
            case 0x67: // RRD
            {
                uint8_t v = rm(c, HL);
                WZ = HL + 1;
                wm(c, HL, (v >> 4) | (A << 4));
                A = (A & 0xF0) | (v & 0x0F);
                F = (F & CF) | SZP[A];
                c->r.cycles -= 18;
                return;
            }
            case 0x6F: // RLD
            {
                uint8_t v = rm(c, HL);
                WZ = HL + 1;
                wm(c, HL, (v << 4) | (A & 0x0F));
                A = (A & 0xF0) | (v >> 4);
                F = (F & CF) | SZP[A];
                c->r.cycles -= 18;
                return;
            }
            }
            c->r.cycles -= 8;
            return;
        }
    }

    c->r.cycles -= 16;
    switch (op)
    {
    case 0xA0: ldx(c, 1); return;
    case 0xA8: ldx(c, -1); return;
    case 0xA1: cpx(c, 1); return;
    case 0xA9: cpx(c, -1); return;
    case 0xA2: inx(c, 1); return;
    case 0xAA: inx(c, -1); return;
    case 0xA3: outx(c, 1); return;
    case 0xAB: outx(c, -1); return;
    case 0xB0: ldx(c, 1); if (BC) goto repeat_wz; return;
    case 0xB8: ldx(c, -1); if (BC) goto repeat_wz; return;
    case 0xB1: cpx(c, 1); if (BC && !(F & ZF)) goto repeat_wz; return;
    case 0xB9: cpx(c, -1); if (BC && !(F & ZF)) goto repeat_wz; return;
    case 0xB2: inx(c, 1); if (B) goto repeat; return;
    case 0xBA: inx(c, -1); if (B) goto repeat; return;
    case 0xB3: outx(c, 1); if (B) goto repeat; return;
    case 0xBB: outx(c, -1); if (B) goto repeat; return;
    }
    c->r.cycles += 8; // Undefined: 8-cycle NOP
    Z80_ED_UNDEFINED(c, op);
    return;
repeat_wz:
    WZ = PC - 1;
repeat:
    PC -= 2;
    c->r.cycles -= 5;
}

// DD and FD: HL becomes IX or IY, (HL) becomes (IX+d) or (IY+d).
// Returns false when the prefix has no effect on this opcode; the caller then runs it as it stands.
static bool exec_xy(z80_t *c, z80_pair_t *xy, uint8_t op)
{
#define EA() (WZ = xy->w + (int8_t)fetch(c))
    switch (op)
    {
    case 0x09: add16(c, &xy->w, BC); c->r.cycles -= 11; return true;
    case 0x19: add16(c, &xy->w, DE); c->r.cycles -= 11; return true;
    case 0x29: add16(c, &xy->w, xy->w); c->r.cycles -= 11; return true;
    case 0x39: add16(c, &xy->w, SP); c->r.cycles -= 11; return true;
    case 0x21: xy->w = fetch16(c); c->r.cycles -= 10; return true;
    case 0x22: WZ = fetch16(c); wm16(c, WZ++, xy->w); c->r.cycles -= 16; return true;
    case 0x2A: WZ = fetch16(c); xy->w = rm16(c, WZ++); c->r.cycles -= 16; return true;
    case 0x23: xy->w++; c->r.cycles -= 6; return true;
    case 0x2B: xy->w--; c->r.cycles -= 6; return true;
    case 0x24: xy->b.h = inc8(c, xy->b.h); c->r.cycles -= 4 + Z80_EXTRA_XYH; return true;
    case 0x25: xy->b.h = dec8(c, xy->b.h); c->r.cycles -= 4 + Z80_EXTRA_XYH; return true;
    case 0x26: xy->b.h = fetch(c); c->r.cycles -= 7 + Z80_EXTRA_XYH; return true;
    case 0x2C: xy->b.l = inc8(c, xy->b.l); c->r.cycles -= 4 + Z80_EXTRA_XYH; return true;
    case 0x2D: xy->b.l = dec8(c, xy->b.l); c->r.cycles -= 4 + Z80_EXTRA_XYH; return true;
    case 0x2E: xy->b.l = fetch(c); c->r.cycles -= 7 + Z80_EXTRA_XYH; return true;
    case 0x34: EA(); wm(c, WZ, inc8(c, rm(c, WZ))); c->r.cycles -= 19; return true;
    case 0x35: EA(); wm(c, WZ, dec8(c, rm(c, WZ))); c->r.cycles -= 19; return true;
    case 0x36: EA(); { uint8_t n = fetch(c); wm(c, WZ, n); } c->r.cycles -= 15; return true;
    case 0xE1: xy->w = pop(c); c->r.cycles -= 10; return true;
    case 0xE3: WZ = rm16(c, SP); wm16(c, SP, xy->w); xy->w = WZ; c->r.cycles -= 19; return true;
    case 0xE5: push(c, xy->w); c->r.cycles -= 11; return true;
    case 0xE9: PC = xy->w; c->r.cycles -= 4; return true;
    case 0xF9: SP = xy->w; c->r.cycles -= 6; return true;
    case 0xCB:
    {
        EA();
        op = fetch(c);
        uint8_t v = rm(c, WZ);
        if ((op >> 6) == 1)
        {
            bit(c, op, v, WZ >> 8);
            c->r.cycles -= 16;
            return true;
        }
        v = cbop(c, op, v);
        wm(c, WZ, v);
        if ((op & 7) != 6)
            *reg(c, op) = v;
        c->r.cycles -= 19;
        return true;
    }
    }
    if (op >= 0x40 && op < 0x80 && op != 0x76)
    {
        int s = op & 7, d = (op >> 3) & 7;
        if (s == 6)
            EA(), *reg(c, d) = rm(c, WZ), c->r.cycles -= 15;
        else if (d == 6)
            EA(), wm(c, WZ, *reg(c, s)), c->r.cycles -= 15;
        else if (Z80_EXTRA_XYH && (s >> 1) != 2 && (d >> 1) != 2)
            return false; // Neither H nor L in it
        else
        {
            uint8_t v = s == 4 ? xy->b.h : s == 5 ? xy->b.l : *reg(c, s);
            if (d == 4)
                xy->b.h = v;
            else if (d == 5)
                xy->b.l = v;
            else
                *reg(c, d) = v;
            c->r.cycles -= 4 + Z80_EXTRA_XYH;
        }
        return true;
    }
    if (op >= 0x80 && op < 0xC0 && (op & 7) >= 4 && (op & 7) <= 6)
    {
        if ((op & 7) == 6)
            EA(), alu(c, op >> 3, rm(c, WZ)), c->r.cycles -= 15;
        else
            alu(c, op >> 3, (op & 7) == 4 ? xy->b.h : xy->b.l), c->r.cycles -= 4 + Z80_EXTRA_XYH;
        return true;
    }
    return false;
#undef EA
}

Z80_COLD static void interrupt(z80_t *c)
{
    if (c->r.nmi_pending)
    {
        c->r.nmi_pending = 0;
        c->r.halted = 0;
        c->r.iff1 = 0;
        c->r.r += Z80_IRQ_REFRESH;
        rst(c, 0x66);
        c->r.cycles -= 11;
        return;
    }
    if (!c->r.irq_line || !c->r.iff1)
        return;
    c->r.halted = 0;
    c->r.iff1 = c->r.iff2 = 0;
    c->r.r += Z80_IRQ_REFRESH;
    if (c->r.irq_hold)
        c->r.irq_line = c->r.irq_hold = 0;
    Z80_IRQ_ACK(c);
    if (c->r.im == 2)
    {
        push(c, PC);
        PC = WZ = rm16(c, (c->r.i << 8) | c->r.irq_vector);
        c->r.cycles -= 19;
    }
    else
    {
        // Mode 0 boards put an RST on the bus; mode 1 is always RST 38h
        rst(c, c->r.im == 1 ? 0x38 : (c->r.irq_vector & 0x38));
        c->r.cycles -= 13;
    }
}

#define LDROW(base, dst)                                                         \
    case base + 0: dst = B; T(4); break;                                         \
    case base + 1: dst = C; T(4); break;                                         \
    case base + 2: dst = D; T(4); break;                                         \
    case base + 3: dst = E; T(4); break;                                         \
    case base + 4: dst = H; T(4); break;                                         \
    case base + 5: dst = L; T(4); break;                                         \
    case base + 6: dst = rm(c, HL); T(7); break;                                 \
    case base + 7: dst = A; T(4); break;
#define ALUROW(base, fn, ...)                                                    \
    case base + 0: fn(c, B __VA_ARGS__); T(4); break;                            \
    case base + 1: fn(c, C __VA_ARGS__); T(4); break;                            \
    case base + 2: fn(c, D __VA_ARGS__); T(4); break;                            \
    case base + 3: fn(c, E __VA_ARGS__); T(4); break;                            \
    case base + 4: fn(c, H __VA_ARGS__); T(4); break;                            \
    case base + 5: fn(c, L __VA_ARGS__); T(4); break;                            \
    case base + 6: fn(c, rm(c, HL) __VA_ARGS__); T(7); break;                    \
    case base + 7: fn(c, A __VA_ARGS__); T(4); break;                            \
    case base + 0x46: fn(c, fetch(c) __VA_ARGS__); T(7); break;
#define COMMA ,
#define T(n) c->r.cycles -= (n)

Z80_RUN(z80_t *c, int cycles)
{
    c->r.cycles += cycles;
    while (c->r.cycles > 0)
    {
        if (__builtin_expect(c->r.nmi_pending | c->r.irq_line, 0))
        {
            if (!c->r.after_ei)
                interrupt(c);
#if Z80_IRQ_STOPS
            if (c->r.cycles <= 0)
            {
                c->r.after_ei = 0;
                break;
            }
#endif
        }
        c->r.after_ei = 0;
        if (c->r.halted)
        {
            // Nothing can change until the next interrupt, which only arrives between slices
            int n = (c->r.cycles + 3) >> 2;
            c->r.r += n;
            c->r.cycles -= n << 2;
            break;
        }
        uint8_t op = fetch(c);
        Z80_BEGIN(c, op);
        c->r.r++;
    dispatch:
        switch (op)
        {
        case 0x00: T(4); break;
        case 0x01: BC = fetch16(c); T(10); break;
        case 0x11: DE = fetch16(c); T(10); break;
        case 0x21: HL = fetch16(c); T(10); break;
        case 0x31: SP = fetch16(c); T(10); break;
        case 0x02: wm(c, BC, A); WZ = ((BC + 1) & 0xFF) | (A << 8); T(7); break;
        case 0x12: wm(c, DE, A); WZ = ((DE + 1) & 0xFF) | (A << 8); T(7); break;
        case 0x0A: A = rm(c, BC); WZ = BC + 1; T(7); break;
        case 0x1A: A = rm(c, DE); WZ = DE + 1; T(7); break;
        case 0x22: WZ = fetch16(c); wm16(c, WZ++, HL); T(16); break;
        case 0x2A: WZ = fetch16(c); HL = rm16(c, WZ++); T(16); break;
        case 0x32: { uint16_t a = fetch16(c); wm(c, a, A); WZ = ((a + 1) & 0xFF) | (A << 8); } T(13); break;
        case 0x3A: { uint16_t a = fetch16(c); A = rm(c, a); WZ = a + 1; } T(13); break;
        case 0x03: BC++; T(6); break;
        case 0x13: DE++; T(6); break;
        case 0x23: HL++; T(6); break;
        case 0x33: SP++; T(6); break;
        case 0x0B: BC--; T(6); break;
        case 0x1B: DE--; T(6); break;
        case 0x2B: HL--; T(6); break;
        case 0x3B: SP--; T(6); break;
        case 0x04: B = inc8(c, B); T(4); break;
        case 0x0C: C = inc8(c, C); T(4); break;
        case 0x14: D = inc8(c, D); T(4); break;
        case 0x1C: E = inc8(c, E); T(4); break;
        case 0x24: H = inc8(c, H); T(4); break;
        case 0x2C: L = inc8(c, L); T(4); break;
        case 0x34: wm(c, HL, inc8(c, rm(c, HL))); T(11); break;
        case 0x3C: A = inc8(c, A); T(4); break;
        case 0x05: B = dec8(c, B); T(4); break;
        case 0x0D: C = dec8(c, C); T(4); break;
        case 0x15: D = dec8(c, D); T(4); break;
        case 0x1D: E = dec8(c, E); T(4); break;
        case 0x25: H = dec8(c, H); T(4); break;
        case 0x2D: L = dec8(c, L); T(4); break;
        case 0x35: wm(c, HL, dec8(c, rm(c, HL))); T(11); break;
        case 0x3D: A = dec8(c, A); T(4); break;
        case 0x06: B = fetch(c); T(7); break;
        case 0x0E: C = fetch(c); T(7); break;
        case 0x16: D = fetch(c); T(7); break;
        case 0x1E: E = fetch(c); T(7); break;
        case 0x26: H = fetch(c); T(7); break;
        case 0x2E: L = fetch(c); T(7); break;
        case 0x36: { uint8_t n = fetch(c); wm(c, HL, n); } T(10); break;
        case 0x3E: A = fetch(c); T(7); break;
        case 0x07: A = (A << 1) | (A >> 7); F = (F & (SF | ZF | PF)) | (A & (XF | YF | CF)); T(4); break;
        case 0x0F: { uint8_t cy = A & 1; A = (A >> 1) | (cy << 7); F = (F & (SF | ZF | PF)) | (A & (XF | YF)) | cy; } T(4); break;
        case 0x17: { uint8_t cy = A >> 7; A = (A << 1) | (F & CF); F = (F & (SF | ZF | PF)) | (A & (XF | YF)) | cy; } T(4); break;
        case 0x1F: { uint8_t cy = A & 1; A = (A >> 1) | (F << 7); F = (F & (SF | ZF | PF)) | (A & (XF | YF)) | cy; } T(4); break;
        case 0x08: { uint16_t t = AF; AF = c->r.af2.w; c->r.af2.w = t; } T(4); break;
        case 0x09: add16(c, &HL, BC); T(11); break;
        case 0x19: add16(c, &HL, DE); T(11); break;
        case 0x29: add16(c, &HL, HL); T(11); break;
        case 0x39: add16(c, &HL, SP); T(11); break;
        case 0x10: if (--B) { jr(c); T(13); } else { PC++; T(8); } break;
        case 0x18: jr(c); T(12); break;
        case 0x20: if (!(F & ZF)) { jr(c); T(12); } else { PC++; T(7); } break;
        case 0x28: if (F & ZF) { jr(c); T(12); } else { PC++; T(7); } break;
        case 0x30: if (!(F & CF)) { jr(c); T(12); } else { PC++; T(7); } break;
        case 0x38: if (F & CF) { jr(c); T(12); } else { PC++; T(7); } break;
        case 0x27: daa(c); T(4); break;
        case 0x2F: A = ~A; F = (F & (SF | ZF | PF | CF)) | HF | NF | (A & (XF | YF)); T(4); break;
        case 0x37: F = (F & (SF | ZF | PF)) | CF | (A & (XF | YF)); T(4); break;
        case 0x3F: F = ((F & (SF | ZF | PF | CF)) | ((F & CF) << 4) | (A & (XF | YF))) ^ CF; T(4); break;

        LDROW(0x40, B)
        LDROW(0x48, C)
        LDROW(0x50, D)
        LDROW(0x58, E)
        LDROW(0x60, H)
        LDROW(0x68, L)
        LDROW(0x78, A)
        case 0x70: wm(c, HL, B); T(7); break;
        case 0x71: wm(c, HL, C); T(7); break;
        case 0x72: wm(c, HL, D); T(7); break;
        case 0x73: wm(c, HL, E); T(7); break;
        case 0x74: wm(c, HL, H); T(7); break;
        case 0x75: wm(c, HL, L); T(7); break;
        case 0x76: c->r.halted = 1; T(4); break;
        case 0x77: wm(c, HL, A); T(7); break;

        ALUROW(0x80, add8, COMMA 0)
        ALUROW(0x88, add8, COMMA F & CF)
        ALUROW(0x90, sub8, COMMA 0)
        ALUROW(0x98, sub8, COMMA F & CF)
        ALUROW(0xA0, and8)
        ALUROW(0xA8, xor8)
        ALUROW(0xB0, or8)
        ALUROW(0xB8, cp8)

        case 0xC0: case 0xC8: case 0xD0: case 0xD8: case 0xE0: case 0xE8: case 0xF0: case 0xF8:
            if (cond(c, (op >> 3) & 7)) { PC = WZ = pop(c); T(11); } else T(5);
            break;
        case 0xC2: case 0xCA: case 0xD2: case 0xDA: case 0xE2: case 0xEA: case 0xF2: case 0xFA:
            WZ = fetch16(c);
            if (cond(c, (op >> 3) & 7)) PC = WZ;
            T(10);
            break;
        case 0xC4: case 0xCC: case 0xD4: case 0xDC: case 0xE4: case 0xEC: case 0xF4: case 0xFC:
            WZ = fetch16(c);
            if (cond(c, (op >> 3) & 7)) { push(c, PC); PC = WZ; T(17); } else T(10);
            break;
        case 0xC7: case 0xCF: case 0xD7: case 0xDF: case 0xE7: case 0xEF: case 0xF7: case 0xFF:
            rst(c, op & 0x38); T(11); break;
        case 0xC1: BC = pop(c); T(10); break;
        case 0xD1: DE = pop(c); T(10); break;
        case 0xE1: HL = pop(c); T(10); break;
        case 0xF1: AF = pop(c); T(10); break;
        case 0xC5: push(c, BC); T(11); break;
        case 0xD5: push(c, DE); T(11); break;
        case 0xE5: push(c, HL); T(11); break;
        case 0xF5: push(c, AF); T(11); break;
        case 0xC3: PC = WZ = fetch16(c); T(10); break;
        case 0xC9: PC = WZ = pop(c); T(10); break;
        case 0xCD: WZ = fetch16(c); push(c, PC); PC = WZ; T(17); break;
        case 0xD3: { uint8_t n = fetch(c); Z80_OUT(c, n | (A << 8), A, 11); WZ = ((n + 1) & 0xFF) | (A << 8); } T(11); break;
        case 0xDB: { uint16_t p = fetch(c) | (A << 8); A = Z80_IN(c, p, 11); WZ = p + 1; } T(11); break;
        case 0xD9:
        {
            uint16_t t;
            t = BC, BC = c->r.bc2.w, c->r.bc2.w = t;
            t = DE, DE = c->r.de2.w, c->r.de2.w = t;
            t = HL, HL = c->r.hl2.w, c->r.hl2.w = t;
            T(4);
            break;
        }
        case 0xE3: WZ = rm16(c, SP); wm16(c, SP, HL); HL = WZ; T(19); break;
        case 0xE9: PC = HL; T(4); break;
        case 0xEB: { uint16_t t = DE; DE = HL; HL = t; } T(4); break;
        case 0xF3: c->r.iff1 = c->r.iff2 = 0; T(4); break;
        case 0xFB: c->r.iff1 = c->r.iff2 = c->r.after_ei = 1; T(4); break;
        case 0xF9: SP = HL; T(6); break;
        case 0xCB: exec_cb(c); break;
        case 0xED: exec_ed(c); break;
        case 0xDD:
        case 0xFD:
        {
            z80_pair_t *xy = op == 0xDD ? &c->r.ix : &c->r.iy;
            T(4);
            op = fetch(c);
            c->r.r++;
            if (!exec_xy(c, xy, op))
                goto dispatch;
            break;
        }
        }
    }
}

static void make_tables(void)
{
    for (int i = 0; i < 256; i++)
    {
        SZ[i] = (i & (SF | YF | XF)) | (i ? 0 : ZF);
        SZP[i] = SZ[i] | (__builtin_parity(i) ? 0 : PF);
    }
}

#ifndef Z80_GUEST
static uint8_t no_read(uint16_t a) { return 0xFF; }
static void no_write(uint16_t a, uint8_t v) {}

void z80_init(z80_t *c)
{
    memset(c, 0, sizeof(*c));
    c->read = c->in = no_read;
    c->write = c->out = no_write;
    make_tables();
    z80_reset(c);
}

void z80_reset(z80_t *c)
{
    memset(&c->r, 0, sizeof(c->r));
    c->r.af.w = c->r.sp.w = 0xFFFF;
    c->r.irq_vector = 0xFF;
}

void z80_map(z80_t *c, uint16_t start, uint16_t end, const uint8_t *rd, uint8_t *wr)
{
    for (int p = start >> Z80_PAGE_BITS, i = 0; p <= end >> Z80_PAGE_BITS; p++, i++)
    {
        c->rd[p] = rd ? rd + (i << Z80_PAGE_BITS) : NULL;
        c->wr[p] = wr ? wr + (i << Z80_PAGE_BITS) : NULL;
    }
}
#endif
