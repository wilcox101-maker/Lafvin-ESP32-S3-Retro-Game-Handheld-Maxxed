// Checks the kit's ZX Spectrum: check ROMFOLDER. Every tape and snapshot in here is made on the spot. See build.sh.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"

static uint8_t pixels[ZX_WIDTH * ZX_HEIGHT] __attribute__((aligned(4)));
static int failed, passed;
#define CHECK(ok, ...) do { if (ok) passed++; else failed++, printf("FAIL line %d: ", __LINE__), printf(__VA_ARGS__), printf("\n"); } while (0)

static void frames(int n)
{
    static int16_t out[4000];
    while (n--)
        zx_run_frame(pixels), zx_audio(out, 4000);
}

// Reads the screen as text, by comparing with the ROM's letters
static bool on_screen(const char *text)
{
    const uint8_t *font = zx.rom[0] + 0x3D00, *screen = zx.ram + 5 * 0x4000;
    char all[24 * 32 + 1] = {0};
    for (int i = 0; i < 24 * 32; i++)
    {
        uint8_t c[8], d = 0;
        for (int y = 0; y < 8; y++)
            c[y] = screen[(i / 256) * 0x800 + y * 0x100 + i % 256];
        all[i] = '?';
        for (int k = 0; k < 96 && all[i] == '?'; k++)
        {
            d = 0;
            for (int y = 0; y < 8; y++)
                d |= c[y] ^ font[k * 8 + y];
            if (!d)
                all[i] = ' ' + k;
        }
    }
    return strstr(all, text) != NULL;
}

static void press(int a, int b)
{
    for (int i = 0; i < 5; i++)
    {
        zx_keys_release();
        zx_key(a, true);
        if (b >= 0)
            zx_key(b, true);
        frames(1);
    }
    zx_keys_release();
    frames(12);
}

// ---- Tapes ----

static uint8_t tape[200000];
static size_t tape_end;
static void put(int v) { tape[tape_end++] = v; }
static void put2(int v) { put(v & 255), put(v >> 8); }

static size_t block_bytes(uint8_t *out, uint8_t flag, const uint8_t *data, int size)
{
    uint8_t parity = flag;
    out[0] = flag;
    for (int i = 0; i < size; i++)
        parity ^= out[1 + i] = data[i];
    out[size + 1] = parity;
    return size + 2;
}

enum {TAP, STANDARD, TURBO, PURE, RECORDED};
static void add(int how, uint8_t flag, const uint8_t *data, int size)
{
    static uint8_t b[70000];
    int n = block_bytes(b, flag, data, size), pilots = flag & 128 ? 3223 : 8063;
    switch (how)
    {
    case TAP: put2(n); break;
    case STANDARD: put(0x10), put2(1000), put2(n); break;
    case TURBO: // 20% slower than the ROM's own: it still reads them, but only by listening
        put(0x11), put2(2168), put2(667), put2(735), put2(1026), put2(2052), put2(pilots), put(8), put2(1000), put2(n), put(0);
        break;
    case PURE: // The same in single parts, the pilot's tone inside a loop
        put(0x24), put2(3), put(0x12), put2(2168), put2(1000), put(0x25);
        put(0x13), put(3), put2(2168), put2(667), put2(735);
        put(0x14), put2(1026), put2(2052), put(8), put2(500), put2(n), put(0);
        break;
    case RECORDED: // As samples, one every 79 T-states
    {
        static uint8_t bits[2000000];
        int count = 0, level = 1;
        double t = 0;
        #define PULSE(len) do { for (t += (len) / 79.0; t >= 0.5; t--) { if (count % 8 == 0) bits[count / 8] = 0; bits[count / 8] |= level << (7 - count % 8), count++; } level ^= 1; } while (0)
        for (int i = 0; i < 3000; i++) PULSE(2168);
        PULSE(667); PULSE(735);
        for (int i = 0; i < n * 8; i++)
            for (int k = 0; k < 2; k++) PULSE((b[i / 8] << (i % 8)) & 0x80 ? 1710 : 855);
        PULSE(3000);
        put(0x15), put2(79), put2(500), put(count % 8 ? count % 8 : 8);
        int size3 = (count + 7) / 8;
        put2(size3 & 0xFFFF), put(size3 >> 16);
        memcpy(tape + tape_end, bits, size3), tape_end += size3;
        return;
    }
    }
    memcpy(tape + tape_end, b, n), tape_end += n;
}

static void add_file(int how, int type, const char *name, const uint8_t *data, int size, int p1, int p2)
{
    uint8_t h[17] = {type};
    memset(h + 1, ' ', 10), memcpy(h + 1, name, strlen(name));
    h[11] = size, h[12] = size >> 8, h[13] = p1, h[14] = p1 >> 8, h[15] = p2, h[16] = p2 >> 8;
    add(how, 0, h, 17);
    add(how, 0xFF, data, size);
}

static uint8_t code[600];
static void make_tape(int how)
{
    // 10 LOAD ""CODE : PRINT "TAPE IS IN"
    static const uint8_t basic[] = {0, 10, 18, 0, 0xEF, '"', '"', 0xAF, ':', 0xF5, '"', 'T', 'A', 'P', 'E', ' ', 'I', 'S', ' ', 'I', 'N', '"', 13};
    uint8_t program[sizeof(basic)];
    memcpy(program, basic, sizeof(basic)), program[2] = sizeof(basic) - 4;
    tape_end = 0;
    if (how != TAP)
        memcpy(tape, "ZXTape!\x1A\x01\x14", 10), tape_end = 10, put(0x30), put(4), put('T'), put('E'), put('S'), put('T');
    for (size_t i = 0; i < sizeof(code); i++)
        code[i] = i * 7 + 3;
    add_file(how, 0, "test", program, sizeof(program), 10, sizeof(program));
    add_file(how, 3, "code", code, sizeof(code), 40000, 32768);
}

static bool insert(void)
{
    uint8_t *copy = malloc(tape_end);
    memcpy(copy, tape, tape_end);
    zx_file_t type = zx_file_type(copy, tape_end, "tap");
    return zx_tape_insert(type, copy, tape_end);
}

static uint8_t peek(int a) { return zx.cpu.rd[a >> 14][a & 0x3FFF]; }

static void check_tape(int model, int how, const char *name)
{
    make_tape(how);
    zx_reset(model);
    CHECK(insert(), "%s tape refused", name);
    zx_autoload();
    int n = 0, played = 0;
    while (n < 6000 && !on_screen("TAPE IS IN"))
        frames(1), n++, played += zx_tape_playing();
    bool same = true;
    for (size_t i = 0; i < sizeof(code); i++)
        same &= peek(40000 + i) == code[i];
    CHECK(n < 6000 && same, "%s on model %d: not loaded in %d frames", name, model, n);
    CHECK((how == TAP || how == STANDARD) == (played == 0), "%s: heard for %d frames", name, played);
    printf("  %-9s model %d: loaded after %d frames, heard for %d\n", name, model, n, played);
    frames(100);
    CHECK(!zx_tape_playing(), "%s: the tape goes on after the end", name);
}

// ---- Snapshots ----

static size_t pack(uint8_t *out, const uint8_t *in, size_t size)
{
    size_t o = 0;
    for (size_t i = 0; i < size;)
    {
        size_t n = 1;
        while (i + n < size && n < 255 && in[i + n] == in[i]) n++;
        if (n >= 5 || (in[i] == 0xED && n >= 2))
            out[o++] = 0xED, out[o++] = 0xED, out[o++] = n, out[o++] = in[i], i += n;
        else
        {
            bool ed = in[i] == 0xED;
            out[o++] = in[i++];
            if (ed && i < size) out[o++] = in[i++];
        }
    }
    return o;
}

static size_t write_snapshot(uint8_t *f, int kind, int model) // 0: SNA, 1 and 3: that version of Z80
{
    z80_regs_t *r = &zx.cpu.r;
    #define W(at, v) (f[at] = (v) & 255, f[(at) + 1] = (v) >> 8)
    memset(f, 0, 100);
    if (kind == 0)
    {
        f[0] = r->i, W(1, r->hl2.w), W(3, r->de2.w), W(5, r->bc2.w), W(7, r->af2.w), W(9, r->hl.w), W(11, r->de.w), W(13, r->bc.w);
        W(15, r->iy.w), W(17, r->ix.w), f[19] = r->iff2 << 2, f[20] = (r->r & 0x7F) | r->r7, W(21, r->af.w), W(23, r->sp.w), f[25] = r->im, f[26] = zx.c.border;
        int top = model == ZX_128K ? zx.c.paging & 7 : 0;
        memcpy(f + 27, zx.ram + 0x14000, 0x4000), memcpy(f + 27 + 0x4000, zx.ram + 0x8000, 0x4000), memcpy(f + 27 + 0x8000, zx.ram + top * 0x4000, 0x4000);
        if (model == ZX_48K)
        {
            uint16_t sp = r->sp.w - 2;
            W(23, sp), W(27 + sp - 0x4000, r->pc.w);
            return 49179;
        }
        W(49179, r->pc.w), f[49181] = zx.c.paging, f[49182] = 0;
        size_t o = 49183;
        for (int b = 0; b < 8; b++)
            if (b != 5 && b != 2 && b != top) memcpy(f + o, zx.ram + b * 0x4000, 0x4000), o += 0x4000;
        return o;
    }
    f[0] = r->af.b.h, f[1] = r->af.b.l, W(2, r->bc.w), W(4, r->hl.w), W(6, kind == 1 ? r->pc.w : 0), W(8, r->sp.w), f[10] = r->i, f[11] = r->r & 0x7F;
    f[12] = r->r7 >> 7 | zx.c.border << 1 | 0x20, W(13, r->de.w), W(15, r->bc2.w), W(17, r->de2.w), W(19, r->hl2.w), f[21] = r->af2.b.h, f[22] = r->af2.b.l;
    W(23, r->iy.w), W(25, r->ix.w), f[27] = r->iff1, f[28] = r->iff2, f[29] = r->im;
    if (kind == 1)
    {
        static uint8_t all[0xC000];
        memcpy(all, zx.ram + 0x14000, 0x4000), memcpy(all + 0x4000, zx.ram + 0x8000, 0x4000), memcpy(all + 0x8000, zx.ram, 0x4000);
        size_t n = 30 + pack(f + 30, all, sizeof(all));
        f[n] = 0, f[n + 1] = f[n + 2] = 0xED, f[n + 3] = 0;
        return n + 4;
    }
    W(30, 54), W(32, r->pc.w), f[34] = model == ZX_128K ? 4 : 0, f[35] = zx.c.paging, f[38] = zx.c.ay.latch, memcpy(f + 39, zx.c.ay.regs, 16);
    size_t o = 86;
    for (int b = 0; b < 8; b++)
    {
        int page = model == ZX_128K ? b + 3 : b == 5 ? 8 : b == 2 ? 4 : b == 0 ? 5 : -1;
        if (page < 0) continue;
        size_t n = pack(f + o + 3, zx.ram + b * 0x4000, 0x4000);
        W(o, (int)n), f[o + 2] = page, o += 3 + n;
    }
    return o;
}

static void check_snapshot(int kind, int model)
{
    static uint8_t file[200000], ram[ZX_RAM_SIZE];
    zx_reset(model);
    frames(150);
    if (model == ZX_128K)
        zx.c.paging = 0x10 | 4, zx_map(), memset(zx.ram + 3 * 0x4000, 0x5A, 500), zx.ram[7 * 0x4000 + 77] = 0xED;
    else
        press(ZX_KEY(5, 0), -1), press(ZX_KEY(3, 1), -1);
    z80_regs_t was = zx.cpu.r;
    size_t size = write_snapshot(file, kind, model);
    memcpy(ram, zx.ram, ZX_RAM_SIZE);
    uint8_t paging = zx.c.paging;
    zx_reset(ZX_48K);
    frames(3);
    CHECK(zx_snapshot_load(kind ? ZX_FILE_Z80 : ZX_FILE_SNA, file, size), "snapshot %d of model %d refused", kind, model);
    z80_regs_t now = zx.cpu.r;
    CHECK(!memcmp(&was, &now, offsetof(z80_regs_t, wz)) && !memcmp(&was.af2, &now.af2, 8) && was.im == now.im && was.i == now.i &&
          zx.c.model == model && zx.c.paging == paging, "snapshot %d of model %d: registers differ", kind, model);
    int diff = 0;
    for (int i = 0; i < ZX_RAM_SIZE; i++)
        diff += ram[i] != zx.ram[i];
    CHECK(diff <= (kind ? 0 : 2), "snapshot %d of model %d: %d bytes differ", kind, model, diff); // SNA uses the stack
    // Anything else must be refused or loaded, not read past its end
    srand(kind * 8 + model);
    for (int i = 0; i < 300; i++)
    {
        size_t cut = rand() % (size + 1);
        uint8_t *bad = malloc(cut + 1);
        memcpy(bad, file, cut);
        for (int k = 0; k < 20 && cut; k++)
            bad[rand() % (k < 10 && cut > 90 ? 90 : cut)] = rand();
        zx_snapshot_load(kind ? ZX_FILE_Z80 : ZX_FILE_SNA, bad, cut);
        if (i % 20 == 0)
            frames(1);
        free(bad);
    }
}

// ---- Timing ----

// How often a loop of DEC DE and JP runs in one frame, with its code at `at`
static int loops(int model, int at, int bank)
{
    zx_reset(model);
    zx.c.paging = 0x10 | bank, zx_map();
    static const uint8_t loop[] = {0x13, 0x18, 0xFD}; // INC DE; JR back to it: 6 + 12 T-states
    for (int i = 0; i < 3; i++)
        zx.cpu.wr[at >> 14][(at & 0x3FFF) + i] = loop[i];
    zx.cpu.r.pc.w = at, zx.cpu.r.de.w = 0;
    zx.pixels = NULL;
    zx_run_frame(NULL);
    static int16_t out[4000];
    zx_audio(out, 4000);
    return zx.cpu.r.de.w;
}

int main(int argc, char **argv)
{
    static const char *names[] = {"48.rom", "128-0.rom", "128-1.rom"};
    CHECK(zx_init(32000), "no memory");
    for (int i = 0; i < 3; i++)
    {
        char path[1000];
        uint8_t rom[ZX_ROM_SIZE];
        snprintf(path, sizeof(path), "%s/%s", argc > 1 ? argv[1] : ".", names[i]);
        FILE *f = fopen(path, "rb");
        if (!f || fread(rom, 1, sizeof(rom), f) != sizeof(rom))
            return printf("%s is missing\n", path), 2;
        fclose(f);
        zx_set_rom(i > 0, i == 2, rom);
    }
    CHECK(zx.rom[0][0x56C] == 0xED && zx.rom[2][0x56C] == 0xED && zx.rom[1][0x56C] != 0xED, "tape trap not in place");

    zx_reset(ZX_48K), frames(120);
    CHECK(on_screen("1982 Sinclair Research Ltd"), "the 48K does not start");
    press(ZX_KEY(5, 0), -1); // P: PRINT
    for (const char *p = "6*7"; *p; p++)
        *p == '*' ? press(zx_key_of('B'), ZX_KEY_SYMBOL) : press(zx_key_of(*p), -1);
    press(ZX_KEY_ENTER, -1);
    CHECK(on_screen("42 "), "PRINT 6*7 does not print 42");
    CHECK(on_screen("0 OK, 0:1"), "BASIC does not report OK");
    zx_reset(ZX_128K), frames(200);
    CHECK(on_screen("1986 Sinclair Research Ltd") && on_screen("Tape Loader"), "the 128K does not start");
    CHECK(zx_key_of('A') == ZX_KEY(1, 0) && zx_key_of('0') == ZX_KEY(4, 0) && zx_key_of('?') == -1, "keys");

    static const char *how[] = {"TAP", "standard", "turbo", "parts", "recorded"};
    for (int model = ZX_48K; model <= ZX_128K; model++)
        for (int i = TAP; i <= RECORDED; i++)
            check_tape(model, i, how[i]);

    // A save in the middle of a tape goes on as the original does
    make_tape(TURBO);
    zx_reset(ZX_48K), insert(), zx_autoload(), frames(700);
    uint8_t *state = malloc(zx_state_size()), *later = malloc(zx_state_size()), *again = malloc(zx_state_size());
    zx_state_save(state), frames(400), zx_state_save(later);
    zx_reset(ZX_128K), frames(10);
    CHECK(zx_state_load(state, zx_state_size()), "own state refused");
    frames(400), zx_state_save(again);
    CHECK(!memcmp(later, again, zx_state_size()), "a loaded state runs differently");
    CHECK(!zx_state_load(state, zx_state_size() - 1), "short state accepted");
    srand(5);
    for (int i = 0; i < 400; i++) // Damaged ones may be refused or run nonsense, no more
    {
        memcpy(again, state, zx_state_size());
        for (int k = 0; k < 6; k++)
            again[12 + rand() % 200] = rand();
        if (zx_state_load(again, zx_state_size()))
            frames(2);
    }
    free(state), free(later), free(again);

    for (int kind = 0; kind < 4; kind += kind ? 2 : 1)
        for (int model = ZX_48K; model <= ZX_128K; model++)
            if (kind != 1 || model == ZX_48K)
                check_snapshot(kind, model);

    // Damaged tapes, every block number among them
    srand(9);
    for (int i = 0; i < 250; i++)
    {
        make_tape(i % 5);
        for (int k = 0; k < 30; k++)
            tape[(i % 5 ? 10 : 0) + rand() % (k < 20 ? 80 : tape_end - 10)] = rand() % 3 ? rand() % 0x36 : rand();
        zx_reset(i & 1);
        if (insert())
        {
            zx.c.tape.playing = 1;
            frames(4);
            tape_start(), zx.silence = 0, frames(4);
        }
    }

    // Slow memory: 18 T-states a turn fit 69888 / 18 times into a frame. While the ULA draws, a turn starting on its
    // pattern of 8 is stretched to 24: 192 x 128 T-states of a frame hold a quarter fewer turns, 341 in all
    int fast = loops(ZX_48K, 0x8000, 0), slow = loops(ZX_48K, 0x6000, 0);
    CHECK(fast == 69888 / 18 || fast == 69888 / 18 + 1, "free memory: %d turns", fast);
    CHECK(abs(slow - (fast - 341)) < 60, "slow memory: %d turns of %d", slow, fast);
    int even = loops(ZX_128K, 0xC000, 0), odd = loops(ZX_128K, 0xC000, 1);
    CHECK(even == 70908 / 18 || even == 70908 / 18 + 1, "128K free memory: %d turns", even);
    CHECK(abs(odd - (even - 341)) < 60, "128K slow bank: %d turns of %d", odd, even);
    printf("  turns a frame: 48K %d, slow %d; 128K %d, slow bank %d\n", fast, slow, even, odd);

    // Sound: 50.08 frames of 639 samples a second, whatever the machine
    zx_reset(ZX_48K);
    int samples = 0;
    static int16_t out[4000];
    zx_audio(out, 4000);
    for (int i = 0; i < 500; i++)
        zx_run_frame(NULL), samples += zx_audio(out, 4000);
    CHECK(abs(samples - 500 * 69888LL * 32000 / 3500000) < 3, "%d samples in 500 frames", samples);
    zx_free();
    printf("%d checks passed, %d failed\n", passed, failed);
    return failed != 0;
}
