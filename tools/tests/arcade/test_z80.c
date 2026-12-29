// Z80 core check: (1) random instructions against superzazu/z80 in lock step, (2) ZEXALL.
// Needs a checkout of https://github.com/superzazu/z80 (MIT).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "arcade.h"

static uint8_t ma[65536], mb[65536];
static uint8_t rnd_io;
static uint8_t pin(uint16_t p) { return rnd_io ^ (uint8_t)p; }
static void pout(uint16_t p, uint8_t v) {}

// The reference's own header, with its two entry points renamed so that both cores can be linked
#include REFERENCE_Z80_H
static uint8_t rb(void *u, uint16_t a) { return mb[a]; }
static void wb(void *u, uint16_t a, uint8_t v) { mb[a] = v; }
static uint8_t rin(z80 *z, uint8_t p) { return rnd_io ^ p; }
static void rout(z80 *z, uint8_t p, uint8_t v) {}
static uint8_t reff(z80 *z)
{
    return z->cf | z->nf << 1 | z->pf << 2 | z->xf << 3 | z->hf << 4 | z->yf << 5 | z->zf << 6 | z->sf << 7;
}

static z80_t c;

static int lockstep(int count)
{
    z80 z;
    long seen = 0;
    srand(1);
    ref_init(&z);
    z.read_byte = rb, z.write_byte = wb, z.port_in = rin, z.port_out = rout;
    z80_init(&c);
    z80_map(&c, 0, 0xFFFF, ma, ma);
    c.in = pin, c.out = pout;
    for (int t = 0; t < count; t++)
    {
        if (t % 5000 == 0)
        {
            for (int i = 0; i < 65536; i++)
                ma[i] = rand() >> 7;
            memcpy(mb, ma, 65536);
        }
        z80_regs_t *r = &c.r;
#define RP(x) r->x.w = rand() >> 5
        RP(af), RP(bc), RP(de), RP(hl), RP(ix), RP(iy), RP(sp), RP(pc), RP(wz), RP(af2), RP(bc2), RP(de2), RP(hl2);
        r->halted = 0, r->iff1 = r->iff2 = rand() >> 6 & 1, r->after_ei = 0, r->i = rand() >> 5, r->r = 0, r->r7 = 0;
        rnd_io = rand() >> 6;
        // Every prefix gets a fair share
        static const int pfx[][2] = {{-1, -1}, {0xCB, -1}, {0xED, -1}, {0xDD, -1}, {0xFD, -1}, {0xDD, 0xCB}, {0xFD, 0xCB}};
        const int *p = pfx[t % 7];
        uint16_t pc = r->pc.w;
        for (int i = 0; i < 2 && p[i] >= 0; i++)
            ma[pc] = mb[pc] = p[i], pc++;
        if (t % 7 >= 5)
            pc++;
        ma[pc] = mb[pc] = (t / 7) & 0xFF;
        uint8_t op = ma[r->pc.w], op2 = ma[(uint16_t)(r->pc.w + 1)];
        if ((op == 0xDD || op == 0xFD) && (op2 == 0xDD || op2 == 0xFD || op2 == 0xED))
            continue; // Prefix chains: the reference takes them one step at a time
        uint8_t f = r->af.b.l;
        z.a = r->af.b.h, z.b = r->bc.b.h, z.c = r->bc.b.l, z.d = r->de.b.h, z.e = r->de.b.l, z.h = r->hl.b.h, z.l = r->hl.b.l;
        z.cf = f & 1, z.nf = f >> 1 & 1, z.pf = f >> 2 & 1, z.xf = f >> 3 & 1, z.hf = f >> 4 & 1, z.yf = f >> 5 & 1,
        z.zf = f >> 6 & 1, z.sf = f >> 7 & 1;
        z.ix = r->ix.w, z.iy = r->iy.w, z.sp = r->sp.w, z.pc = r->pc.w, z.mem_ptr = r->wz.w;
        z.a_ = r->af2.b.h, z.f_ = r->af2.b.l, z.b_ = r->bc2.b.h, z.c_ = r->bc2.b.l;
        z.d_ = r->de2.b.h, z.e_ = r->de2.b.l, z.h_ = r->hl2.b.h, z.l_ = r->hl2.b.l;
        z.i = r->i, z.r = 0, z.iff1 = z.iff2 = r->iff1, z.halted = 0, z.iff_delay = 0, z.int_pending = z.nmi_pending = 0;
        z.interrupt_mode = r->im, z.cyc = 0;
        r->cycles = 0;
        uint16_t pc0 = r->pc.w;
        z80_run(&c, 1);
        ref_step(&z);
        int cyc = 1 - r->cycles;
        // A repeating OTDR takes 21 cycles (Zilog UM0080); the reference counts 16
        if (op == 0xED && op2 == 0xBB && r->pc.w == pc0)
            z.cyc += 5;
        uint8_t mask = 0xFF;
        // INI/OUTI group: only the documented Z flag is compared (the reference leaves the others alone)
        if (op == 0xED && (op2 & 0xE4) == 0xA0 && (op2 & 3) >= 2)
            mask = 0x40;
        // IN r,(C): bits 3 and 5 follow the value read ("The Undocumented Z80 Documented", 4.3); the reference skips them
        // LD A,I and LD A,R: they follow A (same source, 4.1); the reference leaves them as they were
        if (op == 0xED && ((op2 & 0xC7) == 0x40 || op2 == 0x57 || op2 == 0x5F))
            mask = 0xD7;
        // Undefined ED opcodes: a NOP here, not implemented in the reference
        if (op == 0xED && (op2 < 0x40 || op2 >= 0xC0 || (op2 >= 0x80 && (op2 < 0xA0 || (op2 & 4))) || (op2 & 0xDF) == 0x4E ||
                           op2 == 0x77 || op2 == 0x7F))
            continue;
        bool bad = r->af.b.h != z.a || ((r->af.b.l ^ reff(&z)) & mask) || r->bc.w != (z.b << 8 | z.c) ||
                   r->de.w != (z.d << 8 | z.e) || r->hl.w != (z.h << 8 | z.l) || r->ix.w != z.ix || r->iy.w != z.iy ||
                   r->sp.w != z.sp || r->pc.w != z.pc || cyc != (int)z.cyc || r->iff1 != z.iff1 || r->iff2 != z.iff2 ||
                   (t % 64 == 0 && memcmp(ma, mb, 65536));
        if (bad)
        {
            printf("MISMATCH at %04x: %02x %02x %02x %02x\n", pc0, op, op2, ma[(uint16_t)(pc0 + 2)], ma[(uint16_t)(pc0 + 3)]);
            printf(" mine af=%04x bc=%04x de=%04x hl=%04x ix=%04x iy=%04x sp=%04x pc=%04x cyc=%d iff=%d%d\n", r->af.w, r->bc.w,
                   r->de.w, r->hl.w, r->ix.w, r->iy.w, r->sp.w, r->pc.w, cyc, r->iff1, r->iff2);
            printf(" ref  af=%02x%02x bc=%02x%02x de=%02x%02x hl=%02x%02x ix=%04x iy=%04x sp=%04x pc=%04x cyc=%lu iff=%d%d\n", z.a,
                   reff(&z), z.b, z.c, z.d, z.e, z.h, z.l, z.ix, z.iy, z.sp, z.pc, z.cyc, z.iff1, z.iff2);
            return 1;
        }
        seen++;
    }
    printf("lockstep: %ld instructions agree (registers, flags, memory, cycles)\n", seen);
    return 0;
}

static bool done, errors;
static char line[256];
static int linelen;
static void outc(char ch)
{
    if (ch == '\n' || ch == '\r')
    {
        if (linelen && strstr(line, "ERROR"))
            errors = true, puts(line);
        linelen = 0;
    }
    else if (linelen < 255)
        line[linelen++] = ch, line[linelen] = 0;
}
static void bdos(uint16_t port, uint8_t v)
{
    if ((port & 0xFF) == 0)
        done = true;
    else if (c.r.bc.b.l == 2)
        outc(c.r.de.b.l);
    else if (c.r.bc.b.l == 9)
        for (uint16_t a = c.r.de.w; ma[a] != '$'; a++)
            outc(ma[a]);
}

static int zex(const char *file)
{
    FILE *f = fopen(file, "rb");
    if (!f)
        return printf("cannot open %s\n", file), 1;
    memset(ma, 0, sizeof(ma));
    size_t n = fread(ma + 0x100, 1, 0xFE00, f);
    fclose(f);
    z80_init(&c);
    z80_map(&c, 0, 0xFFFF, ma, ma);
    c.out = bdos;
    ma[0] = 0xD3, ma[1] = 0;               // OUT (0),A: finished
    ma[5] = 0xD3, ma[6] = 1, ma[7] = 0xC9; // OUT (1),A; RET: console
    c.r.pc.w = 0x100, c.r.sp.w = 0xF000;
    long slices = 0;
    done = errors = false;
    while (!done && slices++ < 60000)
        z80_run(&c, 1000000);
    printf("%s (%zu bytes): %s\n", strrchr(file, '/') + 1, n, !done ? "DID NOT FINISH" : errors ? "ERRORS" : "all tests passed");
    return !done || errors;
}

int main(int argc, char **argv)
{
    int bad = argc > 1 && !strcmp(argv[1], "lock") ? lockstep(3000000) : 0;
    for (int i = 1; i < argc; i++)
        if (strchr(argv[i], '/'))
            bad |= zex(argv[i]);
    return bad;
}
