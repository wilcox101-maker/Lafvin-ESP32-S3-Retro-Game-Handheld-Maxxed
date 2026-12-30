// Runs SMS Plus's two Z80 cores side by side: cpu/z80.c (old, non-commercial) and cpu/z80_gpl.c (new).
// Same registers, memory and port answers go in; registers, flags, cycles, memory writes and port accesses
// (order, address, value and the cycle count a port handler sees) must come out the same.
// Build and run: tools/tests/smsplus/run.sh
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"

typedef struct
{
    const char *name;
    Z80_Regs *regs;
    unsigned char **rd;
    int *count;
    void (*init)(int, int, const void *, int (*)(int));
    void (*reset)(void);
    int (*execute)(int);
    void (*set_irq_line)(int, int);
    int (*elapsed)(void);
    void (*regs_out)(void); // Core to Z80 (before a save)
    void (*regs_in)(void);  // Z80 to core (after a load)
    unsigned (*pc)(void);
    unsigned char mem[65536];
    unsigned events[4096], num_events;
    unsigned io_seed;
} core_t;

static core_t cores[2], *cur;
static int irq_games; // The port handlers move the interrupt line, as the VDP does

static void event(unsigned kind, unsigned a, unsigned v)
{
    if (cur->num_events < 4096)
        cur->events[cur->num_events++] = kind << 28 | (v & 0xFF) << 16 | (a & 0xFFFF);
}
static void mem_write(UINT16 a, UINT8 v)
{
    if (!irq_games) // slices() compares the memory instead: the two halves of a 16-bit write have no fixed order
        event(1, a, v);
    cur->mem[a] = v;
}
static UINT8 port_read(UINT16 a)
{
    unsigned v = cur->io_seed = cur->io_seed * 1103515245 + 12345;
    event(2, a, v >> 16);
    event(4, cur->elapsed(), 0);
    event(5, cur->pc(), 0);
    if (irq_games && (v >> 24 & 3) == 0)
        cur->set_irq_line(0, v >> 26 & 1);
    return v >> 16;
}
static void port_write(UINT16 a, UINT8 v)
{
    event(3, a, v);
    event(4, cur->elapsed(), 0);
    event(5, cur->pc(), 0);
    if (irq_games && (v & 3) == 0)
        cur->set_irq_line(0, v >> 2 & 1);
}
static int irq_ack(int line)
{
    event(6, line, 0);
    return 0xFF;
}

static void load(core_t *c, const char *file)
{
    void *h = dlopen(file, RTLD_NOW | RTLD_LOCAL);
    if (!h)
        printf("%s\n", dlerror()), exit(1);
#define SYM(field, sym) if (!(*(void **)&c->field = dlsym(h, sym))) printf("%s has no %s\n", file, sym), exit(1)
    SYM(regs, "Z80");
    SYM(rd, "cpu_readmap");
    SYM(count, "z80_cycle_count");
    SYM(init, "z80_init");
    SYM(reset, "z80_reset");
    SYM(execute, "z80_execute");
    SYM(set_irq_line, "z80_set_irq_line");
    SYM(elapsed, "z80_get_elapsed_cycles");
    SYM(regs_out, "z80_regs_out");
    SYM(regs_in, "z80_regs_in");
    SYM(pc, "z80_get_pc");
    c->name = file;
}
static void start(core_t *c)
{
    cur = c;
    c->init(0, 0, NULL, irq_ack);
    c->reset();
    *c->count = 0;
    c->regs->mem_write = mem_write, c->regs->port_read = port_read, c->regs->port_write = port_write;
    for (int i = 0; i < 64; i++)
        c->rd[i] = c->mem + i * 1024;
}

// What a save state holds: the 13 register pairs and the 11 single bytes from r to after_ei
#define PAIRS 13
#define BYTES 11
static void get(core_t *c, unsigned *p)
{
    c->regs_out();
    for (int i = 0; i < PAIRS; i++)
        p[i] = (&c->regs->pc)[i].d;
    for (int i = 0; i < BYTES; i++)
        p[PAIRS + i] = (&c->regs->r)[i];
}
static const char *const names[PAIRS + BYTES] = {"pc", "sp", "af", "bc", "de", "hl", "ix", "iy", "wz", "af2", "bc2", "de2",
    "hl2", "r", "r2", "iff1", "iff2", "halt", "im", "i", "nmi_state", "nmi_pending", "irq_state", "after_ei"};

// Of a 16-bit write either half may come first: a mapper takes one byte, and nothing else looks at the order
static void sort_pairs(core_t *c)
{
    for (unsigned i = 1; i < c->num_events; i++)
    {
        unsigned *e = &c->events[i - 1], a = e[0], b = e[1];
        if (a >> 28 == 1 && b >> 28 == 1 && ((b + 1) & 0xFFFF) == (a & 0xFFFF))
            e[0] = b, e[1] = a, i++;
    }
}

static int compare(int t, const unsigned char *op)
{
    unsigned s[2][PAIRS + BYTES];
    int bad = 0;
    get(&cores[0], s[0]), get(&cores[1], s[1]);
    sort_pairs(&cores[0]), sort_pairs(&cores[1]);
    for (int i = 0; i < PAIRS + BYTES; i++)
        if (s[0][i] != s[1][i])
            printf(" %s: old %x new %x\n", names[i], s[0][i], s[1][i]), bad = 1;
    if (*cores[0].count != *cores[1].count)
        printf(" cycles: old %d new %d\n", *cores[0].count, *cores[1].count), bad = 1;
    if (cores[0].num_events != cores[1].num_events)
        printf(" accesses: old %u new %u\n", cores[0].num_events, cores[1].num_events), bad = 1;
    for (unsigned i = 0; i < cores[0].num_events && i < cores[1].num_events; i++)
        if (cores[0].events[i] != cores[1].events[i])
        {
            printf(" access %u: old %08x new %08x\n", i, cores[0].events[i], cores[1].events[i]), bad = 1;
            break;
        }
    if (bad)
        printf("DIFFERENT at step %d, code %02x %02x %02x %02x\n", t, op[0], op[1], op[2], op[3]);
    return bad;
}

static unsigned seed = 1;
static unsigned rnd(void)
{
    seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
    return seed;
}
static void new_memory(void)
{
    for (int i = 0; i < 65536; i++)
        cores[0].mem[i] = cores[1].mem[i] = rnd() >> 9;
}
static void both_regs(int plain)
{
    unsigned v[PAIRS], b[BYTES] = {rnd() & 0xFF, rnd() & 0x80, rnd() >> 7 & 1, rnd() >> 7 & 1, 0, rnd() % 3, rnd() & 0xFF, 0, 0,
                                   plain ? 0 : rnd() >> 9 & 1, 0};
    for (int i = 0; i < PAIRS; i++)
        v[i] = rnd() >> 8 & 0xFFFF;
    for (int k = 0; k < 2; k++)
    {
        core_t *c = &cores[k];
        for (int i = 0; i < PAIRS; i++)
            (&c->regs->pc)[i].d = v[i];
        for (int i = 0; i < BYTES; i++)
            (&c->regs->r)[i] = b[i];
        c->regs_in();
        c->num_events = 0, *c->count = 0, c->io_seed = v[0] * 65537;
    }
}

// One instruction at a time, every opcode of every prefix with random registers
static int single(int count)
{
    int bad = 0;
    unsigned char failed[7][256] = {{0}};
    irq_games = 0;
    for (int t = 0; t < count; t++)
    {
        static const int pfx[7][2] = {{-1, -1}, {0xCB, -1}, {0xED, -1}, {0xDD, -1}, {0xFD, -1}, {0xDD, 0xCB}, {0xFD, 0xCB}};
        int p = t % 7, op = t / 7 & 0xFF;
        if (t % 20000 == 0)
            new_memory();
        both_regs(1);
        unsigned pc = cores[0].regs->pc.d;
        unsigned char code[4];
        for (int i = 0; i < 4; i++)
            code[i] = rnd() >> 11;
        int n = 0;
        for (int i = 0; i < 2 && pfx[p][i] >= 0; i++)
            code[n++] = pfx[p][i];
        code[p >= 5 ? 3 : n] = op;
        for (int k = 0; k < 2; k++)
            for (int i = 0; i < 4; i++)
                cores[k].mem[(pc + i) & 0xFFFF] = code[i];
        for (int k = 0; k < 2; k++)
            cur = &cores[k], cur->execute(1);
        if (failed[p][op])
        {
            get(&cores[0], (unsigned[PAIRS + BYTES]){0});
            memcpy(cores[1].mem, cores[0].mem, 65536);
            continue;
        }
        if (compare(t, code))
            failed[p][op] = 1, bad++, memcpy(cores[1].mem, cores[0].mem, 65536);
    }
    printf("single instructions: %d of 1792 opcodes behave differently (%d steps)\n", bad, count);
    return bad;
}

// Random code in video-line slices, with interrupts, NMIs and port handlers that move the interrupt line
static int slices(int count)
{
    irq_games = 1;
    for (int t = 0; t < count; t++)
    {
        if (t % 50 == 0)
            new_memory();
        both_regs(0);
        for (int line = 1; line <= 20; line++)
        {
            unsigned what = rnd() >> 8;
            unsigned char op[4];
            for (int i = 0; i < 4; i++)
                op[i] = cores[0].mem[(cores[0].pc() + i) & 0xFFFF];
            for (int k = 0; k < 2; k++)
            {
                cur = &cores[k];
                cur->num_events = 0;
                if ((what & 15) == 0)
                    cur->set_irq_line(INPUT_LINE_NMI, ASSERT_LINE), cur->set_irq_line(INPUT_LINE_NMI, CLEAR_LINE);
                if ((what >> 4 & 7) == 0)
                    cur->set_irq_line(0, ASSERT_LINE);
                if ((what >> 8 & 7) == 0)
                    cur->set_irq_line(0, CLEAR_LINE);
                if ((what >> 12 & 7) == 0)
                    cur->execute(1);
                cur->execute(line * 228 - *cur->count);
            }
            if (compare(t * 100 + line, op) || memcmp(cores[0].mem, cores[1].mem, 65536))
                return printf("slices: DIFFERENT\n"), 1;
        }
    }
    printf("slices: %d lines of 228 cycles of random code, all the same\n", count * 20);
    return 0;
}

// ZEXALL and other CP/M test programs, on one core
static int done, errors, linelen;
static char text[256];
static void out(char ch)
{
    if (ch == '\n' || ch == '\r')
    {
        text[linelen] = 0;
        if (strstr(text, "ERROR"))
            errors++, puts(text);
        linelen = 0;
    }
    else if (linelen < 255)
        text[linelen++] = ch;
}
static void quiet_write(UINT16 a, UINT8 v) { cur->mem[a] = v; }
static void bdos(UINT16 port, UINT8 v)
{
    cur->regs_out();
    if ((port & 0xFF) == 0)
        done = 1;
    else if (cur->regs->bc.b.l == 2)
        out(cur->regs->de.b.l);
    else if (cur->regs->bc.b.l == 9)
        for (UINT16 a = cur->regs->de.w.l; cur->mem[a] != '$'; a++)
            out(cur->mem[a]);
}
static int program(core_t *c, const char *file)
{
    FILE *f = fopen(file, "rb");
    if (!f)
        return printf("cannot open %s\n", file), 1;
    start(c);
    memset(c->mem, 0, 65536);
    fread(c->mem + 0x100, 1, 0xFE00, f);
    fclose(f);
    c->regs->port_write = bdos, c->regs->mem_write = quiet_write;
    c->mem[0] = 0xD3, c->mem[1] = 0;                  // OUT (0),A: finished
    c->mem[5] = 0xD3, c->mem[6] = 1, c->mem[7] = 0xC9; // OUT (1),A; RET: console
    c->regs_out();
    c->regs->pc.d = 0x100, c->regs->sp.d = 0xF000;
    c->regs_in();
    done = errors = linelen = 0;
    unsigned long long cycles = 0;
    while (!done && cycles < 60000000000ull)
        cycles += c->execute(1000000);
    printf("%s on %s: %s, %d errors\n", strrchr(file, '/') + 1, c->name, done ? "finished" : "DID NOT FINISH", errors);
    return !done || errors;
}

int main(int argc, char **argv)
{
    load(&cores[0], argv[1]), load(&cores[1], argv[2]);
    int bad = 0;
    for (int i = 3; i < argc; i++)
        bad |= program(&cores[1], argv[i]);
    if (argc > 3)
        return bad;
    start(&cores[0]), start(&cores[1]);
    bad |= single(7 * 256 * 1000);
    bad |= slices(20000);
    return bad;
}
