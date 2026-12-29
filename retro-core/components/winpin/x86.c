// 32-bit x86 user-mode interpreter, see x86.h.
#include "x86.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

x86_mem_t x86m;

enum { F_NONE, F_ADD, F_SUB, F_LOGIC, F_INC, F_DEC, F_ADC, F_SBB, F_EXPL, F_RAW };

static uint32_t sink[4];

static void fail(const char *why, uint32_t at)
{
    if (!x86m.error)
    {
        x86m.error = why;
        x86m.error_at = at;
    }
    x86m.stop = true;
}

// Built with -DX86_WATCH, every memory access is reported to the host (used by the memory tools)
#ifdef X86_WATCH
void x86_watch(uint32_t addr, uint32_t len);
#define WATCH(a, n) x86_watch(a, n)
#else
#define WATCH(a, n)
#endif

// ---- memory: the program's address space is cut into 4 KB pages. Only `frames` of them are held in memory; the
// rest wait in a swap file and are fetched when touched (clock / second chance). With enough frames for every
// page nothing is ever swapped and page n simply lives at mem + n * 4096.

#define PG X86_PAGE
enum { P_SWAPPED = 1, P_DIRTY = 2, P_USED = 4 };

static uint8_t bounce[32];         // stands in for a few bytes that lie across two pages
static uint32_t pend_addr, pend_n;

static uint8_t *fault(uint32_t page)
{
    x86_mem_t *m = &x86m;
    uint32_t f;
    if (m->frames_used < m->frames) f = m->frames_used++;
    else
    {
        for (;;)
        {
            uint32_t v = m->frame_page[m->hand];
            if (m->state[v] & P_USED) m->state[v] &= ~P_USED;
            else break;
            m->hand = (m->hand + 1) % m->frames;
        }
        f = m->hand;
        m->hand = (m->hand + 1) % m->frames;
        uint32_t v = m->frame_page[f];
        if (m->state[v] & P_DIRTY)
        {
            if (fseek(m->swap, (long)v * PG, SEEK_SET) || fwrite(m->mem + (size_t)f * PG, 1, PG, m->swap) != PG) fail("swap file write failed", v * PG);
            m->state[v] = P_SWAPPED;
            m->page_writes++;
        }
        m->map[v] = 0;
    }
    uint8_t *p = m->mem + (size_t)f * PG;
    if (m->state[page] & P_SWAPPED)
    {
        if (fseek(m->swap, (long)page * PG, SEEK_SET) || fread(p, 1, PG, m->swap) != PG) fail("swap file read failed", page * PG);
        m->page_reads++;
    }
    else memset(p, 0, PG);
    m->frame_page[f] = page;
    m->map[page] = p;
    return p;
}

static void flush(void)
{
    uint32_t a = pend_addr, n = pend_n;
    pend_n = 0;
    x86_copy_in(a, bounce, n);
}

static inline uint8_t *PX(uint32_t a, uint32_t n, uint32_t write)
{
    WATCH(a, n);
    uint32_t o = a - X86_BASE;
    if (__builtin_expect(pend_n, 0)) flush();
    if (__builtin_expect(o > x86m.size - n, 0))
    {
        fail("bad address", a);
        memset(sink, 0, sizeof sink);
        return (uint8_t *)sink;
    }
    uint32_t page = o / PG, in = o % PG;
    if (__builtin_expect(in + n > PG && !x86m.flat, 0))
    {
        x86_copy_out(bounce, a, n);
        if (write) { pend_addr = a; pend_n = n; }
        return bounce;
    }
    uint8_t *p = x86m.map[page];
    if (__builtin_expect(!p, 0)) p = fault(page);
    x86m.state[page] |= P_USED | write;
    return p + in;
}
static inline uint8_t *P(uint32_t a, uint32_t n) { return PX(a, n, 0); }
static inline uint8_t *PW(uint32_t a, uint32_t n) { return PX(a, n, P_DIRTY); }

bool x86_mem_init(uint32_t size, uint32_t resident, const char *swap_path)
{
    x86_mem_t *m = &x86m;
    x86_mem_free();
    uint32_t pages = size / PG;
    m->frames = resident / PG;
    if (m->frames >= pages) { m->frames = pages; m->flat = true; }
    else if (m->frames < 16) return false;
    m->mem = calloc(m->frames, PG);
    m->map = calloc(pages, sizeof *m->map);
    m->state = calloc(pages, 1);
    m->frame_page = calloc(m->frames, sizeof *m->frame_page);
    if (!m->mem || !m->map || !m->state || !m->frame_page) return false;
    if (m->flat)
    {
        for (uint32_t i = 0; i < pages; i++) { m->map[i] = m->mem + (size_t)i * PG; m->frame_page[i] = i; }
        m->frames_used = pages;
    }
    else
    {
        m->swap = swap_path ? fopen(swap_path, "w+b") : tmpfile();
        if (!m->swap) return false;
    }
    m->size = size;
    return true;
}

void x86_mem_free(void)
{
    x86_mem_t *m = &x86m;
    if (m->swap) fclose(m->swap);
    free(m->mem); free(m->map); free(m->state); free(m->frame_page);
    memset(m, 0, sizeof *m);
    pend_n = 0;
}

bool x86_valid(uint32_t a, uint32_t n)
{
    uint32_t o = a - X86_BASE;
    return n <= x86m.size && o <= x86m.size - n;
}

// A pointer the host may use for `n` bytes right now: only when they lie in one page (always, when nothing swaps)
void *x86_ptr(uint32_t a, uint32_t n)
{
    if (!x86_valid(a, n) || (!x86m.flat && (a - X86_BASE) % PG + n > PG)) return 0;
    return PX(a, n ? n : 1, P_DIRTY);
}

bool x86_copy_out(void *to, uint32_t a, uint32_t n)
{
    if (!x86_valid(a, n)) return false;
    WATCH(a, n);
    for (uint8_t *d = to; n;)
    {
        uint32_t o = a - X86_BASE, page = o / PG, in = o % PG, k = PG - in < n ? PG - in : n;
        uint8_t *p = x86m.map[page];
        if (!p) p = fault(page);
        x86m.state[page] |= P_USED;
        memcpy(d, p + in, k);
        d += k; a += k; n -= k;
    }
    return true;
}

bool x86_copy_in(uint32_t a, const void *from, uint32_t n)
{
    if (!x86_valid(a, n)) return false;
    WATCH(a, n);
    for (const uint8_t *s = from; n;)
    {
        uint32_t o = a - X86_BASE, page = o / PG, in = o % PG, k = PG - in < n ? PG - in : n;
        uint8_t *p = x86m.map[page];
        if (!p)
        {
            if (k == PG) x86m.state[page] = 0;     // the whole page is replaced: nothing to fetch
            p = fault(page);
        }
        x86m.state[page] |= P_USED | P_DIRTY;
        if (s) { memcpy(p + in, s, k); s += k; } else memset(p + in, 0, k);
        a += k; n -= k;
    }
    return true;
}

// Fresh, zeroed memory: pages that are not in memory are simply forgotten
bool x86_zero(uint32_t a, uint32_t n)
{
    if (!x86_valid(a, n)) return false;
    while (n)
    {
        uint32_t o = a - X86_BASE, page = o / PG, in = o % PG, k = PG - in < n ? PG - in : n;
        if (k == PG && !x86m.map[page]) x86m.state[page] = 0;
        else x86_copy_in(a, 0, k);
        a += k; n -= k;
    }
    return true;
}

static inline uint32_t R8(uint32_t a) { return *P(a, 1); }
static inline uint32_t R16(uint32_t a) { uint16_t v; memcpy(&v, P(a, 2), 2); return v; }
static inline uint32_t R32(uint32_t a) { uint32_t v; memcpy(&v, P(a, 4), 4); return v; }
static inline void W8(uint32_t a, uint32_t v) { *PW(a, 1) = v; }
static inline void W16(uint32_t a, uint32_t v) { uint16_t x = v; memcpy(PW(a, 2), &x, 2); }
static inline void W32(uint32_t a, uint32_t v) { memcpy(PW(a, 4), &v, 4); }
uint32_t x86_r32(uint32_t a) { return R32(a); }
void x86_w32(uint32_t a, uint32_t v) { W32(a, v); }

static inline uint32_t RM(uint32_t a, int s) { return s == 4 ? R32(a) : s == 1 ? R8(a) : R16(a); }
static inline void WM(uint32_t a, uint32_t v, int s) { if (s == 4) W32(a, v); else if (s == 1) W8(a, v); else W16(a, v); }

static inline uint32_t RR(x86_t *c, int i, int s)
{
    if (s == 4) return c->r[i];
    if (s == 2) return c->r[i] & 0xffff;
    return i < 4 ? c->r[i] & 0xff : (c->r[i - 4] >> 8) & 0xff;
}
static inline void WR(x86_t *c, int i, uint32_t v, int s)
{
    if (s == 4) c->r[i] = v;
    else if (s == 2) c->r[i] = (c->r[i] & 0xffff0000u) | (v & 0xffff);
    else if (i < 4) c->r[i] = (c->r[i] & 0xffffff00u) | (v & 0xff);
    else c->r[i - 4] = (c->r[i - 4] & 0xffff00ffu) | ((v & 0xff) << 8);
}

static inline uint32_t mask(int s) { return s == 4 ? 0xffffffffu : s == 2 ? 0xffffu : 0xffu; }
static inline uint32_t sbit(int s) { return 1u << (s * 8 - 1); }
static inline int32_t sx(uint32_t v, int s) { return s == 4 ? (int32_t)v : s == 2 ? (int16_t)v : (int8_t)v; }

// ---- flags

static inline bool CF(x86_t *c)
{
    switch (c->fop)
    {
    case F_ADD: return c->fr < c->fa;
    case F_SUB: return c->fa < c->fb;
    case F_LOGIC: return 0;
    default: return c->cf;
    }
}
static inline bool ZF(x86_t *c) { return c->fr == 0; }
static inline bool SF(x86_t *c) { return (c->fr & sbit(c->fsize)) != 0; }
static bool OF(x86_t *c)
{
    uint32_t sb = sbit(c->fsize);
    switch (c->fop)
    {
    case F_ADD: case F_ADC: return ((~(c->fa ^ c->fb) & (c->fa ^ c->fr)) & sb) != 0;
    case F_SUB: case F_SBB: return (((c->fa ^ c->fb) & (c->fa ^ c->fr)) & sb) != 0;
    case F_LOGIC: return 0;
    case F_INC: return c->fr == sb;
    case F_DEC: return c->fr == sb - 1;
    default: return c->of;
    }
}
// For F_RAW (SAHF, POPF, FCOMI) zero, sign and parity cannot be derived from one result, so fb holds
// parity and fr is chosen to give the right zero and sign.
static bool PF(x86_t *c)
{
    if (c->fop == F_RAW) return c->fb;
    return !(__builtin_popcount(c->fr & 0xff) & 1);
}
static bool AF(x86_t *c)
{
    switch (c->fop)
    {
    case F_ADD: case F_SUB: case F_ADC: case F_SBB: return ((c->fa ^ c->fb ^ c->fr) >> 4) & 1;
    case F_INC: return (c->fr & 15) == 0;
    case F_DEC: return (c->fr & 15) == 15;
    default: return 0;
    }
}
static uint32_t get_flags(x86_t *c)
{
    return CF(c) | 2 | PF(c) << 2 | AF(c) << 4 | ZF(c) << 6 | SF(c) << 7 | 0x200 | c->df << 10 | OF(c) << 11;
}
uint32_t x86_flags(x86_t *c) { return get_flags(c); }
static void set_flags(x86_t *c, uint32_t f, bool with_of)
{
    if (with_of) { c->of = (f >> 11) & 1; c->df = (f >> 10) & 1; }
    else c->of = OF(c);
    c->cf = f & 1;
    c->fb = (f >> 2) & 1;
    c->fsize = 4;
    c->fr = (f & 0x40) ? 0 : (f & 0x80) ? 0x80000000u : 1;
    c->fop = F_RAW;
}

static bool cond(x86_t *c, int n)
{
    bool v;
    switch (n >> 1)
    {
    case 0: v = OF(c); break;
    case 1: v = CF(c); break;
    case 2: v = ZF(c); break;
    case 3: v = CF(c) || ZF(c); break;
    case 4: v = SF(c); break;
    case 5: v = PF(c); break;
    case 6: v = SF(c) != OF(c); break;
    default: v = ZF(c) || SF(c) != OF(c); break;
    }
    return v ^ (n & 1);
}

static inline uint32_t setf(x86_t *c, int op, uint32_t a, uint32_t b, uint32_t r, int s)
{
    c->fop = op; c->fa = a; c->fb = b; c->fr = r; c->fsize = s;
    return r;
}

static uint32_t alu(x86_t *c, int op, uint32_t a, uint32_t b, int s)
{
    uint32_t m = mask(s);
    switch (op)
    {
    case 0: return setf(c, F_ADD, a, b, (a + b) & m, s);
    case 1: return setf(c, F_LOGIC, a, b, a | b, s);
    case 2: { uint32_t cy = CF(c); uint64_t t = (uint64_t)a + b + cy; c->cf = t > m; return setf(c, F_ADC, a, b, t & m, s); }
    case 3: { uint32_t cy = CF(c); c->cf = (uint64_t)a < (uint64_t)b + cy; return setf(c, F_SBB, a, b, (a - b - cy) & m, s); }
    case 4: return setf(c, F_LOGIC, a, b, a & b, s);
    case 5: case 7: return setf(c, F_SUB, a, b, (a - b) & m, s);
    default: return setf(c, F_LOGIC, a, b, a ^ b, s);
    }
}

static uint32_t incdec(x86_t *c, uint32_t a, bool dec, int s)
{
    c->cf = CF(c);
    return dec ? setf(c, F_DEC, a, 1, (a - 1) & mask(s), s) : setf(c, F_INC, a, 1, (a + 1) & mask(s), s);
}

static uint32_t shift(x86_t *c, int op, uint32_t a, uint32_t n, int s)
{
    uint32_t bits = s * 8, m = mask(s), r = a, cf = CF(c), of = 0;
    n &= 31;
    if (!n) return a;
    if (op < 4) // rotates leave zero, sign and parity alone
    {
        uint32_t f = get_flags(c);
        if (op == 0) { n %= bits; if (n) r = ((a << n) | (a >> (bits - n))) & m; cf = r & 1; of = ((r >> (bits - 1)) ^ cf) & 1; }
        else if (op == 1) { n %= bits; if (n) r = ((a >> n) | (a << (bits - n))) & m; cf = (r >> (bits - 1)) & 1; of = ((r >> (bits - 1)) ^ (r >> (bits - 2))) & 1; }
        else if (op == 2) { n %= bits + 1; while (n--) { uint32_t o = (r >> (bits - 1)) & 1; r = ((r << 1) | cf) & m; cf = o; } of = ((r >> (bits - 1)) ^ cf) & 1; }
        else { n %= bits + 1; of = ((r >> (bits - 1)) ^ cf) & 1; while (n--) { uint32_t o = r & 1; r = (r >> 1) | (cf << (bits - 1)); cf = o; } }
        set_flags(c, (f & ~0x801u) | cf | of << 11, true);
        return r;
    }
    if (op == 5) { cf = (a >> (n - 1)) & 1; r = a >> n; of = (a >> (bits - 1)) & 1; if (n > bits) cf = r = 0; }
    else if (op == 7) { int32_t v = sx(a, s); cf = (v >> (n - 1)) & 1; r = (v >> n) & m; }
    else { cf = n <= bits ? (uint32_t)(((uint64_t)a << n) >> bits) & 1 : 0; r = ((uint64_t)a << n) & m; of = ((r >> (bits - 1)) ^ cf) & 1; }
    c->cf = cf; c->of = of;
    return setf(c, F_EXPL, a, n, r, s);
}

void x86_push(x86_t *c, uint32_t v) { c->r[ESP] -= 4; W32(c->r[ESP], v); }
static inline uint32_t pop(x86_t *c) { uint32_t v = R32(c->r[ESP]); c->r[ESP] += 4; return v; }

// ---- decoding

typedef struct { uint8_t mod, reg, rm; uint32_t ea; } modrm_t;

#define FETCH8() R8(c->eip++)
static inline uint32_t FETCH32(x86_t *c) { uint32_t v = R32(c->eip); c->eip += 4; return v; }
static inline uint32_t FETCHI(x86_t *c, int s)
{
    if (s == 4) return FETCH32(c);
    if (s == 1) return FETCH8();
    uint32_t v = R16(c->eip); c->eip += 2; return v;
}

static inline modrm_t modrm(x86_t *c, uint32_t seg)
{
    uint32_t b = FETCH8();
    modrm_t m = {b >> 6, (b >> 3) & 7, b & 7, 0};
    if (m.mod == 3) return m;
    uint32_t a;
    if (m.rm == 4)
    {
        uint32_t s = FETCH8(), i = (s >> 3) & 7, bs = s & 7;
        a = (bs == 5 && m.mod == 0) ? FETCH32(c) : c->r[bs];
        if (i != 4) a += c->r[i] << (s >> 6);
    }
    else if (m.rm == 5 && m.mod == 0) a = FETCH32(c);
    else a = c->r[m.rm];
    if (m.mod == 1) a += (int8_t)FETCH8();
    else if (m.mod == 2) a += FETCH32(c);
    m.ea = a + seg;
    return m;
}
static inline uint32_t getrm(x86_t *c, modrm_t *m, int s) { return m->mod == 3 ? RR(c, m->rm, s) : RM(m->ea, s); }
static inline void setrm(x86_t *c, modrm_t *m, uint32_t v, int s) { if (m->mod == 3) WR(c, m->rm, v, s); else WM(m->ea, v, s); }

// ---- floating point (kept as doubles; 80-bit values are converted when loaded and stored)

#define ST(i) c->st[(c->top + (i)) & 7]
static inline void fpush(x86_t *c, double v) { c->top = (c->top - 1) & 7; c->st[c->top] = v; }
static inline double fpop(x86_t *c) { double v = c->st[c->top]; c->top = (c->top + 1) & 7; return v; }

static double rd80(uint32_t a)
{
    uint64_t m = R32(a) | (uint64_t)R32(a + 4) << 32;
    uint32_t e = R16(a + 8);
    double v = m ? ((e & 0x7fff) == 0x7fff ? ((m << 1) ? NAN : INFINITY) : ldexp((double)m, (int)(e & 0x7fff) - 16383 - 63)) : 0.0;
    return e & 0x8000 ? -v : v;
}
static void wr80(uint32_t a, double v)
{
    uint64_t m = 0;
    uint32_t e = signbit(v) ? 0x8000 : 0;
    if (isnan(v)) { m = 0xC000000000000000ull; e |= 0x7fff; }
    else if (isinf(v)) { m = 0x8000000000000000ull; e |= 0x7fff; }
    else if (v != 0)
    {
        int x;
        double f = frexp(fabs(v), &x);
        m = (uint64_t)ldexp(f, 64);
        e |= x - 1 + 16383;
    }
    W32(a, m); W32(a + 4, m >> 32); W16(a + 8, e);
}
static double fround(x86_t *c, double v)
{
    switch ((c->fcw >> 10) & 3)
    {
    case 0: { double r = floor(v), d = v - r; return d > 0.5 || (d == 0.5 && fmod(r, 2) != 0) ? r + 1 : r; }
    case 1: return floor(v);
    case 2: return ceil(v);
    default: return trunc(v);
    }
}
static double rf32(uint32_t a) { float f; memcpy(&f, P(a, 4), 4); return f; }
static double rf64(uint32_t a) { double f; memcpy(&f, P(a, 8), 8); return f; }
static void wf32(uint32_t a, double v) { float f = (float)v; memcpy(PW(a, 4), &f, 4); }
static void wf64(uint32_t a, double v) { memcpy(PW(a, 8), &v, 8); }
static int64_t toint(x86_t *c, double v, int bits)
{
    double r = fround(c, v), lim = ldexp(1, bits - 1);
    if (!(r >= -lim && r < lim)) return (int64_t)((uint64_t)-1 << (bits - 1));
    return (int64_t)r;
}
static void fcmp(x86_t *c, double a, double b)
{
    c->fsw &= ~0x4500;
    if (isnan(a) || isnan(b)) c->fsw |= 0x4500;
    else if (a < b) c->fsw |= 0x0100;
    else if (a == b) c->fsw |= 0x4000;
}
static void fcmpi(x86_t *c, double a, double b)
{
    fcmp(c, a, b);
    set_flags(c, (get_flags(c) & 0x400) | ((c->fsw >> 8) & 0x45), true);
}
static double farith(int op, double a, double b)
{
    switch (op)
    {
    case 0: return a + b;
    case 1: return a * b;
    case 4: return a - b;
    case 5: return b - a;
    case 6: return a / b;
    default: return b / a;
    }
}
static uint32_t fstatus(x86_t *c) { return (c->fsw & ~0x3800) | c->top << 11; }

static bool fpu(x86_t *c, int op, uint32_t seg)
{
    modrm_t m = modrm(c, seg);
    int i = m.rm;
    if (m.mod != 3)
    {
        uint32_t a = m.ea;
        double v;
        switch (op)
        {
        case 0: case 2: case 4: case 6:
            v = op == 0 ? rf32(a) : op == 2 ? (double)(int32_t)R32(a) : op == 4 ? rf64(a) : (double)(int16_t)R16(a);
            if (m.reg == 2 || m.reg == 3) { fcmp(c, ST(0), v); if (m.reg == 3) fpop(c); }
            else ST(0) = farith(m.reg, ST(0), v);
            return true;
        case 1:
            switch (m.reg)
            {
            case 0: fpush(c, rf32(a)); return true;
            case 2: wf32(a, ST(0)); return true;
            case 3: wf32(a, fpop(c)); return true;
            case 4: c->fcw = R16(a); return true;
            case 5: c->fcw = R16(a); return true;
            case 6: x86_copy_in(a, 0, 28); W32(a, 0xffff0000u | c->fcw); W32(a + 4, 0xffff0000u | fstatus(c)); W32(a + 8, 0xffffffffu); return true;
            case 7: W16(a, c->fcw); return true;
            }
            return false;
        case 3:
            switch (m.reg)
            {
            case 0: fpush(c, (int32_t)R32(a)); return true;
            case 2: W32(a, toint(c, ST(0), 32)); return true;
            case 3: W32(a, toint(c, fpop(c), 32)); return true;
            case 5: fpush(c, rd80(a)); return true;
            case 7: wr80(a, fpop(c)); return true;
            }
            return false;
        case 5:
            switch (m.reg)
            {
            case 0: fpush(c, rf64(a)); return true;
            case 2: wf64(a, ST(0)); return true;
            case 3: wf64(a, fpop(c)); return true;
            case 7: W16(a, fstatus(c)); return true;
            }
            return false;
        default:
            switch (m.reg)
            {
            case 0: fpush(c, (int16_t)R16(a)); return true;
            case 2: W16(a, toint(c, ST(0), 16)); return true;
            case 3: W16(a, toint(c, fpop(c), 16)); return true;
            case 5: fpush(c, (double)(int64_t)(R32(a) | (uint64_t)R32(a + 4) << 32)); return true;
            case 7: { int64_t t = toint(c, fpop(c), 64); W32(a, t); W32(a + 4, t >> 32); return true; }
            }
            return false;
        }
    }
    double a = ST(0), b = ST(i);
    switch (op)
    {
    case 0:
        if (m.reg == 2 || m.reg == 3) { fcmp(c, a, b); if (m.reg == 3) fpop(c); }
        else ST(0) = farith(m.reg, a, b);
        return true;
    case 1:
        if (m.reg == 0) { fpush(c, b); return true; }
        if (m.reg == 1) { ST(0) = b; ST(i) = a; return true; }
        switch (m.reg << 3 | i)
        {
        case 020: return true;
        case 040: ST(0) = -a; return true;
        case 041: ST(0) = fabs(a); return true;
        case 044: fcmp(c, a, 0); return true;
        case 045: // FXAM
            c->fsw &= ~0x4700;
            if (signbit(a)) c->fsw |= 0x200;
            c->fsw |= isnan(a) ? 0x100 : isinf(a) ? 0x500 : a == 0 ? 0x4000 : 0x400;
            return true;
        case 050: fpush(c, 1); return true;
        case 051: fpush(c, 3.32192809488736234787); return true;
        case 052: fpush(c, 1.44269504088896340736); return true;
        case 053: fpush(c, 3.14159265358979323846); return true;
        case 054: fpush(c, 0.30102999566398119521); return true;
        case 055: fpush(c, 0.69314718055994530942); return true;
        case 056: fpush(c, 0); return true;
        case 060: ST(0) = exp2(a) - 1; return true;
        case 061: fpop(c); ST(0) = ST(0) * log2(a); return true;
        case 062: ST(0) = tan(a); fpush(c, 1); c->fsw &= ~0x400; return true;
        case 063: fpop(c); ST(0) = atan2(ST(0), a); return true;
        case 065: case 070: // FPREM1, FPREM
        {
            double d = ST(1), q = (m.reg << 3 | i) == 070 ? trunc(a / d) : rint(a / d);
            ST(0) = (m.reg << 3 | i) == 070 ? fmod(a, d) : remainder(a, d);
            uint32_t n = (uint32_t)fmod(fabs(q), 8);
            c->fsw &= ~0x4700;
            c->fsw |= (n & 1) << 9 | (n & 2) << 13 | (n & 4) << 6;
            return true;
        }
        case 066: c->top = (c->top - 1) & 7; return true;
        case 067: c->top = (c->top + 1) & 7; return true;
        case 071: fpop(c); ST(0) = ST(0) * log2(a + 1); return true;
        case 072: ST(0) = sqrt(a); return true;
        case 073: ST(0) = sin(a); fpush(c, cos(a)); c->fsw &= ~0x400; return true;
        case 074: ST(0) = fround(c, a); return true;
        case 075: ST(0) = ldexp(a, (int)trunc(ST(1))); return true;
        case 076: ST(0) = sin(a); c->fsw &= ~0x400; return true;
        case 077: ST(0) = cos(a); c->fsw &= ~0x400; return true;
        }
        return false;
    case 2:
        if (m.reg == 5 && i == 1) { fcmp(c, a, b); fpop(c); fpop(c); return true; }
        return false;
    case 3:
        if (m.reg == 4 && i == 2) { c->fsw = 0; return true; }
        if (m.reg == 4 && i == 3) { c->fcw = 0x37f; c->fsw = 0; c->top = 0; return true; }
        if (m.reg == 4) return true;
        if (m.reg == 5 || m.reg == 6) { fcmpi(c, a, b); return true; }
        return false;
    case 4: case 6:
        if (op == 6 && m.reg == 3 && i == 1) { fcmp(c, a, b); fpop(c); fpop(c); return true; }
        if (m.reg == 2 || m.reg == 3) return false;
        // Here FSUB and FSUBR trade places in the encoding, which makes it st(0) op st(i) again
        ST(i) = farith(m.reg, a, b);
        if (op == 6) fpop(c);
        return true;
    case 5:
        if (m.reg == 0) return true;
        if (m.reg == 2) { ST(i) = a; return true; }
        if (m.reg == 3) { ST(i) = a; fpop(c); return true; }
        if (m.reg == 4 || m.reg == 5) { fcmp(c, a, b); if (m.reg == 5) fpop(c); return true; }
        return false;
    default:
        if (m.reg == 4 && i == 0) { WR(c, EAX, fstatus(c), 2); return true; }
        if (m.reg == 5 || m.reg == 6) { fcmpi(c, a, b); fpop(c); return true; }
        return false;
    }
}

// ---- string instructions

static void strop(x86_t *c, int op, int s, int rep, uint32_t seg)
{
    int32_t d = c->df ? -s : s;
    uint32_t n = rep ? c->r[ECX] : 1;
    if (!n) return;
    if (!c->df && (op == 0xA4 || op == 0xAA))
    {
        uint32_t len = n * s, from = c->r[ESI] + seg, to = c->r[EDI];
        if (!x86_valid(to, len) || (op == 0xA4 && !x86_valid(from, len))) { fail("bad string address", to); return; }
        static uint8_t piece[4096];
        if (op == 0xA4)
        {
            if (to <= from || to >= from + len)
                for (uint32_t i = 0; i < len;)
                {
                    uint32_t k = len - i < sizeof piece ? len - i : sizeof piece;
                    x86_copy_out(piece, from + i, k);
                    x86_copy_in(to + i, piece, k);
                    i += k;
                }
            else for (uint32_t i = 0; i < len; i += s) WM(to + i, RM(from + i, s), s);
            c->r[ESI] += len;
        }
        else
        {
            uint32_t k = 0;
            for (; k < sizeof piece && k < len; k += s) memcpy(piece + k, &c->r[EAX], s);
            for (uint32_t i = 0; i < len; i += k) x86_copy_in(to + i, piece, len - i < k ? len - i : k);
        }
        c->r[EDI] += len;
        if (rep) c->r[ECX] = 0;
        return;
    }
    while (n--)
    {
        switch (op)
        {
        case 0xA4: WM(c->r[EDI], RM(c->r[ESI] + seg, s), s); c->r[ESI] += d; c->r[EDI] += d; break;
        case 0xAA: WM(c->r[EDI], c->r[EAX], s); c->r[EDI] += d; break;
        case 0xAC: WR(c, EAX, RM(c->r[ESI] + seg, s), s); c->r[ESI] += d; break;
        case 0xA6: alu(c, 7, RM(c->r[ESI] + seg, s), RM(c->r[EDI], s), s); c->r[ESI] += d; c->r[EDI] += d; break;
        default: alu(c, 7, RR(c, EAX, s), RM(c->r[EDI], s), s); c->r[EDI] += d; break;
        }
        if (rep) c->r[ECX]--;
        if ((op == 0xA6 || op == 0xAE) && rep && ZF(c) != (rep == 0xF3)) break;
        if (x86m.stop) break;
    }
}

static void muldiv(x86_t *c, modrm_t *m, int s)
{
    uint32_t v = getrm(c, m, s), a = c->r[EAX];
    if (m->reg == 4 || m->reg == 5)
    {
        uint64_t r = m->reg == 4 ? (uint64_t)RR(c, EAX, s) * v : (uint64_t)((int64_t)sx(a, s) * sx(v, s));
        if (s == 1) WR(c, EAX, r, 2);
        else { WR(c, EAX, r, s); WR(c, EDX, r >> (s * 8), s); }
        uint32_t lo = r & mask(s);
        c->cf = c->of = m->reg == 4 ? (r >> (s * 8)) != 0 : (int64_t)r != sx(lo, s);
        setf(c, F_EXPL, 0, 0, lo, s);
        return;
    }
    if (!v) { fail("divide by zero", c->eip); return; }
    uint64_t n = s == 1 ? (a & 0xffff) : s == 2 ? (a & 0xffff) | (c->r[EDX] & 0xffff) << 16 : a | (uint64_t)c->r[EDX] << 32;
    uint64_t q, r;
    if (m->reg == 6) { q = n / v; r = n % v; }
    else
    {
        int64_t sn = s == 1 ? (int16_t)n : s == 2 ? (int32_t)n : (int64_t)n, sv = sx(v, s);
        if (sv == -1) { q = 0 - (uint64_t)sn; r = 0; }
        else { q = sn / sv; r = sn % sv; }
    }
    if (s == 1) WR(c, EAX, (q & 0xff) | (r & 0xff) << 8, 2);
    else { WR(c, EAX, q, s); WR(c, EDX, r, s); }
}

static bool op0f(x86_t *c, int s, uint32_t seg)
{
    uint32_t op = FETCH8();
    modrm_t m;
    if ((op & 0xf0) == 0x80) { uint32_t d = FETCH32(c); if (cond(c, op & 15)) c->eip += d; return true; }
    if ((op & 0xf0) == 0x90) { m = modrm(c, seg); setrm(c, &m, cond(c, op & 15), 1); return true; }
    if ((op & 0xf8) == 0xc8) { c->r[op & 7] = __builtin_bswap32(c->r[op & 7]); return true; }
    if ((op & 0xf0) == 0x40) { m = modrm(c, seg); uint32_t v = getrm(c, &m, s); if (cond(c, op & 15)) WR(c, m.reg, v, s); return true; }
    switch (op)
    {
    case 0xA0: x86_push(c, 0x3b); return true;
    case 0xA1: pop(c); return true;
    case 0xA8: x86_push(c, 0x2b); return true;
    case 0xA9: pop(c); return true;
    case 0xA2: // CPUID: an early Pentium without MMX
        if (c->r[EAX] == 0) { c->r[EAX] = 1; c->r[EBX] = 0x756e6547; c->r[EDX] = 0x49656e69; c->r[ECX] = 0x6c65746e; }
        else { c->r[EAX] = 0x52c; c->r[EBX] = c->r[ECX] = 0; c->r[EDX] = 0x11; }
        return true;
    case 0x31: c->r[EAX] = c->count; c->r[EDX] = c->count >> 32; return true;
    case 0xAF: case 0xA4: case 0xA5: case 0xAC: case 0xAD: case 0xA3: case 0xAB: case 0xB3: case 0xBB: case 0xBA:
    case 0xB6: case 0xB7: case 0xBE: case 0xBF: case 0xBC: case 0xBD: break;
    default: return false;
    }
    m = modrm(c, seg);
    switch (op)
    {
    case 0xAF:
    {
        int64_t r = (int64_t)sx(RR(c, m.reg, s), s) * sx(getrm(c, &m, s), s);
        uint32_t lo = r & mask(s);
        c->cf = c->of = r != sx(lo, s);
        WR(c, m.reg, setf(c, F_EXPL, 0, 0, lo, s), s);
        return true;
    }
    case 0xB6: WR(c, m.reg, getrm(c, &m, 1), s); return true;
    case 0xB7: WR(c, m.reg, getrm(c, &m, 2), s); return true;
    case 0xBE: WR(c, m.reg, sx(getrm(c, &m, 1), 1), s); return true;
    case 0xBF: WR(c, m.reg, sx(getrm(c, &m, 2), 2), s); return true;
    case 0xBC: case 0xBD:
    {
        uint32_t v = getrm(c, &m, s);
        c->cf = c->of = 0;
        setf(c, F_EXPL, 0, 0, v, s);
        if (v) WR(c, m.reg, op == 0xBC ? __builtin_ctz(v) : 31 - __builtin_clz(v), s);
        return true;
    }
    case 0xA4: case 0xA5: case 0xAC: case 0xAD:
    {
        uint32_t a = getrm(c, &m, s), b = RR(c, m.reg, s), n = ((op & 1) ? c->r[ECX] : FETCH8()) & 31, r, bits = s * 8;
        if (!n) return true;
        if (n > bits) return false;
        if (op < 0xA8) { r = (a << n | (n < 32 ? b >> (bits - n) : 0)) & mask(s); c->cf = (a >> (bits - n)) & 1; }
        else { r = (a >> n | b << (bits - n)) & mask(s); c->cf = (a >> (n - 1)) & 1; }
        c->of = ((r ^ a) & sbit(s)) != 0;
        setrm(c, &m, setf(c, F_EXPL, 0, 0, r, s), s);
        return true;
    }
    default: // BT, BTS, BTR, BTC
    {
        uint32_t n = op == 0xBA ? FETCH8() : RR(c, m.reg, s), k = op == 0xBA ? m.reg & 3 : (op >> 3) & 3, bits = s * 8;
        if (op != 0xBA && m.mod != 3) m.ea += (sx(n, s) >> (s == 4 ? 5 : 4)) * s;
        n &= bits - 1;
        uint32_t a = getrm(c, &m, s), f = get_flags(c);
        set_flags(c, (f & ~1u) | ((a >> n) & 1), true);
        if (k == 1) a |= 1u << n; else if (k == 2) a &= ~(1u << n); else if (k == 3) a ^= 1u << n;
        if (k) setrm(c, &m, a, s);
        return true;
    }
    }
}

void x86_init(x86_t *c)
{
    memset(c, 0, sizeof *c);
    c->fcw = 0x37f;
    c->fr = 1;
    c->fsize = 4;
}

void x86_run(x86_t *c, uint64_t limit)
{
    uint64_t end = c->count + limit;
    while (!x86m.stop && c->count < end)
    {
        if (pend_n) flush();
        uint32_t start = c->eip, seg = 0;
        int os = 4, rep = 0;
        if (start >= X86_HLE_BASE)
        {
            if (start == X86_RETURN) return;
            x86_hle(c, start - X86_HLE_BASE);
            continue;
        }
        c->count++;
        uint32_t op;
        for (;;)
        {
            op = FETCH8();
            if (op == 0x66) os = 2;
            else if (op == 0xF2 || op == 0xF3) rep = op;
            else if (op == 0x64) seg = c->fs_base;
            else if (op == 0x2E || op == 0x3E || op == 0x26 || op == 0x36 || op == 0x65 || op == 0xF0) ;
            else break;
        }
        int s = (op & 1) ? os : 1;
        modrm_t m;
        uint32_t a, b;
        if (op < 0x40 && (op & 7) < 6)
        {
            int k = op >> 3;
            switch (op & 7)
            {
            case 0: case 1: m = modrm(c, seg); a = alu(c, k, getrm(c, &m, s), RR(c, m.reg, s), s); if (k != 7) setrm(c, &m, a, s); break;
            case 2: case 3: m = modrm(c, seg); a = alu(c, k, RR(c, m.reg, s), getrm(c, &m, s), s); if (k != 7) WR(c, m.reg, a, s); break;
            default: b = FETCHI(c, s); a = alu(c, k, RR(c, EAX, s), b, s); if (k != 7) WR(c, EAX, a, s); break;
            }
            continue;
        }
        switch (op)
        {
        case 0x06: case 0x0E: case 0x16: case 0x1E: x86_push(c, op == 0x0E ? 0x23 : 0x2b); break;
        case 0x07: case 0x17: case 0x1F: pop(c); break;
        case 0x0F: if (!op0f(c, os, seg)) goto bad; break;
        case 0x40 ... 0x47: WR(c, op & 7, incdec(c, RR(c, op & 7, os), false, os), os); break;
        case 0x48 ... 0x4F: WR(c, op & 7, incdec(c, RR(c, op & 7, os), true, os), os); break;
        case 0x50 ... 0x57:
            if (os == 2) { a = c->r[op & 7]; c->r[ESP] -= 2; W16(c->r[ESP], a); }
            else x86_push(c, c->r[op & 7]);
            break;
        case 0x58 ... 0x5F:
            if (os == 2) { a = R16(c->r[ESP]); c->r[ESP] += 2; WR(c, op & 7, a, 2); }
            else { a = pop(c); c->r[op & 7] = a; }
            break;
        case 0x60: a = c->r[ESP]; for (int i = 0; i < 8; i++) x86_push(c, i == ESP ? a : c->r[i]); break;
        case 0x61: for (int i = 7; i >= 0; i--) { a = pop(c); if (i != ESP) c->r[i] = a; } break;
        case 0x68: a = FETCHI(c, os); if (os == 2) goto bad; x86_push(c, a); break;
        case 0x6A: x86_push(c, (int8_t)FETCH8()); break;
        case 0x69: case 0x6B:
        {
            m = modrm(c, seg);
            a = getrm(c, &m, os);
            b = op == 0x6B ? (uint32_t)(int8_t)FETCH8() : FETCHI(c, os);
            int64_t r = (int64_t)sx(a, os) * sx(b, os);
            a = r & mask(os);
            c->cf = c->of = r != sx(a, os);
            WR(c, m.reg, setf(c, F_EXPL, 0, 0, a, os), os);
            break;
        }
        case 0x70 ... 0x7F: a = (int8_t)FETCH8(); if (cond(c, op & 15)) c->eip += a; break;
        case 0x80: case 0x81: case 0x83:
            m = modrm(c, seg);
            b = op == 0x83 ? (uint32_t)(int8_t)FETCH8() & mask(s) : FETCHI(c, s);
            a = alu(c, m.reg, getrm(c, &m, s), b, s);
            if (m.reg != 7) setrm(c, &m, a, s);
            break;
        case 0x84: case 0x85: m = modrm(c, seg); alu(c, 4, getrm(c, &m, s), RR(c, m.reg, s), s); break;
        case 0x86: case 0x87: m = modrm(c, seg); a = getrm(c, &m, s); b = RR(c, m.reg, s); setrm(c, &m, b, s); WR(c, m.reg, a, s); break;
        case 0x88: case 0x89: m = modrm(c, seg); setrm(c, &m, RR(c, m.reg, s), s); break;
        case 0x8A: case 0x8B: m = modrm(c, seg); WR(c, m.reg, getrm(c, &m, s), s); break;
        case 0x8C: m = modrm(c, seg); setrm(c, &m, m.reg == 1 ? 0x23 : 0x2b, m.mod == 3 ? os : 2); break;
        case 0x8D: m = modrm(c, 0); if (m.mod == 3) goto bad; WR(c, m.reg, m.ea, os); break;
        case 0x8E: m = modrm(c, seg); break;
        case 0x8F: m = modrm(c, seg); a = pop(c); setrm(c, &m, a, 4); break;
        case 0x90: break;
        case 0x91 ... 0x97: a = RR(c, EAX, os); b = RR(c, op & 7, os); WR(c, EAX, b, os); WR(c, op & 7, a, os); break;
        case 0x98: if (os == 4) c->r[EAX] = (int16_t)c->r[EAX]; else WR(c, EAX, (int8_t)c->r[EAX], 2); break;
        case 0x99: WR(c, EDX, sx(RR(c, EAX, os), os) < 0 ? 0xffffffffu : 0, os); break;
        case 0x9B: break;
        case 0x9C: x86_push(c, get_flags(c)); break;
        case 0x9D: set_flags(c, pop(c), true); break;
        case 0x9E: set_flags(c, RR(c, 4, 1), false); break;
        case 0x9F: WR(c, 4, get_flags(c), 1); break;
        case 0xA0: case 0xA1: a = FETCH32(c); WR(c, EAX, RM(a + seg, s), s); break;
        case 0xA2: case 0xA3: a = FETCH32(c); WM(a + seg, RR(c, EAX, s), s); break;
        case 0xA4: case 0xA5: case 0xA6: case 0xA7: case 0xAA: case 0xAB: case 0xAC: case 0xAD: case 0xAE: case 0xAF:
            strop(c, op & ~1, s, rep, seg); break;
        case 0xA8: case 0xA9: b = FETCHI(c, s); alu(c, 4, RR(c, EAX, s), b, s); break;
        case 0xB0 ... 0xB7: WR(c, op & 7, FETCH8(), 1); break;
        case 0xB8 ... 0xBF: WR(c, op & 7, FETCHI(c, os), os); break;
        case 0xC0: case 0xC1: m = modrm(c, seg); b = FETCH8(); setrm(c, &m, shift(c, m.reg, getrm(c, &m, s), b, s), s); break;
        case 0xD0: case 0xD1: m = modrm(c, seg); setrm(c, &m, shift(c, m.reg, getrm(c, &m, s), 1, s), s); break;
        case 0xD2: case 0xD3: m = modrm(c, seg); setrm(c, &m, shift(c, m.reg, getrm(c, &m, s), c->r[ECX], s), s); break;
        case 0xC2: a = R16(c->eip); c->eip = pop(c); c->r[ESP] += a; break;
        case 0xC3: c->eip = pop(c); break;
        case 0xC6: case 0xC7: m = modrm(c, seg); a = FETCHI(c, s); setrm(c, &m, a, s); break;
        case 0xC8: a = R16(c->eip); c->eip += 3; x86_push(c, c->r[EBP]); c->r[EBP] = c->r[ESP]; c->r[ESP] -= a; break;
        case 0xC9: c->r[ESP] = c->r[EBP]; c->r[EBP] = pop(c); break;
        case 0xD4: b = FETCH8(); if (!b) goto bad; a = c->r[EAX] & 0xff; WR(c, EAX, (a / b) << 8 | a % b, 2); alu(c, 4, a % b, a % b, 1); break;
        case 0xD5: b = FETCH8(); a = ((c->r[EAX] & 0xff) + ((c->r[EAX] >> 8) & 0xff) * b) & 0xff; WR(c, EAX, a, 2); alu(c, 4, a, a, 1); break;
        case 0xD7: WR(c, EAX, R8(c->r[EBX] + (c->r[EAX] & 0xff)), 1); break;
        case 0xD8 ... 0xDF: if (!fpu(c, op & 7, seg)) goto bad; break;
        case 0xE0: case 0xE1: a = (int8_t)FETCH8(); if (--c->r[ECX] && ZF(c) == (op == 0xE1)) c->eip += a; break;
        case 0xE2: a = (int8_t)FETCH8(); if (--c->r[ECX]) c->eip += a; break;
        case 0xE3: a = (int8_t)FETCH8(); if (!c->r[ECX]) c->eip += a; break;
        case 0xE8: a = FETCH32(c); x86_push(c, c->eip); c->eip += a; break;
        case 0xE9: a = FETCH32(c); c->eip += a; break;
        case 0xEB: a = (int8_t)FETCH8(); c->eip += a; break;
        case 0xF5: a = get_flags(c); set_flags(c, a ^ 1, true); break;
        case 0xF6: case 0xF7:
            m = modrm(c, seg);
            if (m.reg < 2) { a = getrm(c, &m, s); b = FETCHI(c, s); alu(c, 4, a, b, s); }
            else if (m.reg == 2) setrm(c, &m, ~getrm(c, &m, s), s);
            else if (m.reg == 3) setrm(c, &m, alu(c, 5, 0, getrm(c, &m, s), s), s);
            else muldiv(c, &m, s);
            break;
        case 0xF8: case 0xF9: a = get_flags(c); set_flags(c, (a & ~1u) | (op & 1), true); break;
        case 0xFA: case 0xFB: break;
        case 0xFC: case 0xFD: c->df = op & 1; break;
        case 0xFE: case 0xFF:
            m = modrm(c, seg);
            if (m.reg < 2) { setrm(c, &m, incdec(c, getrm(c, &m, s), m.reg, s), s); break; }
            if (op == 0xFE) goto bad;
            a = getrm(c, &m, 4);
            if (m.reg == 2) { x86_push(c, c->eip); c->eip = a; }
            else if (m.reg == 4) c->eip = a;
            else if (m.reg == 6) x86_push(c, a);
            else goto bad;
            break;
        default:
        bad:
            fail("instruction not supported", start);
        }
        if (__builtin_expect(x86m.stop && x86m.error, 0)) c->eip = start;
    }
}
