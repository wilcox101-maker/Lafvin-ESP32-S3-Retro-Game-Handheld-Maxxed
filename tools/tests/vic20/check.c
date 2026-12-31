// Checks the kit's VIC-20 without Commodore's ROM files: the programs in here are made on the spot and stand in the
// KERNAL's place. See build.sh.   check [ROMFOLDER] also starts BASIC, if basic.rom, kernal.rom, chars.rom are there.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"

static uint8_t pixels[VIC_WIDTH * VIC_TALL] __attribute__((aligned(4)));
static int failed, passed;
#define CHECK(ok, ...) do { if (ok) passed++; else failed++, printf("FAIL line %d: ", __LINE__), printf(__VA_ARGS__), printf("\n"); } while (0)
#define M vic.mem
#define C vic.c

static int16_t sound[4000];
static int sounds;
static void frames(int n) { while (n--) vic_run_frame(pixels), sounds = vic_audio(sound, 4000); }

// ---- A small assembler: bytes, labels by address ----
static uint8_t kernal[0x2000 + 16], chars[0x1000], basic[0x2000];
static int pc;
static void org(int a) { pc = a; }
static void put(int v) { kernal[pc++ - 0xE000] = v; }
static void assemble(const int *code, size_t n) { while (n--) put(*code++); }
#define ASM(...) assemble((const int[]){__VA_ARGS__}, sizeof((const int[]){__VA_ARGS__}) / sizeof(int))
#define W(a) (a) & 0xFF, (a) >> 8
#define STA(value, address) 0xA9, value, 0x8D, W(address)
#define STOPS 0x4C, W(0xE700) // An endless loop stands there

static void blank_kernal(void)
{
    memset(kernal, 0xEA, 0x2000);
    org(0xE700), ASM(0x4C, W(0xE700));
    org(0xE7F0), ASM(0x40); // RTI
    org(0xFFFA), ASM(W(0xE7F0), W(0xE000), W(0xE7F0));
}
static void boot(int standard, int ram)
{
    vic_set_rom(VIC_ROM_BASIC, basic, sizeof(basic));
    vic_set_rom(VIC_ROM_KERNAL, kernal, 0x2000);
    vic_set_rom(VIC_ROM_CHARS, chars, sizeof(chars));
    vic_reset(standard, ram);
}

// ---- Processor ----

static int run_one(const uint8_t *code, int n, int x, int y) // Cycles of one instruction at 1000h
{
    memset(M, 0, 0x2000);
    memcpy(M + 0x1000, code, n);
    M[0x20] = 0x00, M[0x21] = 0x14, M[0x30] = 0xF0, M[0x31] = 0x14; // Pointers to 1400h and 14F0h
    C.a = 0x11, C.x = x, C.y = y, C.s = 0xF0, C.p = 0x20, C.pc = 0x1000, C.jammed = 0, C.nmi = 0, C.now = 100;
    int start = C.now;
    cpu_run(start + 1);
    return C.now - start;
}

static void check_cycles(void)
{
    // From the 6502's data sheet and, for what it leaves out, VICE's list; the KIL codes are 0
    static const char want[] =
        "7608335532224466" "2508446624274477" "6608335542224466" "2508446624274477"
        "6608335532223466" "2508446624274477" "6608335542225466" "2508446624274477"
        "2626333322224444" "2606444425255555" "2626333322224444" "2505444424244444"
        "2628335522224466" "2508446624274477" "2628335522224466" "2508446624274477";
    for (int op = 0; op < 256; op++)
    {
        if ((op & 0x1F) == 0x12 || ((op & 0x9F) == 0x02))
        {
            uint8_t code[] = {op};
            run_one(code, 1, 0, 0);
            CHECK(C.jammed, "%02X does not stop", op);
            continue;
        }
        uint8_t code[] = {op, 0x20, 0x14};
        int got = run_one(code, 3, 0, 0), w = want[op] - '0';
        if ((op & 0x1F) == 0x10) // Branches: 2, 3 taken, 4 into another page
        {
            uint8_t near[] = {op, 0x20}, far[] = {op, 0x80};
            int a, b;
            C.p = 0x20;
            got = run_one(near, 2, 0, 0), w = (op & 0x20) ? 2 : 3; // With all flags off
            CHECK(got == w, "branch %02X takes %d, not %d", op, got, w);
            a = run_one(far, 2, 0, 0), b = (op & 0x20) ? 2 : 4;
            CHECK(a == b, "branch %02X into another page takes %d, not %d", op, a, b);
            continue;
        }
        CHECK(got == w, "%02X takes %d, not %d", op, got, w);
        // With an index that leaves the page: reads take one more
        uint8_t cross[] = {op, 0x30, 0x14};
        int mode = op & 0x1F;
        bool store = (op & 0xE0) == 0x80, change = (op & 3) == 3 && (op & 0xC0) != 0x80;
        if (mode == 0x11 || mode == 0x13 || mode == 0x19 || mode == 0x1B || mode >= 0x1C)
        {
            if (mode != 0x11 && mode != 0x13)
                cross[1] = 0xF0;
            got = run_one(cross, 3, 0x20, 0x20);
            bool more = !store && !change && !((op & 0x1F) == 0x1E && (op & 0xE0) != 0xA0);
            CHECK(got == w + more, "%02X over a page takes %d, not %d", op, got, w + more);
        }
    }
}

static int calculate(int op, int a, int b, int p)
{
    M[0x1000] = op, M[0x1001] = b;
    C.a = a, C.p = 0x20 | p, C.pc = 0x1000, C.now = 0;
    cpu_run(1);
    return C.a | (C.p & 0xC3) << 8;
}

static void check_sums(void)
{
    int bad[4] = {0};
    for (int a = 0; a < 256; a++)
        for (int b = 0; b < 256; b++)
            for (int c = 0; c < 2; c++)
            {
                int s = a + b + c, v = (int8_t)a + (int8_t)b + c, r = calculate(0x69, a, b, c);
                int f = (s & 0x80) | (v < -128 || v > 127 ? 0x40 : 0) | ((s & 0xFF) ? 0 : 2) | (s > 255);
                bad[0] += r != ((s & 0xFF) | f << 8);
                s = a - b - !c, v = (int8_t)a - (int8_t)b - !c, r = calculate(0xE9, a, b, c);
                f = (s & 0x80) | (v < -128 || v > 127 ? 0x40 : 0) | ((s & 0xFF) ? 0 : 2) | (s >= 0);
                bad[1] += r != ((s & 0xFF) | f << 8);
                if ((a & 15) > 9 || (b & 15) > 9 || a > 0x99 || b > 0x99)
                    continue;
                int da = (a >> 4) * 10 + (a & 15), db = (b >> 4) * 10 + (b & 15), d = da + db + c;
                r = calculate(0x69, a, b, c | 8);
                bad[2] += (r & 0xFF) != ((d / 10 % 10) << 4 | d % 10) || (r >> 8 & 1) != (d > 99);
                d = da - db - !c;
                r = calculate(0xE9, a, b, c | 8);
                int m = (d + 100) % 100;
                bad[3] += (r & 0xFF) != (m / 10 << 4 | m % 10) || (r >> 8 & 1) != (d >= 0);
            }
    CHECK(!bad[0], "%d sums are wrong", bad[0]);
    CHECK(!bad[1], "%d differences are wrong", bad[1]);
    CHECK(!bad[2], "%d decimal sums are wrong", bad[2]);
    CHECK(!bad[3], "%d decimal differences are wrong", bad[3]);
}

static void check_program(void) // A program that uses the stack, pointers and subroutines: sorts 200 bytes
{
    blank_kernal();
    org(0xE000);
    ASM(0xA2, 0xFF, 0x9A,           // LDX #FF, TXS
        0xA0, 0x00,                 // outer: LDY #0
        0x84, 0x10,                 // STY swapped
        0xB9, W(0x1000),            // inner: LDA 1000,Y
        0xD9, W(0x1001),            // CMP 1001,Y
        0x90, 0x09, 0xF0, 0x07,     // BCC, BEQ next
        0x20, W(0xE100),            // JSR swap
        0xA9, 0x01, 0x85, 0x10,     // swapped = 1
        0xC8, 0xC0, 199, 0xD0, 0xEA, // next: INY, CPY #199, BNE inner
        0xA5, 0x10, 0xD0, 0xE2,     // BNE outer
        STA(0x55, 0x0200), STOPS);
    org(0xE100);
    ASM(0x48, 0xB9, W(0x1001), 0x99, W(0x1000), 0x68, 0x99, W(0x1001), 0x60);
    boot(VIC_PAL, 0);
    int count[256] = {0}, wrong = 0;
    for (int i = 0; i < 200; i++)
        count[M[0x1000 + i] = i * 77 + 13]++;
    frames(150);
    CHECK(M[0x200] == 0x55, "the sorting program did not end");
    for (int i = 0; i < 200; i++)
        count[M[0x1000 + i]]--, wrong += i && M[0x1000 + i] < M[0xFFF + i];
    for (int i = 0; i < 256; i++)
        wrong += count[i] != 0;
    CHECK(!wrong, "%d bytes are not sorted", wrong);
}

// ---- Timers, interrupts, ports ----

static void check_timers(void)
{
    blank_kernal();
    org(0xE000);
    ASM(0xA2, 0xFF, 0x9A, STA(0x40, 0x912B), STA(0xC0, 0x912E), STA(0xE6, 0x9124), STA(0x03, 0x9125), 0x58, STOPS); // 998 + 2 cycles
    org(0xE7F0);
    ASM(0x48, 0xEE, W(0x0200), 0xD0, 0x03, 0xEE, W(0x0201), 0xAD, W(0x9124), 0x68, 0x40);
    boot(VIC_PAL, 0);
    frames(1);
    int before = M[0x200] | M[0x201] << 8;
    frames(100);
    int n = (M[0x200] | M[0x201] << 8) - before, want = 100 * 71 * 312 / 1000;
    CHECK(abs(n - want) <= 1, "timer 1 gave %d interrupts, not %d", n, want);

    // Once only, and read back; timer 2 too
    org(0xE000);
    ASM(0xA2, 0xFF, 0x9A, STA(0, 0x912B), STA(0xE0, 0x912E), STA(100, 0x9124), STA(0, 0x9125), 0x58, STOPS);
    boot(VIC_PAL, 0);
    frames(3);
    CHECK(M[0x200] == 1, "one shot gave %d interrupts", M[0x200]);
    org(0xE000);
    ASM(0x78, STA(50, 0x9128), STA(0, 0x9129), 0xAD, W(0x9128), 0x85, 0x40, 0xAD, W(0x912D), 0x85, 0x41, // Too early
        0xA2, 10, 0xCA, 0xD0, 0xFD, 0xAD, W(0x912D), 0x85, 0x42, 0xAD, W(0x9128), 0xAD, W(0x912D), 0x85, 0x43, STOPS);
    boot(VIC_PAL, 0);
    frames(1);
    CHECK(M[0x40] == 50 - 3, "timer 2 reads %d four cycles after it was set", M[0x40]); // Written in cycle 0, 50 in cycle 1
    CHECK(!(M[0x41] & 0x20) && (M[0x42] & 0x20) && !(M[0x43] & 0x20), "timer 2 flags %02X %02X %02X", M[0x41], M[0x42], M[0x43]);

    // RESTORE: the first VIA's interrupt is the NMI, which SEI cannot stop
    org(0xE000);
    ASM(0x78, STA(0x82, 0x911E), STA(0, 0x911C), STOPS);
    org(0xE7F0), ASM(0xEE, W(0x0200), 0x2C, W(0x9111), 0x40);
    boot(VIC_PAL, 0);
    frames(2);
    CHECK(M[0x200] == 0, "NMI without a key");
    vic_key(VIC_KEY_RESTORE, true), frames(3), vic_key(VIC_KEY_RESTORE, false), frames(2);
    CHECK(M[0x200] == 1, "RESTORE gave %d NMIs", M[0x200]);
}

static void check_keys(void)
{
    blank_kernal();
    org(0xE000); // Reads the rows of each column to 40h, then the columns of each row to 48h, then the joystick to 50h
    ASM(0x78, STA(0xFF, 0x9122), STA(0, 0x9123), 0xA0, 0, 0xA9, 0xFE, 0x85, 0x20,
        0xA5, 0x20, 0x8D, W(0x9120), 0xAD, W(0x9121), 0x99, W(0x40), 0x38, 0x26, 0x20, 0xC8, 0xC0, 8, 0xD0, 0xED,
        STA(0, 0x9122), STA(0xFF, 0x9123), 0xA0, 0, 0xA9, 0xFE, 0x85, 0x20,
        0xA5, 0x20, 0x8D, W(0x9121), 0xAD, W(0x9120), 0x99, W(0x48), 0x38, 0x26, 0x20, 0xC8, 0xC0, 8, 0xD0, 0xED,
        STA(0, 0x9113), STA(0xFF, 0x9121), STA(0x7F, 0x9122), 0xAD, W(0x911F), 0x85, 0x50, 0xAD, W(0x9120), 0x85, 0x51, 0x4C, W(0xE000));
    boot(VIC_PAL, 0);
    int wrong = 0;
    for (int key = 0; key < 64; key++)
    {
        vic_keys_release(), vic_key(key, true), frames(1);
        for (int i = 0; i < 8; i++)
            wrong += M[0x40 + i] != (uint8_t)(i == key >> 3 ? ~(1 << (key & 7)) : 0xFF), wrong += M[0x48 + i] != (uint8_t)(i == (key & 7) ? ~(1 << (key >> 3)) : 0xFF);
    }
    CHECK(!wrong, "%d readings of the keyboard are wrong", wrong);
    vic_keys_release();
    static const struct {int bit, a, b;} stick[] = {{VIC_JOY_UP, 4, 0}, {VIC_JOY_DOWN, 8, 0}, {VIC_JOY_LEFT, 16, 0}, {VIC_JOY_RIGHT, 0, 128}, {VIC_JOY_FIRE, 32, 0}};
    for (int i = 0; i < 5; i++)
    {
        vic_joystick(stick[i].bit), frames(1);
        CHECK((uint8_t)~M[0x50] == stick[i].a && (~M[0x51] & 0x80) == stick[i].b, "joystick %d reads %02X %02X", i, M[0x50], M[0x51]);
    }
    vic_joystick(0);
    CHECK(vic_key_of('A') == VIC_KEY(2, 1) && vic_key_of('8') == VIC_KEY(7, 3) && vic_key_of(' ') == VIC_KEY_SPACE && vic_key_of('~') < 0, "names of keys");
}

// ---- Picture ----

static int at(int x, int y) { return pixels[y * VIC_WIDTH + x]; }

static void screen_setup(int standard, int r2, int r3, int r15)
{
    static const uint8_t pal[] = {12, 38}, ntsc[] = {5, 25};
    blank_kernal();
    org(0xE000);
    const uint8_t *o = standard == VIC_NTSC ? ntsc : pal;
    int regs[16] = {o[0], o[1], r2, r3, 0, 0xF0, 0, 0, 0, 0, 0, 0, 0, 0, 0x60, r15}; // Screen at 1E00h with bit 7 of r2, letters 8000h
    for (int i = 0; i < 16; i++)
        put(0xA9), put(regs[i]), put(0x8D), put(i), put(0x90);
    put(0x4C), put(0), put(0xE7);
    boot(standard, 0);
}

static void check_picture(void)
{
    for (int standard = 0; standard < 2; standard++)
    {
        screen_setup(standard, 22 | 0x80, 23 << 1, 0x1B); // White paper, cyan border
        memset(M + 0x1E00, 1, 506);
        memset(M + 0x9600, 6, 506);
        memset(chars, 0, sizeof(chars));
        static const uint8_t shape[8] = {0x80, 0x01, 0xFF, 0, 0, 0, 0, 0x18};
        memcpy(chars + 8, shape, 8);
        vic_set_rom(VIC_ROM_CHARS, chars, sizeof(chars));
        frames(2);
        int left = VIC_WIDTH, right = 0, top = VIC_HEIGHT, bottom = 0, other = 0;
        for (int y = 0; y < VIC_HEIGHT; y++)
            for (int x = 0; x < VIC_WIDTH; x++)
                if (at(x, y) != 3)
                {
                    left = x < left ? x : left, right = x > right ? x : right, top = y < top ? y : top, bottom = y > bottom ? y : bottom;
                    other += at(x, y) != 1 && at(x, y) != 6;
                }
        CHECK(right - left == 175 && bottom - top == 183 && !other, "the picture is %d x %d with %d strange points", right - left + 1, bottom - top + 1, other);
        CHECK(left == 20 && abs(top - 28) <= 1, "the picture starts at %d, %d", left, top);
        int wrong = 0;
        for (int y = 0; y < 184; y++)
            for (int x = 0; x < 176; x++)
                wrong += at(left + x, top + y) != (shape[y & 7] << (x & 7) & 0x80 ? 6 : 1);
        CHECK(!wrong, "%d points of the letters are wrong", wrong);
    }
    // Inverse for all, and four colours in one letter
    screen_setup(VIC_PAL, 22 | 0x80, 23 << 1, 0x13);
    memset(M + 0x1E00, 1, 506), memset(M + 0x9600, 6, 506);
    M[0x9600 + 1] = 8 | 5;
    chars[8] = 0x1B; // 0 1 2 3
    vic_set_rom(VIC_ROM_CHARS, chars, sizeof(chars));
    frames(2);
    CHECK(at(20, 28) == 6 && at(20 + 3, 28) == 1, "inverse shows %d %d", at(20, 28), at(23, 28));
    CHECK(at(28, 28) == 1 && at(30, 28) == 3 && at(32, 28) == 5 && at(34, 28) == 6 && at(35, 28) == 6, "four colours: %d %d %d %d", at(28, 28), at(30, 28), at(32, 28), at(34, 28));
    // Letters 16 lines high
    screen_setup(VIC_PAL, 22 | 0x80, 10 << 1 | 1, 0x1B);
    memset(M + 0x1E00, 1, 506), memset(M + 0x9600, 6, 506);
    memset(chars, 0, 64), memset(chars + 24, 0xFF, 8);
    vic_set_rom(VIC_ROM_CHARS, chars, sizeof(chars));
    frames(2);
    int wrong = 0;
    for (int y = 0; y < 160; y++)
        wrong += at(22, 28 + y) != (y % 16 >= 8 ? 6 : 1);
    CHECK(!wrong && at(22, 28 + 160) == 3, "%d lines of high letters are wrong", wrong);
    uint8_t copy[sizeof(pixels)];
    memcpy(copy, pixels, sizeof(copy));
    vic_run_frame(NULL), vic_run_frame(NULL), frames(1);
    CHECK(!memcmp(copy, pixels, sizeof(copy)), "leaving pictures out changes the next one");
}

// 31 rows, as in Bomb Jack Revisited: all of them show, and a short change of the rows doesn't move the picture
static void check_tall(void)
{
    screen_setup(VIC_PAL, 22 | 0x80, 31 << 1, 0x1B);
    frames(2);
    CHECK(vic_height() == VIC_HEIGHT, "it starts with %d lines", vic_height());
    C.video.regs[1] = 27;
    memset(M + 0x1E00, 1, 512), memset(M + 0x9600, 6, 512);
    memset(M + 0x1C00, 1, 512);
    memset(chars, 0, sizeof(chars));
    vic_set_rom(VIC_ROM_CHARS, chars, sizeof(chars));
    frames(20);
    CHECK(vic_height() == VIC_TALL, "31 rows give %d lines", vic_height());
    int first = 0, last = 0;
    for (int y = 0; y < VIC_TALL; y++)
        if (at(100, y) == 1)
            last = y, first = first ? first : y;
    CHECK(last - first == 247 && abs(first - 4) <= 1, "the rows go from line %d to %d", first, last);
    C.video.regs[3] = 23 << 1, frames(5);
    CHECK(vic_height() == VIC_TALL, "the height changed at once");
    C.video.regs[3] = 31 << 1, frames(1), C.video.regs[3] = 23 << 1, frames(9);
    CHECK(vic_height() == VIC_TALL, "the height changed too early");
    frames(20);
    CHECK(vic_height() == VIC_HEIGHT, "it stays at %d lines", vic_height());
}

static void check_raster(void) // Waits for a line, changes the border, waits for another
{
    screen_setup(VIC_PAL, 22 | 0x80, 23 << 1, 0x1B);
    org(pc - 3);
    ASM(0x78, 0xA9, 60, 0xCD, W(0x9004), 0xD0, 0xFB, STA(0x1A, 0x900F), 0xA9, 100, 0xCD, W(0x9004), 0xD0, 0xFB, STA(0x1D, 0x900F), 0x4C, W(0xE051));
    vic_set_rom(VIC_ROM_KERNAL, kernal, 0x2000), vic_reset(VIC_PAL, 0);
    frames(3);
    int first = 0, last = 0;
    for (int y = 0; y < VIC_HEIGHT; y++)
        if (at(2, y) == 2)
            last = y, first = first ? first : y;
    CHECK(abs(first - (120 - 48)) <= 1 && abs(last - (199 - 48)) <= 1, "the border is red from line %d to %d", first + 48, last + 48);
}

// ---- Sound ----

static void check_sound(void)
{
    static const int divide[3] = {256, 128, 64};
    for (int voice = 0; voice < 3; voice++)
    {
        blank_kernal();
        org(0xE000);
        put(0xA9), put(15), put(0x8D), put(0x0E), put(0x90);
        put(0xA9), put(0x80 | 87), put(0x8D), put(0x0A + voice), put(0x90);
        put(0x4C), put(0), put(0xE7);
        boot(VIC_PAL, 0);
        frames(10);
        int ups = 0, total = 0, before = -1;
        for (int n = 0; n < 50; n++)
        {
            frames(1);
            total += sounds;
            for (int i = 0; i < sounds; i++)
            {
                int now = sound[i] > 500 ? 1 : sound[i] < -500 ? 0 : before;
                ups += now == 1 && before == 0, before = now;
            }
        }
        double hz = ups * 32000.0 / total, want = 1108405.0 / divide[voice] / 40;
        CHECK(fabs(hz - want) < want * 0.02 + 1, "voice %d plays %.1f Hz, not %.1f", voice + 1, hz, want);
        CHECK(abs(total - 50 * 71 * 312 * 32000LL / 1108405) <= 1, "%d samples in 50 pictures", total);
    }
}

// ---- Memory and files ----

static void check_memory(void)
{
    static const struct {int ram; const char *there;} kinds[] = {{0, "1000001100"}, {VIC_RAM_3K, "1100001100"}, {VIC_RAM_8K, "1011001100"}, {VIC_RAM_24K | VIC_RAM_3K, "1111111100"}};
    static const int place[10] = {0x0300, 0x0500, 0x2000, 0x3FFF, 0x5000, 0x7F00, 0x1000, 0x1FFF, 0xA000, 0x8000};
    for (int k = 0; k < 4; k++)
    {
        blank_kernal();
        boot(VIC_PAL, kinds[k].ram);
        for (int i = 0; i < 10; i++)
        {
            uint8_t write[] = {0xA9, 0x5A, 0x8D, W(place[i]), 0xAD, W(place[i])};
            memcpy(M + 0x1100, write, 8);
            C.pc = 0x1100, C.now = 0, C.a = 0;
            cpu_run(10);
            CHECK((C.a == 0x5A) == (kinds[k].there[i] == '1'), "memory kind %d at %04X", k, place[i]);
        }
    }
}

static void check_carts(void)
{
    static uint8_t cart[0x2002];
    memset(cart, 0, sizeof(cart));
    cart[0] = 0, cart[1] = 0xA0, cart[2] = 0x09, cart[3] = 0xA0, memcpy(cart + 6, "A0\xC3\xC2\xCD", 5), cart[0x2001] = 0x77;
    CHECK(vic_file_type(cart, sizeof(cart), "prg") == VIC_FILE_CART && vic_file_type(cart + 2, 0x2000, "bin") == VIC_FILE_CART, "cartridge not known");
    blank_kernal();
    org(0xE000);
    ASM(0x6C, W(0xA000));
    boot(VIC_PAL, 0);
    uint8_t code[] = {STA(0x66, 0x0200), STA(0x11, 0xA100), 0xAD, W(0x6000), 0x8D, W(0x0201), STOPS};
    memcpy(cart + 2 + 9, code, sizeof(code));
    CHECK(vic_insert_cart(cart, sizeof(cart), "prg"), "cartridge not taken");
    uint8_t second[0x1000];
    memset(second, 0x42, sizeof(second));
    CHECK(vic_insert_cart(second, sizeof(second), "60"), "second cartridge file not taken");
    CHECK(!vic_insert_cart(cart, sizeof(cart), "b0") && !vic_insert_cart(cart, 0, "a0"), "a wrong cartridge was taken");
    frames(2);
    CHECK(M[0x200] == 0x66 && M[0x201] == 0x42 && M[0xA100] == 0 && M[0xBFFF] == 0x77, "cartridge gave %02X %02X %02X %02X", M[0x200], M[0x201], M[0xA100], M[0xBFFF]);
}

static void pretend_ready(void) // The marks that BASIC leaves while it waits
{
    static const uint8_t ready[] = {18, 5, 1, 4, 25, '.'};
    memcpy(M + 0x1E00, ready, 6);
    M[0xD1] = 22, M[0xD2] = 0x1E, M[0xCC] = 0, M[0xC6] = 0;
}

static void check_programs(void)
{
    static const uint8_t prg[] = {0x01, 0x10, 0x0B, 0x10, 10, 0, 0x99, '"', 'H', 'I', '"', 0, 0x11, 0x10, 20, 0, 0x80, 0, 0, 0};
    CHECK(vic_file_type(prg, sizeof(prg), "PRG") == VIC_FILE_PRG && vic_file_ram(VIC_FILE_PRG, prg, sizeof(prg)) == 0, "program not known");
    for (int more = 0; more < 2; more++)
    {
        blank_kernal(), org(0xE000), ASM(STOPS);
        int start = more ? 0x1201 : 0x1001;
        boot(VIC_PAL, more ? VIC_RAM_8K : 0);
        CHECK(vic_start_program(VIC_FILE_PRG, prg, sizeof(prg)), "program not taken");
        frames(3);
        CHECK(vic_starting() && M[start] == 0, "started before BASIC was ready");
        M[0x2B] = start, M[0x2C] = start >> 8;
        pretend_ready(), frames(1);
        CHECK(!vic_starting() && M[0xC6] == 4 && !memcmp(M + 0x277, "RUN\r", 4), "RUN was not typed");
        CHECK(M[start] == ((start + 10) & 0xFF) && M[start + 1] == start >> 8 && M[start + 10] == ((start + 16) & 0xFF) && !M[start + 17], "the lines are not linked");
        CHECK(M[0x2D] == ((start + 18) & 0xFF) && M[0x2E] == start >> 8, "end of the program");
    }
    uint8_t early[sizeof(prg) + 1] = {0x00, 0x12, 0}; // The same with the zero before it, for more memory
    memcpy(early + 3, prg + 2, sizeof(prg) - 2);
    CHECK(vic_file_ram(VIC_FILE_PRG, early, sizeof(early)) == VIC_RAM_24K, "memory of a program at 1200h");
    vic_reset(VIC_PAL, VIC_RAM_24K), M[0x2B] = 1, M[0x2C] = 0x12;
    vic_start_program(VIC_FILE_PRG, early, sizeof(early)), pretend_ready(), frames(1);
    CHECK(M[0xC6] == 4 && !M[0x1200] && M[0x1201] == 0x0B && M[0x1202] == 0x12 && M[0x2D] == 0x13, "a program at 1200h was not started");
    uint8_t code[] = {0x00, 0x1C, 0x60};
    vic_reset(VIC_PAL, 0), M[0x2B] = 1, M[0x2C] = 0x10;
    vic_start_program(VIC_FILE_PRG, code, 3), pretend_ready(), frames(1);
    CHECK(M[0xC6] == 8 && !memcmp(M + 0x277, "SYS7168\r", 8) && M[0x1C00] == 0x60, "SYS was not typed");
}

static uint8_t *make_disk(void)
{
    uint8_t *d = calloc(1, 174848), *dir = d + 357 * 256, *f = d + 256 * 21 * 2; // Directory on track 18, the file from track 3 on
    memset(dir + 0x90, 0xA0, 27), memcpy(dir + 0x90, "TEST DISK", 9), dir[0xA2] = '1', dir[0xA3] = '2';
    uint8_t *e = dir + 256;
    e[1] = 0xFF;
    memset(e + 5, 0xA0, 16), e[2] = 0x81, memcpy(e + 5, "SEQUENCE", 8), e[3] = 4, e[30] = 1;
    memset(e + 37, 0xA0, 16), e[34] = 0x82, memcpy(e + 37, "GAME", 4), e[35] = 3, e[36] = 0, e[62] = 2;
    f[0] = 3, f[1] = 10; // 300 bytes: 254 and 46
    for (int i = 0; i < 254; i++) f[2 + i] = i;
    f[2] = 0, f[3] = 0x1C;
    f += 2560, f[0] = 0, f[1] = 47;
    for (int i = 0; i < 46; i++) f[2 + i] = 254 + i;
    return d;
}

static void check_disk(void)
{
    blank_kernal();
    static const struct {int at; uint8_t bytes[3];} marks[] = {{0xEE2E, {0x20, 0xA0, 0xE4}}, {0xEE40, {0x20, 0x8D, 0xEF}}, {0xEE49, {0x78, 0x20, 0xA0}}, {0xEF19, {0x78, 0xA9, 0}}};
    for (int i = 0; i < 4; i++)
        memcpy(kernal + marks[i].at - 0xE000, marks[i].bytes, 3);
    org(0xEEB2), ASM(0x60);
    org(0xE000); // LISTEN 8, OPEN 0, the name, UNLISTEN; TALK 8, 60h, then bytes to 1000h until the status says stop
    #define SEND(v, to) 0xA9, v, 0x85, 0x95, 0x20, W(to)
    ASM(0xA2, 0xFF, 0x9A, SEND(0x28, 0xEE2E), SEND(0xF0, 0xEE40), 0xA0, 0,
        0xB9, W(0x0300), 0xF0, 9, 0x85, 0x95, 0x20, W(0xEE49), 0xC8, 0x4C, W(0xE013), SEND(0x3F, 0xEE2E),
        SEND(0x48, 0xEE2E), SEND(0x60, 0xEE40), STA(0, 0x20), STA(0x10, 0x21), 0xA0, 0,
        0x20, W(0xEF19), 0x91, 0x20, 0xE6, 0x20, 0xD0, 2, 0xE6, 0x21, 0xA5, 0x90, 0xF0, 0xF1, STA(0x55, 0x0200), STOPS);
    static const char *names[] = {"GAME", "0:G*,P,R", "G?ME", "$", "GAM"};
    boot(VIC_PAL, 0);
    CHECK(vic_insert_disk(make_disk(), 174848), "disk not taken");
    for (int n = 0; n < 5; n++)
    {
        vic_reset(VIC_PAL, 0);
        strcpy((char *)M + 0x300, names[n]);
        frames(2);
        int length = (M[0x20] | M[0x21] << 8) - 0x1000, wrong = 0;
        CHECK(M[0x200] == 0x55, "%s: did not end", names[n]);
        if (n < 3)
        {
            for (int i = 2; i < 300; i++)
                wrong += M[0x1000 + i] != (uint8_t)i;
            CHECK(length == 300 && !wrong && M[0x90] == 0x40, "%s: %d bytes, %d wrong, status %02X", names[n], length, wrong, M[0x90]);
        }
        else if (n == 3)
        {
            char text[500] = {0};
            for (int i = 0; i < length && i < 499; i++) text[i] = M[0x1000 + i] ? M[0x1000 + i] : 1;
            CHECK(strstr(text, "\"TEST DISK       \" 12") && strstr(text, "\"GAME\"") && strstr(text, "PRG") && strstr(text, "SEQ"), "directory: %d bytes", length);
        }
        else
            CHECK(length == 1 && M[0x90] == 0x42 && !strncmp((char *)C.drive.status, "62", 2), "a missing file gives %d bytes, status %02X", length, M[0x90]);
    }
    uint8_t out[400];
    CHECK(disk_first(vic.disk, vic.disk_size, out, 400) == 300 && out[1] == 0x1C && disk_first(vic.disk, vic.disk_size, out, 260) == 260, "first program");
    vic_reset(VIC_PAL, 0);
    CHECK(vic_start_disk(), "start from disk");
    M[0xBA] = 0; // As the KERNAL leaves it at its start
    pretend_ready(), frames(1);
    CHECK(!vic_starting() && M[0xBA] == 8, "the program would load its next part from device %d", M[0xBA]);
    for (int i = 0; i < 2000; i++) // Damaged disks must not hang or read elsewhere
    {
        uint8_t *d = make_disk();
        for (int k = 0; k < 6; k++)
            d[(k < 4 ? 357 * 256 : 256 * 42) + rand() % 600] = rand();
        vic_insert_disk(d, 174848), disk_first(d, 174848, out, 400);
    }
    passed++;
}

static void check_tape(void)
{
    // Counts pulses on the tape's line and times them with timer 2 running freely
    blank_kernal();
    org(0xE000);
    ASM(0xA2, 0xFF, 0x9A, STA(0x82, 0x912E), STA(0, 0x912C), STA(0x0C, 0x911C), 0x58, STOPS);
    org(0xE7F0), ASM(0x2C, W(0x9121), 0xEE, W(0x0200), 0xD0, 3, 0xEE, W(0x0201), 0x40);
    size_t size = 20 + 1000 + 4;
    uint8_t *t = calloc(1, size);
    memcpy(t, "C64-TAPE-RAW", 12), t[12] = 1, t[13] = 1;
    memset(t + 20, 50, 1000); // 400 cycles each
    t[20 + 1000] = 0, t[20 + 1001] = 0x10, t[20 + 1002] = 0x27; // 10,000 cycles
    CHECK(vic_file_type(t, size, "tap") == VIC_FILE_TAP, "tape not known");
    boot(VIC_PAL, 0);
    CHECK(vic_insert_tape(t, size), "tape not taken");
    CHECK(!vic_insert_tape(t, 10), "a short file was taken");
    vic_reset(VIC_PAL, 0);
    frames(1);
    CHECK(vic_tape_running(), "the motor does not run");
    int n = M[0x200] | M[0x201] << 8;
    CHECK(abs(n - 71 * 312 / 400) <= 1, "%d pulses in one picture", n);
    // A save in the middle, then the same end twice
    uint8_t *state = malloc(vic_state_size());
    frames(5);
    vic_state_save(state);
    frames(30);
    n = M[0x200] | M[0x201] << 8;
    CHECK(n == 1002 && !vic_tape_running(), "%d pulses on the tape", n);
    CHECK(vic_state_load(state, vic_state_size()) && vic_tape_running(), "state with a tape");
    frames(30);
    CHECK((M[0x200] | M[0x201] << 8) == 1002, "after the state: %d pulses", M[0x200] | M[0x201] << 8);
    // Damaged states: refused or harmless
    for (int i = 0; i < 300; i++)
    {
        uint8_t *bad = malloc(vic_state_size());
        memcpy(bad, state, vic_state_size());
        for (int k = 0; k < 8; k++)
            bad[16 + rand() % 1200] = rand();
        if (vic_state_load(bad, vic_state_size()))
            frames(2);
        free(bad);
    }
    CHECK(!vic_state_load(state, 100), "a short state was taken");
    free(state);
    passed++;
}

static void check_state(void)
{
    check_program();
    uint8_t *state = malloc(vic_state_size()), *one = malloc(0x10000);
    vic_reset(VIC_PAL, 0);
    for (int i = 0; i < 200; i++) M[0x1000 + i] = i * 77 + 13;
    frames(7), vic_state_save(state), frames(20);
    memcpy(one, M, 0x10000);
    int a = C.now, b = C.pc;
    vic_reset(VIC_NTSC, VIC_RAM_8K), frames(3);
    CHECK(vic_state_load(state, vic_state_size()), "state not taken");
    frames(20);
    CHECK(vic_standard() == VIC_PAL && vic_ram() == 0 && C.now == a && C.pc == b && !memcmp(one, M, 0x10000), "a state goes on differently");
    free(state), free(one);
}

static void check_noise(void) // Random programs: nothing may read or write outside
{
    for (int i = 0; i < 60; i++)
    {
        blank_kernal();
        for (int k = 0; k < 0x1FFA; k++) kernal[k] = rand() % 3 ? rand() : (0x8D | 0);
        for (int k = 1; k < 0x1FF0; k += 7) kernal[k] = 0x90 | (rand() & 1);
        boot(i & 1, rand() & 15);
        for (int k = 0; k < 16; k++) C.video.regs[k] = rand();
        frames(4);
    }
    passed++;
}

static void check_basic(const char *folder)
{
    static const char *names[] = {"basic.rom", "kernal.rom", "chars.rom"};
    for (int i = 0; i < 3; i++)
    {
        char path[1000];
        static uint8_t data[0x2001];
        snprintf(path, sizeof(path), "%s/%s", folder, names[i]);
        FILE *f = fopen(path, "rb");
        size_t n = f ? fread(data, 1, sizeof(data), f) : 0;
        if (f) fclose(f);
        if (!vic_set_rom(i, data, n)) { printf("%s is not there: BASIC not checked\n", path); return; }
    }
    static const uint8_t prg[] = {0x01, 0x10, 0x0E, 0x10, 10, 0, 0x97, '7', '6', '8', ',', '8', '5', 0, 0, 0}; // POKE 768,85
    for (int ram = 0; ram < 16; ram += 7)
    {
        vic_reset(vic_rom_standard(), ram & 14);
        vic_start_program(VIC_FILE_PRG, prg, sizeof(prg));
        frames(300);
        CHECK(M[768] == 85, "BASIC did not run the program with memory %d", ram & 14);
    }
}

int main(int argc, char **argv)
{
    if (!vic_init(32000))
        return 1;
    blank_kernal(), org(0xE000), ASM(STOPS), boot(VIC_PAL, 0);
    check_cycles();
    check_sums();
    check_program();
    check_timers();
    check_keys();
    check_picture();
    check_raster();
    check_tall();
    check_sound();
    check_memory();
    check_carts();
    check_programs();
    check_disk();
    check_tape();
    check_state();
    check_noise();
    if (argc > 1)
        check_basic(argv[1]);
    vic_free();
    printf("%d passed, %d failed\n", passed, failed);
    return failed != 0;
}
