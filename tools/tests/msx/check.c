// Checks parts of the kit's MSX without any program or BIOS file: tools/tests/msx/build.sh, then /tmp/msx-test/check.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"

static int failed;
#define CHECK(x) do { if (!(x)) printf("line %d: %s\n", __LINE__, #x), failed++; } while (0)

#define C (msx.c)

static uint8_t bios[0x8000], rom[0x100000];

static uint8_t PEEK(uint16_t a) // As the processor would read it
{
    const uint8_t *p = msx.cpu.rd[a >> Z80_PAGE_BITS];
    return p ? p[a & ((1 << Z80_PAGE_BITS) - 1)] : msx.cpu.read(a);
}

static void insert(size_t size, msx_mapper_t mapper)
{
    msx_set_cart(rom, size, mapper);
    msx_reset();
    C.slots = 0xD4; // Cartridge at 4000h to BFFFh, RAM above it
    bus_map_all();
}

static void store(int at, int address) // LD (address),A
{
    rom[at] = 0x32, rom[at + 1] = address, rom[at + 2] = address >> 8;
}

static msx_mapper_t guess(size_t size, int a, int b, int c)
{
    memset(rom, 0, sizeof(rom));
    rom[0] = 'A', rom[1] = 'B', rom[3] = 0x40;
    int all[] = {a, b, c};
    for (int i = 0; i < 3; i++)
        if (all[i])
            store(0x100 + i * 8, all[i]);
    msx_set_cart(rom, size, MSX_MAPPER_AUTO);
    return msx_cart_mapper();
}

static void vram_write(int at, int value)
{
    vdp_out(1, at >> 14), vdp_out(1, 0x80 | 14);
    vdp_out(1, at), vdp_out(1, 0x40 | ((at >> 8) & 0x3F));
    vdp_out(0, value);
}

static void reg(int n, int value) { vdp_out(1, value), vdp_out(1, 0x80 | n); }

int main(void)
{
    if (!msx_init(32000))
        return 1;
    bios[0] = 0xF3, bios[1] = 0x18, bios[2] = 0xFE; // DI, JR to itself
    msx_set_bios(MSX_BIOS_MAIN, bios, sizeof(bios));

    // Which board a cartridge is on
    CHECK(guess(0x8000, 0, 0, 0) == MSX_MAPPER_PLAIN);
    CHECK(guess(0x20000, 0x6000, 0x6800, 0x7000) == MSX_MAPPER_ASCII8);
    CHECK(guess(0x20000, 0x6000, 0x7000, 0x77FF) == MSX_MAPPER_ASCII16);
    CHECK(guess(0x20000, 0x5000, 0x9000, 0xB000) == MSX_MAPPER_SCC);
    CHECK(guess(0x20000, 0x6000, 0x8000, 0xA000) == MSX_MAPPER_KONAMI);

    // Banks: each 8 KB starts with its number
    for (int i = 0; i < 0x80; i++)
        rom[i * 0x2000] = i;
    insert(0x20000, MSX_MAPPER_KONAMI);
    cart_write(0x6000, 5), cart_write(0x8000, 9), cart_write(0xA000, 0x1F);
    CHECK(PEEK(0x4000) == 0 && PEEK(0x6000) == 5 && PEEK(0x8000) == 9 && PEEK(0xA000) == 15); // 16 banks: 1Fh is 15
    insert(0x20000, MSX_MAPPER_ASCII16);
    cart_write(0x6000, 3), cart_write(0x7000, 7);
    CHECK(PEEK(0x4000) == 6 && PEEK(0x6000) == 7 && PEEK(0x8000) == 14 && PEEK(0xA000) == 15);

    // Battery memory: 8 KB on an ASCII 8K board of 128 KB, 2 KB that repeat on a 16K one, 32 KB on Koei's
    size_t size;
    insert(0x20000, MSX_MAPPER_ASCII8);
    CHECK(msx_sram(&size) && size == 0x2000 && !msx_sram_changed());
    cart_write(0x7000, 0x10), cart_write(0x9234, 0x5A);
    CHECK(PEEK(0x9234) == 0x5A && msx_sram(&size)[0x1234] == 0x5A);
    CHECK(msx_sram_changed() && !msx_sram_changed());
    cart_write(0x7000, 2), cart_write(0x9234, 0x11); // ROM again
    CHECK(PEEK(0x8000) == 2 && msx_sram(&size)[0x1234] == 0x5A && !msx_sram_changed());
    insert(0x20000, MSX_MAPPER_ASCII16);
    cart_write(0x7000, 0x10), cart_write(0x8003, 0x77);
    CHECK(PEEK(0x8003) == 0x77 && PEEK(0x8803) == 0x77 && PEEK(0xB803) == 0x77);
    insert(0x80000, MSX_MAPPER_ASCII8);
    CHECK(msx_sram(&size) && size == 0x8000);
    cart_write(0x7000, 0x83), cart_write(0x8001, 0x33);
    CHECK(msx_sram(&size)[0x6001] == 0x33);
    insert(0x20000, MSX_MAPPER_KONAMI);
    CHECK(!msx_sram(&size));

    // SCC: a square wave with period 253 is 3579545 / 32 / 254 = 440 Hz, only after 3Fh opens the chip
    insert(0x20000, MSX_MAPPER_SCC);
    cart_write(0x9800, 0x55);
    CHECK(C.scc.wave[0][0] != 0x55);
    cart_write(0x9000, 0x3F);
    for (int i = 0; i < 32; i++)
        cart_write(0x9800 + i, i < 16 ? 100 : -100);
    CHECK(PEEK(0x9800) == 100 && PEEK(0x9810) == (uint8_t)-100);
    cart_write(0x9880, 253), cart_write(0x9881, 0), cart_write(0x988A, 15), cart_write(0x988F, 1);
    static int32_t mix[32000];
    scc_mix(&C.scc, mix, 32000, 32000);
    int up = 0;
    for (int i = 1; i < 32000; i++)
        up += mix[i - 1] < 0 && mix[i] > 0;
    CHECK(up >= 439 && up <= 441);
    CHECK(mix[0] > 4000 && mix[0] < 6000);

    // Video chip: 40 columns of text, 6 dots each from dot 8 of the line. The checker also sees how it is written.
    msx_reset();
    reg(0, 0), reg(1, 0x50), reg(2, 0), reg(4, 1), reg(7, 0xF1);
    for (int i = 0; i < 40; i++)
        vram_write(i, i & 1);
    for (int i = 0; i < 8; i++)
        vram_write(0x800 + i, 0), vram_write(0x808 + i, 0xA8);
    static uint16_t line[MSX_WIDTH + 1];
    line[MSX_WIDTH] = 0x1234;
    vdp_line_start(0, 262), vdp_line_draw(line);
    uint16_t back = line[0], ink = line[14];
    CHECK(back != ink && line[MSX_WIDTH] == 0x1234);
    for (int i = 0; i < 240; i++)
        CHECK(line[8 + i] == ((i / 6 & 1) && !(i % 6 & 1) ? ink : back));
    CHECK(line[7] == back && line[248] == back && line[255] == back);

    // HMMV fills 16 x 2 dots of SCREEN 5 from (32, 3)
    reg(0, 6), reg(1, 0x40), reg(17, 36);
    static const uint8_t fill[] = {32, 0, 3, 0, 16, 0, 2, 0, 0x7C, 0, 0xC0};
    for (size_t i = 0; i < sizeof(fill); i++)
        vdp_out(3, fill[i]);
    CHECK(msx.vram[3 * 128 + 16] == 0x7C && msx.vram[4 * 128 + 23] == 0x7C);
    CHECK(msx.vram[3 * 128 + 15] != 0x7C && msx.vram[3 * 128 + 24] != 0x7C && msx.vram[5 * 128 + 16] != 0x7C);

    // Save states: only our own, of the right length, for this cartridge
    insert(0x20000, MSX_MAPPER_KONAMI);
    size = msx_state_size();
    uint8_t *state = malloc(size);
    msx.ram[1234] = 0x42;
    msx_state_save(state);
    msx.ram[1234] = 0;
    CHECK(!msx_state_load(state, size - 1) && msx.ram[1234] == 0);
    state[0] ^= 1;
    CHECK(!msx_state_load(state, size) && msx.ram[1234] == 0);
    state[0] ^= 1;
    uint8_t *old = malloc(size); // A save of fMSX, even one that happens to have our length
    memcpy(old, state, size), memcpy(old, "STE\032\003\0\0\0", 8);
    CHECK(!msx_state_load(old, size) && !msx_state_load(old, 5) && msx.ram[1234] == 0);
    free(old);
    CHECK(msx_state_load(state, size) && msx.ram[1234] == 0x42);
    // A damaged one may do anything inside the machine, but nothing outside it
    srand(1);
    for (int round = 0; round < 300; round++)
    {
        msx_state_save(state);
        for (int i = 0; i < 40; i++)
            state[8 + rand() % 1400] = rand();
        if (msx_state_load(state, size))
            for (int i = 0; i < 3; i++)
            {
                static uint16_t pixels[MSX_WIDTH * MSX_HEIGHT];
                int16_t sound[2000];
                msx_run_frame(pixels), msx_audio(sound, 2000);
            }
    }
    free(state);
    msx_free();
    puts(failed ? "FAILED" : "all right");
    return failed != 0;
}
