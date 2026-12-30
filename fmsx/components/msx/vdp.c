// Yamaha V9938, the MSX2's video chip, which also does what the TMS9918 of the first MSX did.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Written from Yamaha's V9938 Technical Data Book and the MSX2 Technical Handbook. "Book" below is the first.
// A line is drawn in one go when its picture part starts, with the registers as they are at that moment, so a program
// that changes them between lines (split screens) gets what it asked for.
#include <string.h>
#include "internal.h"

#define V   (msx.c.vdp)
#define R   (msx.c.vdp.regs)
#define S   (msx.c.vdp.status)
#define VM  (msx.vram)
#define HOT ARC_HOT

enum { G1 = 0, T1 = 1, MC = 2, G2 = 4, G3 = 8, T2 = 9, G4 = 12, G5 = 16, G6 = 20, G7 = 28 }; // M5 M4 M3 M2 M1

static inline int mode(void) { return ((R[0] & 0x0E) << 1) | ((R[1] & 8) >> 2) | ((R[1] & 0x10) >> 4); }
static inline bool planar(int m) { return m == G6 || m == G7; }
// G6 and G7 keep even and odd bytes in the two halves of the memory
static inline uint32_t weave(uint32_t a) { return ((a >> 1) & 0xFFFF) | ((a & 1) << 16); }

static uint16_t pal[16], mix[256], sprite_g7[16], fixed[256]; // 5-6-5, high byte first
static uint32_t nibble[16]; // Four dots of a pattern as four byte masks

int vdp_lines(void) { return (R[9] & 0x80) ? 212 : 192; }
bool vdp_irq(void) { return ((S[0] & 0x80) && (R[1] & 0x20)) || ((S[1] & 1) && (R[0] & 0x10)); }

static uint16_t rgb(int r, int g, int b) // 0-7 each, native order
{
    return ((r << 2 | r >> 1) << 11) | ((g << 3 | g) << 5) | (b << 2 | b >> 1);
}
static uint16_t swap(uint16_t v) { return (v << 8) | (v >> 8); }

static void make_palette(void)
{
    uint16_t c[16];
    for (int i = 0; i < 16; i++)
        c[i] = rgb((V.palette[i][0] >> 4) & 7, V.palette[i][1] & 7, V.palette[i][0] & 7);
    int m = mode(), back = R[7] & 15;
    for (int i = 0; i < 16; i++)
        pal[i] = swap(c[i]);
    // Colour 0 shows the backdrop, unless TP makes it a colour of its own. The backdrop of G5 is two narrow dots.
    uint16_t zero[2] = {c[0], c[0]};
    if (!(R[8] & 0x20))
    {
        zero[0] = m == G5 ? c[(back >> 2) & 3] : c[back], zero[1] = m == G5 ? c[back & 3] : c[back];
        pal[0] = swap(zero[0]);
    }
    if (m == G5 || m == G6 || m == T2) // 512 dots a line on a screen of 320: each two become their mean
        for (int i = 0; i < 256; i++)
        {
            uint16_t a = i >> 4 ? c[i >> 4] : zero[0], b = i & 15 ? c[i & 15] : zero[1];
            mix[i] = swap((a & b) + (((a ^ b) & 0xF7DE) >> 1));
        }
    msx.pal_dirty = false;
}

void vdp_reset(void)
{
    static const uint8_t start[16][2] = { // What the MSX2's own ROM sets too (Handbook, table 4.5)
        {0x00, 0}, {0x00, 0}, {0x11, 6}, {0x33, 7}, {0x17, 1}, {0x27, 3}, {0x51, 1}, {0x27, 6},
        {0x71, 1}, {0x73, 3}, {0x61, 6}, {0x64, 6}, {0x11, 4}, {0x65, 2}, {0x55, 5}, {0x77, 7}};
    static const uint8_t g7[16][3] = { // Book, "Sprite colors in GRAPHIC7 mode": green, red, blue
        {0, 0, 0}, {0, 0, 2}, {0, 3, 0}, {0, 3, 2}, {3, 0, 0}, {3, 0, 2}, {3, 3, 0}, {3, 3, 2},
        {4, 7, 2}, {0, 0, 7}, {0, 7, 0}, {0, 7, 7}, {7, 0, 0}, {7, 0, 7}, {7, 7, 0}, {7, 7, 7}};
    memset(&V, 0, sizeof(V));
    memcpy(V.palette, start, sizeof(start));
    R[21] = 0x3B, R[22] = 5;
    S[2] = 0x0C, S[4] = 0xFE, S[6] = 0xFC, S[9] = 0xFE;
    V.total_lines = 262;
    for (int i = 0; i < 16; i++)
    {
        sprite_g7[i] = swap(rgb(g7[i][1], g7[i][0], g7[i][2]));
        nibble[i] = (i & 8 ? 0xFF : 0) | (i & 4 ? 0xFF00 : 0) | (i & 2 ? 0xFF0000 : 0) | (i & 1 ? 0xFF000000 : 0);
    }
    for (int i = 0; i < 256; i++) // GGGRRRBB; two bits of blue stand for 0, 2, 4 and 7
        fixed[i] = swap(rgb((i >> 2) & 7, i >> 5, (i & 3) == 3 ? 7 : (i & 3) * 2));
    msx.pal_dirty = true;
}

// ---- The command engine (Book, "Commands") ----
// A command is done at once and then counts as busy for as long as the real chip takes, so that programs that wait
// for it run at the right speed. The times are what the authors of openMSX measured on real chips
// (their text "V9938 VRAM timings"): VDP cycles for a dot or byte and for the change of line; six make a CPU cycle.

typedef struct { int width, shift, mask; bool planar; } shape_t; // Dots a line; dots a byte as a power of two

static shape_t shape(int m)
{
    switch (m)
    {
    case G5: return (shape_t){512, 2, 3, false};
    case G6: return (shape_t){512, 1, 15, true};
    case G7: return (shape_t){256, 0, 255, true};
    default: return (shape_t){256, 1, 15, false};
    }
}
static inline uint8_t *dot_byte(const shape_t *s, int x, int y)
{
    uint32_t a = s->planar ? weave(((y & 511) << 8) | (x >> s->shift)) : (((y & 1023) << 7) | (x >> s->shift));
    return VM + (a & (MSX_VRAM_SIZE - 1));
}
static inline int dot_shift(const shape_t *s, int x)
{
    return s->shift == 1 ? (~x & 1) * 4 : s->shift == 2 ? (~x & 3) * 2 : 0;
}
static inline int dot_get(const shape_t *s, int x, int y) { return (*dot_byte(s, x, y) >> dot_shift(s, x)) & s->mask; }
static inline void dot_put(const shape_t *s, int x, int y, int c, int op)
{
    uint8_t *p = dot_byte(s, x, y);
    int sh = dot_shift(s, x), d = (*p >> sh) & s->mask;
    c &= s->mask;
    if ((op & 8) && !c)
        return;
    switch (op & 7)
    {
    case 0: d = c; break;
    case 1: d &= c; break;
    case 2: d |= c; break;
    case 3: d ^= c; break;
    case 4: d = ~c & s->mask; break;
    default: return;
    }
    *p = (*p & ~(s->mask << sh)) | (d << sh);
}

#define REG9(n)  (R[n] | ((R[(n) + 1] & 1) << 8))
#define REG10(n) (R[n] | ((R[(n) + 1] & 3) << 8))
static void set_reg16(int n, int v) { R[n] = v, R[n + 1] = (v >> 8) & 3; }

static void command_busy(int cycles)
{
    V.cmd_busy = bus_line_time() + cycles / 6 + 1;
    S[2] |= 1;
}
static void command_end(void)
{
    V.cmd = 0;
    V.cmd_busy = 0;
    S[2] &= ~0x81;
}

static int across(int n, int x, int dx, int width) // How many of n fit from x to the edge of the screen
{
    int room = dx < 0 ? x + 1 : width - x;
    if (!n || n > width)
        n = width;
    return n < room ? n : room;
}

static void command_feed(uint8_t data) // The next dot or byte from the CPU: LMMC, HMMC
{
    shape_t s = shape(mode());
    int dx = (R[45] & 4) ? -1 : 1, dy = (R[45] & 8) ? -1 : 1;
    if (V.cmd == 0xB)
        dot_put(&s, V.cx, V.cy, data, R[46] & 15);
    else
        *dot_byte(&s, V.cx, V.cy) = data, dx <<= s.shift;
    V.cx += dx;
    if (--V.cnx)
        return;
    int x = REG9(36), nx = REG9(40);
    V.cnx = V.cmd == 0xB ? across(nx, x, dx, s.width) : across(nx >> s.shift, x >> s.shift, dx, s.width >> s.shift);
    V.cx = x;
    V.cy += dy;
    set_reg16(38, V.cy);
    if (!--V.cny || V.cy > 1023)
        command_end();
    set_reg16(42, V.cny);
}

static void command_fetch(void) // The next dot for the CPU: LMCM
{
    shape_t s = shape(mode());
    if (!V.cny || V.cy > 1023)
    {
        command_end();
        return;
    }
    int dx = (R[45] & 4) ? -1 : 1, dy = (R[45] & 8) ? -1 : 1;
    S[7] = dot_get(&s, V.cx, V.cy);
    V.cx += dx;
    if (--V.cnx)
        return;
    V.cx = REG9(32);
    V.cnx = across(REG9(40), V.cx, dx, s.width);
    V.cy += dy;
    V.cny--;
    set_reg16(34, V.cy), set_reg16(42, V.cny);
}

static void HOT command_start(void)
{
    int cmd = R[46] >> 4, op = R[46] & 15, arg = R[45], m = mode();
    command_end();
    if (cmd < 4 || (m != G4 && m != G5 && m != G6 && m != G7)) // STOP, or a mode without commands
        return;
    shape_t s = shape(m);
    int sx = REG9(32), sy = REG10(34), dx = REG9(36), dy = REG10(38), nx = REG9(40), ny = REG10(42), color = R[44];
    int ix = (arg & 4) ? -1 : 1, iy = (arg & 8) ? -1 : 1, time = 0;
    if (!ny)
        ny = 1024;
    sx &= s.width - 1, dx &= s.width - 1;

    switch (cmd)
    {
    case 0x4: // POINT
        S[7] = dot_get(&s, sx, sy);
        break;
    case 0x5: // PSET
        dot_put(&s, dx, dy, color, op);
        break;
    case 0x6: // SRCH
    {
        bool until_other = arg & 2;
        S[2] &= ~0x10;
        for (; sx >= 0 && sx < s.width; sx += ix, time += 88)
            if ((dot_get(&s, sx, sy) == (color & s.mask)) != until_other)
            {
                S[2] |= 0x10;
                break;
            }
        S[8] = sx, S[9] = 0xFE | ((sx >> 8) & 1);
        break;
    }
    case 0x7: // LINE
    {
        ny = REG10(42);
        int err = (nx - 1) >> 1;
        for (int i = 0; i <= nx; i++)
        {
            dot_put(&s, dx, dy, color, op);
            time += 112;
            if (arg & 1) dy += iy; else dx += ix;
            err -= ny;
            if (err < 0)
            {
                err += nx, time += 32;
                if (arg & 1) dx += ix; else dy += iy;
            }
            if (dx < 0 || dx >= s.width || dy < 0)
                break;
        }
        set_reg16(38, dy);
        break;
    }
    case 0x8: // LMMV: fill dots
    {
        int n = across(nx, dx, ix, s.width);
        for (; ny && dy >= 0; ny--, dy += iy, time += 64 + n * 96)
            for (int i = 0, x = dx; i < n; i++, x += ix)
                dot_put(&s, x, dy, color, op);
        break;
    }
    case 0x9: // LMMM: copy dots
    {
        int n = across(nx, dx, ix, s.width), n2 = across(nx, sx, ix, s.width);
        if (n2 < n)
            n = n2;
        for (; ny && dy >= 0 && sy >= 0; ny--, dy += iy, sy += iy, time += 64 + n * 120)
            for (int i = 0, x = dx, x2 = sx; i < n; i++, x += ix, x2 += ix)
                dot_put(&s, x, dy, dot_get(&s, x2, sy), op);
        set_reg16(34, sy);
        break;
    }
    case 0xC: // HMMV: fill bytes
    case 0xD: // HMMM: copy bytes
    case 0xE: // YMMM: copy bytes up or down, as far as the edge of the screen
    {
        int bytes = s.width >> s.shift, x0 = (dx) >> s.shift, x1 = cmd == 0xE ? x0 : sx >> s.shift;
        int n = across(cmd == 0xE ? 0 : nx >> s.shift, x0, ix, bytes);
        if (cmd == 0xD)
        {
            int n2 = across(nx >> s.shift, x1, ix, bytes);
            if (n2 < n)
                n = n2;
        }
        for (; ny && dy >= 0 && (cmd == 0xC || sy >= 0); ny--, dy += iy, sy += iy)
        {
            if (!s.planar)
            {
                uint8_t *to = VM + ((dy & 1023) << 7) + x0;
                const uint8_t *from = VM + ((sy & 1023) << 7) + x1;
                if (cmd == 0xC)
                    memset(ix > 0 ? to : to - n + 1, color, n);
                else
                    for (int i = 0; i < n; i++, to += ix, from += ix)
                        *to = *from;
            }
            else
                for (int i = 0, x = x0 << s.shift, x2 = x1 << s.shift; i < n; i++, x += ix << s.shift, x2 += ix << s.shift)
                    *dot_byte(&s, x, dy) = cmd == 0xC ? color : *dot_byte(&s, x2, sy);
            time += cmd == 0xC ? 56 + n * 48 : cmd == 0xD ? 64 + n * 88 : n * 64;
        }
        if (cmd != 0xC)
            set_reg16(34, sy);
        break;
    }
    case 0xA: // LMCM: dots to the CPU
        V.cmd = cmd, V.cx = sx, V.cy = sy, V.cny = ny, V.cnx = across(nx, sx, ix, s.width);
        S[2] |= 0x81;
        command_fetch();
        return;
    case 0xB: // LMMC, HMMC: dots or bytes from the CPU. The first is already in R#44.
    case 0xF:
        V.cmd = cmd, V.cx = dx, V.cy = dy, V.cny = ny;
        V.cnx = cmd == 0xB ? across(nx, dx, ix, s.width) : across(nx >> s.shift, dx >> s.shift, ix, s.width >> s.shift);
        S[2] |= 0x81;
        command_feed(color);
        return;
    }
    if (cmd >= 8)
        set_reg16(38, dy), set_reg16(42, ny);
    command_busy(time);
}

// ---- Ports (Book, "Basic input and output") ----

static void step_address(void)
{
    V.addr = (V.addr + 1) & 0x3FFF;
    if (!V.addr && (R[0] & 0x0C)) // The modes the TMS9918 has stay inside their 16 KB
        R[14] = (R[14] + 1) & 7;
}
static inline uint8_t *cpu_byte(void)
{
    uint32_t a = ((R[14] & 7) << 14) | V.addr;
    return VM + (planar(mode()) ? weave(a) : a);
}

static void set_register(int n, uint8_t v)
{
    if (n >= 47)
        return;
    uint8_t old = R[n];
    R[n] = v;
    switch (n)
    {
    case 0: case 1:
        bus_irq(vdp_irq());
        // fall through
    case 7: case 8:
        if (old != v)
            msx.pal_dirty = true;
        break;
    case 13:
        V.blink = (v & 0xF0) != 0, V.blink_count = (v >> 4) * 10;
        break;
    case 14: R[14] &= 7; break;
    case 16: R[16] &= 15, V.pal_latched = 0; break;
    case 44:
        if (V.cmd == 0xB || V.cmd == 0xF)
            command_feed(v);
        break;
    case 46: command_start(); break;
    }
}

void vdp_out(int port, uint8_t v)
{
    switch (port & 3)
    {
    case 0:
        V.latched = 0;
        *cpu_byte() = V.read_ahead = v;
        step_address();
        break;
    case 1:
        if (!V.latched)
        {
            V.latch = v, V.latched = 1;
            break;
        }
        V.latched = 0;
        if (v & 0x80)
            set_register(v & 0x3F, V.latch);
        else
        {
            V.addr = ((v & 0x3F) << 8) | V.latch;
            if (!(v & 0x40))
                V.read_ahead = *cpu_byte(), step_address();
        }
        break;
    case 2:
        if (!V.pal_latched)
        {
            V.pal_latch = v, V.pal_latched = 1;
            break;
        }
        V.palette[R[16]][0] = V.pal_latch, V.palette[R[16]][1] = v;
        V.pal_latched = 0;
        R[16] = (R[16] + 1) & 15;
        msx.pal_dirty = true;
        break;
    case 3:
        if ((R[17] & 0x3F) != 17)
            set_register(R[17] & 0x3F, v);
        if (!(R[17] & 0x80))
            R[17] = (R[17] + 1) & 0x3F;
        break;
    }
}

uint8_t vdp_in(int port)
{
    uint8_t v;
    switch (port & 3)
    {
    case 0:
        V.latched = 0;
        v = V.read_ahead;
        V.read_ahead = *cpu_byte();
        step_address();
        return v;
    case 1:
        V.latched = 0;
        int n = R[15] & 15;
        if (n > 9)
            return 0xFF;
        v = S[n];
        switch (n)
        {
        case 0:
            S[0] &= 0x1F;
            bus_irq(vdp_irq());
            break;
        case 1:
            S[1] &= ~1;
            bus_irq(vdp_irq());
            break;
        case 2:
            // The slice of the picture part of a line ends where the picture does
            v |= (V.hblank ? 0x20 : 0) | (V.field ? 2 : 0) | (V.line >= vdp_lines() ? 0x40 : 0);
            if ((v & 1) && !V.cmd && V.cmd_busy <= bus_line_time())
                S[2] &= ~1, v &= ~1;
            break;
        case 5: S[3] = S[5] = 0, S[4] = 0xFE, S[6] = 0xFC; break;
        case 7:
            if (V.cmd == 0xA)
                command_fetch();
            break;
        }
        return v;
    default:
        return 0xFF;
    }
}

// ---- Time ----

void vdp_frame_start(void)
{
    V.total_lines = (R[9] & 2) ? 313 : 262;
    V.field ^= 1;
    if (R[13] && V.blink_count && !--V.blink_count) // Ten pictures a step (Book, R#13)
    {
        V.blink ^= 1;
        V.blink_count = (V.blink ? R[13] >> 4 : R[13] & 15) * 10;
        if (!V.blink_count) // One of the two times is nothing: stay with the other
            V.blink ^= 1;
    }
}

void vdp_line_start(int line, int total)
{
    V.line = line;
    V.hblank = 1;
    if (V.cmd_busy && (V.cmd_busy -= MSX_LINE_CYCLES) <= 0)
    {
        V.cmd_busy = 0;
        if (!V.cmd)
            S[2] &= ~1;
    }
    if (line == vdp_lines())
        S[0] |= 0x80;
    if (!(R[0] & 0x10))
        S[1] &= ~1; // Without its interrupt the flag only says "this is the line"
    int ended = line ? line - 1 : total - 1;
    if (ended < 256 && ((ended + R[23]) & 255) == R[19])
        S[1] |= 1;
    bus_irq(vdp_irq());
}

// ---- Drawing ----

static uint8_t dots[256 + 16] __attribute__((aligned(4))), sprites[256 + 64], owner[256 + 64], solid[256 + 64];

static inline void put8(uint8_t *p, uint8_t pattern, uint8_t fg, uint8_t bg)
{
    uint32_t f = fg * 0x01010101u, b = bg * 0x01010101u, x = f ^ b;
    ((uint32_t *)p)[0] = b ^ (x & nibble[pattern >> 4]);
    ((uint32_t *)p)[1] = b ^ (x & nibble[pattern & 15]);
}

static bool HOT sprite_row(int line, int m) // Into sprites[] from 32: bit 7 set where one shows. Returns whether any does.
{
    bool two = m >= G3, tp = R[8] & 0x20;
    int size = (R[1] & 2) ? 16 : 8, mag = R[1] & 1, high = size << mag, most = two ? 8 : 4, stop = two ? 216 : 208;
    uint32_t table = ((R[11] & 3) << 15) | (R[5] << 7), shapes = (R[6] & 0x3F) << 11;
    uint32_t colors = 0;
    bool woven = planar(m);
    if (two)
        colors = table & 0x1FC00, table = colors | 0x200;
#define VB(a) VM[woven ? weave(a) : (a)]
    int found[8], count = 0, n;
    for (n = 0; n < 32; n++)
    {
        int y = VB(table + n * 4);
        if (y == stop)
            break;
        if (((line - y - 1) & 255) >= high)
            continue;
        if (count == most)
        {
            if (!(S[0] & 0x40))
                S[0] = (S[0] & 0xA0) | 0x40 | n;
            break;
        }
        found[count++] = n;
    }
    if (!(S[0] & 0x40))
        S[0] = (S[0] & 0xE0) | (n < 32 ? n : 31);
    if (!count)
        return false;

    memset(sprites, 0, sizeof(sprites));
    memset(owner, 0, sizeof(owner));
    memset(solid, 0, sizeof(solid));
    int group = 0;
    for (int i = 0; i < count; i++)
    {
        uint32_t a = table + found[i] * 4;
        int row = ((line - VB(a) - 1) & 255) >> mag, x = VB(a + 1);
        int attr = two ? VB(colors + found[i] * 16 + row) : VB(a + 3), color = attr & 15;
        bool mixes = two && (attr & 0x40); // CC: its colour is added to the sprite before it
        if (!mixes)
            group++;
        else if (!group)
            continue; // Nothing to add it to: not shown
        int shape = VB(a + 2);
        uint32_t p = shapes + (size == 16 ? shape & 0xFC : shape) * 8 + row;
        unsigned bits = VB(p) << 8;
        if (size == 16)
            bits |= VB(p + 16);
        bool shows = color || tp, touches = two ? shows && !(attr & 0x60) : true;
        if (attr & 0x80)
            x -= 32;
        uint8_t dot = 0x80 | color;
        for (int k = 32 + x; bits & 0xFFFF; bits <<= 1, k += 1 << mag)
        {
            if (!(bits & 0x8000))
                continue;
            for (int j = k; j <= k + mag; j++)
            {
                if (j >= 288)
                    break;
                if (touches && j >= 32)
                {
                    if (solid[j] && !(S[0] & 0x20))
                    {
                        S[0] |= 0x20;
                        int cx = j - 32 + 12, cy = line + 8;
                        S[3] = cx, S[4] = 0xFE | (cx >> 8), S[5] = cy, S[6] = 0xFC | ((cy >> 8) & 1);
                    }
                    solid[j] = 1;
                }
                if (!shows)
                    continue;
                if (!owner[j])
                    owner[j] = group, sprites[j] = dot;
                else if (mixes && owner[j] == group)
                    sprites[j] |= dot;
            }
        }
    }
    return true;
#undef VB
}

void HOT vdp_line_draw(uint16_t *out)
{
    int m = mode(), y = (V.line + R[23]) & 255;
    V.hblank = 0;
    bool shown = R[1] & 0x40;
    bool any = shown && m != T1 && m != T2 && !(R[8] & 2) && sprite_row(y, m);
    if (!out)
        return;
    if (msx.pal_dirty)
        make_palette();
    if (!shown)
    {
        vdp_border(out);
        return;
    }

    const uint16_t *lut = pal;
    uint32_t names = (R[2] & 0x7F) << 10, patterns = (R[4] & 0x3F) << 11, colors = ((R[10] & 7) << 14) | (R[3] << 6);
    // The second page of a pair takes turns with the first, by time (R#13) or by field (R#9)
    bool other_page = (R[13] && V.blink) || ((R[9] & 4) && !V.field);
    int back = R[7] & 15;
    switch (m)
    {
    case T1:
    {
        const uint8_t *name = VM + names + (y >> 3) * 40, *font = VM + patterns + (y & 7);
        memset(dots, back, 8);
        uint8_t *d = dots + 8;
        for (int i = 0; i < 40; i++, d += 6)
        {
            uint8_t eight[8] __attribute__((aligned(4))); // Six dots a letter do not start at whole words
            put8(eight, font[name[i] * 8], R[7] >> 4, back);
            memcpy(d, eight, 6);
        }
        memset(dots + 248, back, 8);
        break;
    }
    case T2:
    {
        const uint8_t *name = VM + ((R[2] & 0x7C) << 10) + (y >> 3) * 80, *font = VM + patterns + (y & 7);
        const uint8_t *flash = VM + (((R[10] & 7) << 14) | ((R[3] & 0xF8) << 6)) + (y >> 3) * 10;
        memset(dots, back * 0x11, 8);
        uint8_t *d = dots + 8;
        for (int i = 0; i < 80; i++, d += 3)
        {
            int c = R[7], bits = font[name[i] * 8];
            if (V.blink && R[13] && (flash[i >> 3] & (0x80 >> (i & 7))))
                c = R[12];
            int fg = c >> 4, bg = c & 15;
            for (int k = 0; k < 3; k++, bits <<= 2)
                d[k] = ((bits & 0x80 ? fg : bg) << 4) | (bits & 0x40 ? fg : bg);
        }
        memset(dots + 248, back * 0x11, 8);
        lut = mix;
        break;
    }
    case MC: case MC | G2:
    {
        const uint8_t *name = VM + names + (y >> 3) * 32, *block = VM + patterns + ((y >> 2) & 7);
        for (int i = 0; i < 32; i++)
            put8(dots + i * 8, 0xF0, block[name[i] * 8] >> 4, block[name[i] * 8] & 15);
        break;
    }
    case G2: case G3:
    {
        const uint8_t *name = VM + names + (y >> 3) * 32;
        uint32_t pmask = patterns | 0x7FF, cmask = colors | 0x3F, row = 0x1E000 | ((y & 0xC0) << 5) | (y & 7);
        for (int i = 0; i < 32; i++)
        {
            uint32_t a = row | (name[i] << 3);
            uint8_t c = VM[a & cmask];
            put8(dots + i * 8, VM[a & pmask], c >> 4, c & 15);
        }
        break;
    }
    case G4: case G5:
    {
        uint32_t a = (names | 0x3FF) & (0x18000 | (y << 7));
        if (other_page)
            a &= ~0x8000;
        const uint8_t *p = VM + a;
        if (m == G4)
            for (int i = 0; i < 128; i++)
                dots[i * 2] = p[i] >> 4, dots[i * 2 + 1] = p[i] & 15;
        else
        {
            for (int i = 0; i < 128; i++)
            {
                int v = p[i];
                dots[i * 2] = ((v >> 2) & 0x30) | ((v >> 4) & 3), dots[i * 2 + 1] = ((v << 2) & 0x30) | (v & 3);
            }
            lut = mix;
        }
        break;
    }
    case G6: case G7:
    {
        uint32_t a = ((names << 1) | 0x7FF) & (0x10000 | (y << 8));
        if (other_page)
            a &= ~0x10000;
        const uint8_t *even = VM + (a >> 1), *odd = even + 0x10000;
        for (int i = 0; i < 128; i++)
            dots[i * 2] = even[i], dots[i * 2 + 1] = odd[i];
        lut = m == G6 ? mix : fixed;
        break;
    }
    default: // G1, and the mixtures of modes that nobody documents
    {
        const uint8_t *name = VM + names + (y >> 3) * 32, *font = VM + patterns + (y & 7), *color = VM + colors;
        for (int i = 0; i < 32; i++)
        {
            uint8_t c = color[name[i] >> 3];
            put8(dots + i * 8, font[name[i] * 8], c >> 4, c & 15);
        }
        break;
    }
    }

    int shift = R[18] & 15; // Moves the picture sideways: 1 to 7 left, 15 to 8 right
    shift = shift < 8 ? -shift : 16 - shift;
    if (any && m != G7)
        for (int i = 0; i < 256; i++)
        {
            int v = sprites[32 + i];
            if (v)
                dots[i] = m == G6 ? (v & 15) * 0x11 : m == G5 ? ((v & 0x0C) << 2) | (v & 3) : v & 15;
        }
    if (shift)
        vdp_border(out);
    int from = shift < 0 ? -shift : 0, to = shift > 0 ? 256 - shift : 256;
    uint16_t *o = out + shift;
    for (int i = from; i < to; i++)
        o[i] = lut[dots[i]];
    if (any && m == G7)
        for (int i = from; i < to; i++)
            if (sprites[32 + i])
                o[i] = sprite_g7[sprites[32 + i] & 15];
}

void HOT vdp_border(uint16_t *out)
{
    if (msx.pal_dirty)
        make_palette();
    int m = mode(), back = R[7] & 15;
    uint16_t c = m == G7 ? fixed[R[7]] : m == G5 ? mix[((back & 12) << 2) | (back & 3)] : pal[back];
    for (int i = 0; i < MSX_WIDTH; i++)
        out[i] = c;
}
