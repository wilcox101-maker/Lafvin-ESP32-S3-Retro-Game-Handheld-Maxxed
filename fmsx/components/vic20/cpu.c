// The 6502. Every cycle of it is a memory access, and `now` moves with each, so the other chips see the right time.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include "internal.h"

#define INLINE static inline __attribute__((always_inline))
#define R vic.c
enum {CF = 1, ZF = 2, IF = 4, DF = 8, BF = 16, UF = 32, VF = 64, NF = 128};

INLINE uint8_t rd(uint16_t a)
{
    const uint8_t *p = vic.rd[a >> 10];
    R.now++;
    return p ? p[a & 0x3FF] : io_read(a);
}
INLINE void wr(uint16_t a, uint8_t v)
{
    uint8_t *p = vic.wr[a >> 10];
    R.now++;
    if (p)
        p[a & 0x3FF] = v;
    else
        io_write(a, v);
}
INLINE void idle(void) { R.now++; } // An access whose result nobody looks at
INLINE uint8_t fetch(void) { return rd(R.pc++); }
INLINE void push(uint8_t v) { wr(0x100 | R.s--, v); }
INLINE uint8_t pull(void) { return rd(0x100 | ++R.s); }
INLINE void nz(uint8_t v) { R.p = (R.p & ~(NF | ZF)) | (v & NF) | (v ? 0 : ZF); }

// ---- Addresses ----
INLINE uint16_t zp(void) { return fetch(); }
INLINE uint16_t zpi(uint8_t i) { uint8_t a = fetch(); idle(); return (uint8_t)(a + i); }
INLINE uint16_t absolute(void) { uint8_t l = fetch(); return l | fetch() << 8; }
INLINE uint16_t indexed(uint16_t base, uint8_t i, bool always)
{
    uint16_t a = base + i;
    if (always || ((a ^ base) & 0xFF00))
        idle();
    return a;
}
INLINE uint16_t indx(void) { uint8_t z = fetch() + R.x; idle(); uint8_t l = rd(z); return l | rd((uint8_t)(z + 1)) << 8; }
INLINE uint16_t indy(bool always)
{
    uint8_t z = fetch(), l = rd(z);
    return indexed(l | rd((uint8_t)(z + 1)) << 8, R.y, always);
}

// ---- Arithmetic ----
static void adc(uint8_t v)
{
    unsigned c = R.p & CF, sum = R.a + v + c;
    if (R.p & DF)
    {
        unsigned l = (R.a & 15) + (v & 15) + c, h = (R.a >> 4) + (v >> 4);
        if (l > 9)
            l += 6;
        h += l > 15;
        R.p = (R.p & ~(NF | VF | ZF | CF)) | ((sum & 0xFF) ? 0 : ZF) | ((h << 4) & NF) | ((~(R.a ^ v) & (R.a ^ (h << 4)) & 0x80) >> 1);
        if (h > 9)
            h += 6;
        R.p |= h > 15;
        R.a = h << 4 | (l & 15);
        return;
    }
    R.p = (R.p & ~(VF | CF)) | (sum >> 8) | ((~(R.a ^ v) & (R.a ^ sum) & 0x80) >> 1);
    nz(R.a = sum);
}
static void sbc(uint8_t v)
{
    unsigned c = R.p & CF, d = R.a - v - 1 + c;
    if (R.p & DF)
    {
        int l = (R.a & 15) - (v & 15) - 1 + (int)c, h = (R.a >> 4) - (v >> 4);
        if (l < 0)
            l -= 6, h--;
        if (h < 0)
            h -= 6;
        R.p = (R.p & ~(VF | CF)) | (d < 0x100) | (((R.a ^ v) & (R.a ^ d) & 0x80) >> 1);
        nz(d);
        R.a = (h & 15) << 4 | (l & 15);
        return;
    }
    R.p = (R.p & ~(VF | CF)) | (d < 0x100) | (((R.a ^ v) & (R.a ^ d) & 0x80) >> 1);
    nz(R.a = d);
}
INLINE void cmp(uint8_t r, uint8_t v) { R.p = (R.p & ~CF) | (r >= v); nz(r - v); }
INLINE uint8_t asl(uint8_t v) { R.p = (R.p & ~CF) | v >> 7; v <<= 1; nz(v); return v; }
INLINE uint8_t lsr(uint8_t v) { R.p = (R.p & ~CF) | (v & 1); v >>= 1; nz(v); return v; }
INLINE uint8_t rol(uint8_t v) { uint8_t c = R.p & CF; R.p = (R.p & ~CF) | v >> 7; v = v << 1 | c; nz(v); return v; }
INLINE uint8_t ror(uint8_t v) { uint8_t c = R.p & CF; R.p = (R.p & ~CF) | (v & 1); v = v >> 1 | c << 7; nz(v); return v; }
INLINE uint8_t inc(uint8_t v) { nz(++v); return v; }
INLINE uint8_t dec(uint8_t v) { nz(--v); return v; }
INLINE void bit(uint8_t v) { R.p = (R.p & ~(NF | VF | ZF)) | (v & (NF | VF)) | ((v & R.a) ? 0 : ZF); }
INLINE void ora(uint8_t v) { nz(R.a |= v); }
INLINE void and_(uint8_t v) { nz(R.a &= v); }
INLINE void eor(uint8_t v) { nz(R.a ^= v); }
INLINE void lda(uint8_t v) { nz(R.a = v); }
// Pairs of the above that the chip does at once: not in its manual, but in some games
INLINE uint8_t slo(uint8_t v) { v = asl(v); ora(v); return v; }
INLINE uint8_t rla(uint8_t v) { v = rol(v); and_(v); return v; }
INLINE uint8_t sre(uint8_t v) { v = lsr(v); eor(v); return v; }
INLINE uint8_t rra(uint8_t v) { v = ror(v); adc(v); return v; }
INLINE uint8_t dcp(uint8_t v) { cmp(R.a, --v); return v; }
INLINE uint8_t isc(uint8_t v) { sbc(++v); return v; }
INLINE void lax(uint8_t v) { nz(R.a = R.x = v); }

INLINE void branch(bool taken)
{
    int8_t d = fetch();
    if (!taken)
        return;
    uint16_t to = R.pc + d;
    idle();
    if ((to ^ R.pc) & 0xFF00)
        idle();
    R.pc = to;
}

static void interrupt(uint16_t vector, uint8_t flags)
{
    push(R.pc >> 8), push(R.pc), push((R.p & ~BF) | UF | flags);
    R.p |= IF;
    uint8_t l = rd(vector);
    R.pc = l | rd(vector + 1) << 8;
}

void cpu_reset(void)
{
    R.a = R.x = R.y = 0, R.s = 0xFD, R.p = IF | UF, R.jammed = 0, R.nmi = 0;
    uint8_t l = rd(0xFFFC);
    R.pc = l | rd(0xFFFD) << 8;
}

#define MODIFY(address, op) do { uint16_t ea = address; uint8_t v = rd(ea); wr(ea, v); v = op(v); wr(ea, v); } while (0)
// The eight ways to read an operand, in the columns where nearly all of the 6502's instructions have them
#define READS(base, op)                                                 \
    case base + 0x01: op(rd(indx())); break;                            \
    case base + 0x05: op(rd(zp())); break;                              \
    case base + 0x09: op(fetch()); break;                               \
    case base + 0x0D: op(rd(absolute())); break;                        \
    case base + 0x11: op(rd(indy(false))); break;                       \
    case base + 0x15: op(rd(zpi(R.x))); break;                          \
    case base + 0x19: op(rd(indexed(absolute(), R.y, false))); break;   \
    case base + 0x1D: op(rd(indexed(absolute(), R.x, false))); break;
#define MODIFIES(base, op)                                              \
    case base + 0x06: MODIFY(zp(), op); break;                          \
    case base + 0x0E: MODIFY(absolute(), op); break;                    \
    case base + 0x16: MODIFY(zpi(R.x), op); break;                      \
    case base + 0x1E: MODIFY(indexed(absolute(), R.x, true), op); break;
#define PAIRS(base, op)                                                 \
    case base + 0x03: MODIFY(indx(), op); break;                        \
    case base + 0x07: MODIFY(zp(), op); break;                          \
    case base + 0x0F: MODIFY(absolute(), op); break;                    \
    case base + 0x13: MODIFY(indy(true), op); break;                    \
    case base + 0x17: MODIFY(zpi(R.x), op); break;                      \
    case base + 0x1B: MODIFY(indexed(absolute(), R.y, true), op); break; \
    case base + 0x1F: MODIFY(indexed(absolute(), R.x, true), op); break;
#define CMPA(v) cmp(R.a, v)

void cpu_run(int until)
{
    uint8_t before = R.p; // The interrupt flag as the last instruction saw it when it looked
    while (R.now < until)
    {
        if (R.now > vic.event)
            run_events();
        // The chip looks at its interrupt lines in the last but one cycle of an instruction
        if (R.nmi && R.nmi_from <= R.now - 2)
        {
            R.nmi = 0;
            idle(), idle();
            interrupt(0xFFFA, 0);
        }
        else if (!(before & IF) && R.via[1].irq && R.via[1].irq_from <= R.now - 2)
        {
            idle(), idle();
            interrupt(0xFFFE, 0);
        }
        if (R.jammed)
        {
            R.now = until;
            return;
        }
        uint8_t op = fetch();
        before = R.p;
    again:
        switch (op)
        {
        READS(0x00, ora) READS(0x20, and_) READS(0x40, eor) READS(0x60, adc)
        READS(0xA0, lda) READS(0xC0, CMPA) READS(0xE0, sbc)
        MODIFIES(0x00, asl) MODIFIES(0x20, rol) MODIFIES(0x40, lsr) MODIFIES(0x60, ror)
        MODIFIES(0xC0, dec) MODIFIES(0xE0, inc)
        PAIRS(0x00, slo) PAIRS(0x20, rla) PAIRS(0x40, sre) PAIRS(0x60, rra) PAIRS(0xC0, dcp) PAIRS(0xE0, isc)

        case 0x81: wr(indx(), R.a); break;
        case 0x85: wr(zp(), R.a); break;
        case 0x8D: wr(absolute(), R.a); break;
        case 0x91: wr(indy(true), R.a); break;
        case 0x95: wr(zpi(R.x), R.a); break;
        case 0x99: wr(indexed(absolute(), R.y, true), R.a); break;
        case 0x9D: wr(indexed(absolute(), R.x, true), R.a); break;
        case 0x86: wr(zp(), R.x); break;
        case 0x96: wr(zpi(R.y), R.x); break;
        case 0x8E: wr(absolute(), R.x); break;
        case 0x84: wr(zp(), R.y); break;
        case 0x94: wr(zpi(R.x), R.y); break;
        case 0x8C: wr(absolute(), R.y); break;
        case 0xA2: nz(R.x = fetch()); break;
        case 0xA6: nz(R.x = rd(zp())); break;
        case 0xB6: nz(R.x = rd(zpi(R.y))); break;
        case 0xAE: nz(R.x = rd(absolute())); break;
        case 0xBE: nz(R.x = rd(indexed(absolute(), R.y, false))); break;
        case 0xA0: nz(R.y = fetch()); break;
        case 0xA4: nz(R.y = rd(zp())); break;
        case 0xB4: nz(R.y = rd(zpi(R.x))); break;
        case 0xAC: nz(R.y = rd(absolute())); break;
        case 0xBC: nz(R.y = rd(indexed(absolute(), R.x, false))); break;
        case 0xE0: cmp(R.x, fetch()); break;
        case 0xE4: cmp(R.x, rd(zp())); break;
        case 0xEC: cmp(R.x, rd(absolute())); break;
        case 0xC0: cmp(R.y, fetch()); break;
        case 0xC4: cmp(R.y, rd(zp())); break;
        case 0xCC: cmp(R.y, rd(absolute())); break;
        case 0x24: bit(rd(zp())); break;
        case 0x2C: bit(rd(absolute())); break;

        case 0x0A: idle(); R.a = asl(R.a); break;
        case 0x2A: idle(); R.a = rol(R.a); break;
        case 0x4A: idle(); R.a = lsr(R.a); break;
        case 0x6A: idle(); R.a = ror(R.a); break;
        case 0xAA: idle(); nz(R.x = R.a); break;
        case 0x8A: idle(); nz(R.a = R.x); break;
        case 0xA8: idle(); nz(R.y = R.a); break;
        case 0x98: idle(); nz(R.a = R.y); break;
        case 0xBA: idle(); nz(R.x = R.s); break;
        case 0x9A: idle(); R.s = R.x; break;
        case 0xE8: idle(); nz(++R.x); break;
        case 0xC8: idle(); nz(++R.y); break;
        case 0xCA: idle(); nz(--R.x); break;
        case 0x88: idle(); nz(--R.y); break;
        case 0x18: idle(); R.p &= ~CF; break;
        case 0x38: idle(); R.p |= CF; break;
        case 0xD8: idle(); R.p &= ~DF; break;
        case 0xF8: idle(); R.p |= DF; break;
        case 0xB8: idle(); R.p &= ~VF; break;
        case 0x58: idle(); R.p &= ~IF; continue; // These two change the flag after they have looked: `before` stays
        case 0x78: idle(); R.p |= IF; continue;
        case 0x48: idle(); push(R.a); break;
        case 0x08: idle(); push(R.p | BF | UF); break;
        case 0x68: idle(), idle(); nz(R.a = pull()); break;
        case 0x28: idle(), idle(); R.p = (pull() & ~BF) | UF; continue;

        case 0x10: branch(!(R.p & NF)); break;
        case 0x30: branch(R.p & NF); break;
        case 0x50: branch(!(R.p & VF)); break;
        case 0x70: branch(R.p & VF); break;
        case 0x90: branch(!(R.p & CF)); break;
        case 0xB0: branch(R.p & CF); break;
        case 0xD0: branch(!(R.p & ZF)); break;
        case 0xF0: branch(R.p & ZF); break;
        case 0x4C: R.pc = absolute(); break;
        case 0x6C:
        {
            uint16_t a = absolute();
            uint8_t l = rd(a);
            R.pc = l | rd((a & 0xFF00) | ((a + 1) & 0xFF)) << 8; // Stays in the page: a fault of the chip
            break;
        }
        case 0x20:
        {
            uint8_t l = fetch();
            idle();
            push(R.pc >> 8), push(R.pc);
            R.pc = l | rd(R.pc) << 8;
            break;
        }
        case 0x60:
        {
            idle(), idle();
            uint8_t l = pull();
            R.pc = (l | pull() << 8) + 1;
            idle();
            break;
        }
        case 0x40:
        {
            idle(), idle();
            R.p = (pull() & ~BF) | UF;
            uint8_t l = pull();
            R.pc = l | pull() << 8;
            break;
        }
        case 0x00:
            R.pc++, idle();
            interrupt(0xFFFE, BF);
            break;

        // Not in the manual either
        case 0xA3: lax(rd(indx())); break;
        case 0xA7: lax(rd(zp())); break;
        case 0xAF: lax(rd(absolute())); break;
        case 0xB3: lax(rd(indy(false))); break;
        case 0xB7: lax(rd(zpi(R.y))); break;
        case 0xBF: lax(rd(indexed(absolute(), R.y, false))); break;
        case 0xAB: lax(fetch() & (R.a | 0xEE)); break;
        case 0x83: wr(indx(), R.a & R.x); break;
        case 0x87: wr(zp(), R.a & R.x); break;
        case 0x8F: wr(absolute(), R.a & R.x); break;
        case 0x97: wr(zpi(R.y), R.a & R.x); break;
        case 0x0B: case 0x2B: and_(fetch()); R.p = (R.p & ~CF) | R.a >> 7; break;
        case 0x4B: R.a &= fetch(); R.a = lsr(R.a); break;
        case 0x6B:
            R.a = (R.a & fetch()) >> 1 | (R.p & CF) << 7;
            nz(R.a);
            R.p = (R.p & ~(CF | VF)) | ((R.a >> 6) & 1) | ((R.a ^ R.a << 1) & VF);
            break;
        case 0xCB:
        {
            uint8_t v = fetch(), r = R.a & R.x;
            cmp(r, v), R.x = r - v;
            break;
        }
        case 0xEB: sbc(fetch()); break;
        case 0x8B: nz(R.a = (R.a | 0xEE) & R.x & fetch()); break;
        case 0xBB: lda(rd(indexed(absolute(), R.y, false)) & R.s), R.x = R.s = R.a; break;
        case 0x93: { uint16_t a = indy(true); wr(a, R.a & R.x & ((a >> 8) + 1)); break; }
        case 0x9F: { uint16_t a = indexed(absolute(), R.y, true); wr(a, R.a & R.x & ((a >> 8) + 1)); break; }
        case 0x9E: { uint16_t a = indexed(absolute(), R.y, true); wr(a, R.x & ((a >> 8) + 1)); break; }
        case 0x9C: { uint16_t a = indexed(absolute(), R.x, true); wr(a, R.y & ((a >> 8) + 1)); break; }
        case 0x9B: { uint16_t a = indexed(absolute(), R.y, true); R.s = R.a & R.x; wr(a, R.s & ((a >> 8) + 1)); break; }
        case 0x1A: case 0x3A: case 0x5A: case 0x7A: case 0xDA: case 0xEA: case 0xFA: idle(); break;
        case 0x80: case 0x82: case 0x89: case 0xC2: case 0xE2: fetch(); break;
        case 0x04: case 0x44: case 0x64: rd(zp()); break;
        case 0x14: case 0x34: case 0x54: case 0x74: case 0xD4: case 0xF4: rd(zpi(R.x)); break;
        case 0x0C: rd(absolute()); break;
        case 0x1C: case 0x3C: case 0x5C: case 0x7C: case 0xDC: case 0xFC: rd(indexed(absolute(), R.x, false)); break;

        default: // 02h and its like stop the chip. In the KERNAL they mark the places where the disk drive answers
            if (trap_original(R.pc - 1) != op)
            {
                if (rom_trap(R.pc - 1))
                    break;
                op = trap_original(R.pc - 1);
                goto again;
            }
            R.jammed = 1;
            break;
        }
        before = R.p;
    }
}
