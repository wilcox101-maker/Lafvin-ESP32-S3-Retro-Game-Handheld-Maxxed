// Namco Pac-Man board: Pac-Man, Ms. Pac-Man and the games other makers ran on it or on copies of it,
// and Sega's Pengo board, which is the same video and sound with more ROM and two sets of graphics.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Board facts: MAME src/mame/pacman/pacman.cpp, pacman_v.cpp, pacplus.cpp and pengo.cpp (BSD-3-Clause, Nicola Salmoria and others).
#include <stdlib.h>
#include <string.h>
#include "arcade.h"

enum { R_CPU, R_GFX = 3, R_PROM, R_SOUND };
enum { V_PACMAN, V_MSPACMAN, V_MSPACMAB, V_CRUSH, V_EYES, V_LIZWIZ, V_PACPLUS, V_PONPOKO, V_PENGO, V_JRPACMAN, V_DREMSHPR, V_VANVAN };
#define SANRITSU(v) ((v) >= V_DREMSHPR) // Sanritsu's boards: more RAM, NMI, AY-3-8910 or two SN76496 for the Namco sound

typedef struct
{
    uint8_t vram[0x800], ram[0x800];               // ram: 4800-4fff (Namco: 4c00 up), its last 16 bytes are sprite codes
    uint8_t pos[0x10];
    uint8_t irq_mask, flip;
    uint8_t prot_off, prot_offset, prot_count; // Crush Roller's protection chip
    uint8_t bank;                              // Pengo: 1 second half of the palette, 2 of the colour table, 4 of the graphics
                                               // Jr. Pac-Man: 1 and 2 the same, 8 maze over the sprites, 16 characters, 32 sprites
    union
    {
        uint8_t scroll;                        // Jr. Pac-Man: how far the maze has moved
        uint8_t plain;                         // Ms. Pac-Man: 1 while the added board is off and the Pac-Man program shows
    };
    wsg_t wsg;
    ay_t ay;
    sn_t sn[2];
} state_t;

#define S   ((state_t *)arc.state)
#define CPU (&arc.cpu[0])

static arc_gfx_t tiles, sprites;
static uint8_t lut[512]; // Pengo: the second 256 are the same pens in the second half of the palette
static uint32_t pressed;
static int coin_frames;  // Pengo's coin switch: a short pulse, however long the button is held
static int xoff; // Van-Van Car's monitor shows the middle 256 columns only

// Crush Roller: a chip on latch outputs 4-7 answers on the upper bits of both switch ports. The program
// clocks it once a frame and checks the answers against its table at 0ebd (MAME maketrax_special_port2_r, 3_r).
static uint8_t crush_port(int port, int offset)
{
    static const uint8_t answer[2][30] = {
        {0x00, 0xc0, 0x00, 0x40, 0xc0, 0x40, 0x00, 0xc0, 0x00, 0x40, 0x00, 0xc0, 0x00, 0x40, 0xc0,
         0x40, 0x00, 0xc0, 0x00, 0x40, 0x00, 0xc0, 0x00, 0x40, 0xc0, 0x40, 0x00, 0xc0, 0x00, 0x40},
        {0x1f, 0x3f, 0x2f, 0x2f, 0x0f, 0x0f, 0x0f, 0x3f, 0x0f, 0x0f, 0x1c, 0x3c, 0x2c, 0x2c, 0x0c,
         0x0c, 0x0c, 0x3c, 0x0c, 0x0c, 0x11, 0x31, 0x21, 0x21, 0x01, 0x01, 0x01, 0x31, 0x01, 0x01}};
    uint8_t dip = port ? 0 : arc.dip[0] & 0x3F;
    if (!S->prot_off)
        return answer[port][S->prot_offset] | dip;
    if (port)
        return offset == 0x00 ? 0x1F : offset == 0x09 ? 0x30 : offset == 0x0C ? 0x00 : 0x20;
    return dip | (offset == 0x01 || offset == 0x04 ? 0x40 : offset == 0x05 || offset == 0x0E || offset == 0x10 ? 0xC0 : 0);
}

static uint8_t rd(uint16_t a)
{
    if ((a & 0x5000) == 0x5000) // A15 and A13 are not decoded
    {
        int variant = arc.game->variant;
        uint8_t v = 0xFF;
        switch (a & 0xC0)
        {
        case 0x00:
            if (pressed & ARC_UP) v &= ~0x01;
            if (pressed & ARC_LEFT) v &= ~0x02;
            if (pressed & ARC_RIGHT) v &= ~0x04;
            if (pressed & ARC_DOWN) v &= ~0x08;
            if ((pressed & ARC_FIRE) && (variant == V_PONPOKO || SANRITSU(variant))) v &= ~0x10;
            if (variant == V_PONPOKO) v ^= 0x1F; // Its stick and button close to +5 V
            if (variant == V_CRUSH) v &= ~0x10;  // Cabinet switch: upright
            if (pressed & ARC_COIN) v &= ~0x20;
            return v;
        case 0x40:
            if (pressed & ARC_START) v &= ~0x20;
            if (pressed & ARC_START2) v &= ~0x40;
            if ((pressed & ARC_FIRE) && (variant == V_EYES || variant == V_LIZWIZ)) v &= ~0x10;
            if (variant == V_PONPOKO) v ^= 0xFF;
            if (variant == V_CRUSH) v &= 0x6F;
            return v;
        case 0x80:
            return variant == V_CRUSH ? crush_port(0, a & 0x3F) : arc.dip[0];
        default:
            return variant == V_CRUSH ? crush_port(1, a & 0x3F) : arc.dip[1];
        }
    }
    return 0xBF; // Open bus at 4800-4bff
}

static void wr(uint16_t a, uint8_t d)
{
    if ((a & 0x5000) != 0x5000)
        return;
    a &= 0xFF;
    if (a < 0x40)
    {
        switch (a & 7)
        {
        case 0:
            S->irq_mask = d & 1;
            if (!S->irq_mask)
                z80_irq(CPU, false);
            break;
        case 1: S->wsg.enable = d & 1; break;
        case 3: S->flip = d & 1; break;
        case 4:
            if (arc.game->variant != V_CRUSH)
                break;
            if (d == 0)
                S->prot_off = 1, S->prot_count = S->prot_offset = 0;
            else if (d == 1)
            {
                S->prot_off = 0;
                if (++S->prot_count == 60)
                    S->prot_count = 0, S->prot_offset = (S->prot_offset + 1) % 30;
            }
            break;
        }
    }
    else if (a < 0x60)
    {
        if (!SANRITSU(arc.game->variant))
            wsg_write(&S->wsg, a - 0x40, d);
    }
    else if (a < 0x70)
        S->pos[a - 0x60] = d;
}

// Jr. Pac-Man: the Pac-Man ports at 5000-50ff only, a second latch at 5070 and the maze's scroll at 5080
static uint8_t jr_rd(uint16_t a) { return (a & 0xFF00) == 0x5000 ? rd(a) : 0; }

static void jr_wr(uint16_t a, uint8_t d)
{
    static const uint8_t bank_bit[8] = {1, 2, 0, 8, 16, 32, 0, 0};
    if ((a & 0xFF00) != 0x5000)
        return;
    if ((a & 0xF8) == 0x70)
        S->bank = (d & 1) ? S->bank | bank_bit[a & 7] : S->bank & ~bank_bit[a & 7];
    else if ((a & 0xFF) == 0x80)
        S->scroll = d;
    else if ((a & 0xFF) < 0x08 || (a & 0xFF) >= 0x40)
        wr(a, d);
}

// Jr. Pac-Man: PALs garble data lines 0, 2 and 7 of the program as it is read. What they do to each address, as
// runs of bytes and the lines turned over in them (MAME's table, by David Caldwell).
static void jrpacman_decode(void)
{
    static const struct { uint16_t count; uint8_t value; } table[] = {
        {0x00C1, 0x00}, {0x0002, 0x80}, {0x0004, 0x00}, {0x0006, 0x80}, {0x0003, 0x00}, {0x0002, 0x80}, {0x0009, 0x00},
        {0x0004, 0x80}, {0x9968, 0x00}, {0x0001, 0x80}, {0x0002, 0x00}, {0x0001, 0x80}, {0x0009, 0x00}, {0x0002, 0x80},
        {0x0009, 0x00}, {0x0001, 0x80}, {0x00AF, 0x00}, {0x000E, 0x04}, {0x0002, 0x00}, {0x0004, 0x04}, {0x001E, 0x00},
        {0x0001, 0x80}, {0x0002, 0x00}, {0x0001, 0x80}, {0x0002, 0x00}, {0x0002, 0x80}, {0x0009, 0x00}, {0x0002, 0x80},
        {0x0009, 0x00}, {0x0002, 0x80}, {0x0083, 0x00}, {0x0001, 0x04}, {0x0001, 0x01}, {0x0001, 0x00}, {0x0002, 0x05},
        {0x0001, 0x00}, {0x0003, 0x04}, {0x0003, 0x01}, {0x0002, 0x00}, {0x0001, 0x04}, {0x0003, 0x01}, {0x0003, 0x00},
        {0x0003, 0x04}, {0x0001, 0x01}, {0x002E, 0x00}, {0x0078, 0x01}, {0x0001, 0x04}, {0x0001, 0x05}, {0x0001, 0x00},
        {0x0001, 0x01}, {0x0001, 0x04}, {0x0002, 0x00}, {0x0001, 0x01}, {0x0001, 0x04}, {0x0002, 0x00}, {0x0001, 0x01},
        {0x0001, 0x04}, {0x0002, 0x00}, {0x0001, 0x01}, {0x0001, 0x04}, {0x0001, 0x05}, {0x0001, 0x00}, {0x0001, 0x01},
        {0x0001, 0x04}, {0x0002, 0x00}, {0x0001, 0x01}, {0x0001, 0x04}, {0x0002, 0x00}, {0x0001, 0x01}, {0x0001, 0x04},
        {0x0001, 0x05}, {0x0001, 0x00}, {0x01B0, 0x01}, {0x0001, 0x00}, {0x0002, 0x01}, {0x00AD, 0x00}, {0x0031, 0x01},
        {0x005C, 0x00}, {0x0005, 0x01}, {0x604E, 0x00}};
    uint8_t *rom = arc.rom[R_CPU];
    int a = 0, size = arc.game->region_size[R_CPU];
    for (size_t i = 0; i < sizeof(table) / sizeof(table[0]); i++)
        for (int j = 0; j < table[i].count && a < size; j++)
            rom[a++] ^= table[i].value;
}

// Pengo: switches and inputs at 9000-90ff, sound, sprite positions and the latch behind the same addresses
static uint8_t pengo_rd(uint16_t a)
{
    uint8_t v = 0xFF;
    if ((a & 0xFF00) != 0x9000)
        return 0xFF;
    switch (a & 0xC0)
    {
    case 0x00: return arc.dip[1];
    case 0x40: return arc.dip[0];
    case 0x80:
        if (pressed & ARC_START) v &= ~0x20;
        if (pressed & ARC_START2) v &= ~0x40;
        return v;
    default:
        if (pressed & ARC_UP) v &= ~0x01;
        if (pressed & ARC_DOWN) v &= ~0x02;
        if (pressed & ARC_LEFT) v &= ~0x04;
        if (pressed & ARC_RIGHT) v &= ~0x08;
        if (coin_frames) v &= ~0x10;
        if (pressed & ARC_FIRE) v &= ~0x80;
        return v;
    }
}

static void pengo_wr(uint16_t a, uint8_t d)
{
    if ((a & 0xFF00) != 0x9000)
        return;
    a &= 0xFF;
    if (a < 0x20)
        wsg_write(&S->wsg, a, d);
    else if (a < 0x30)
        S->pos[a - 0x20] = d;
    else if (a >= 0x40 && a < 0x48)
    {
        static const uint8_t bank_bit[8] = {0, 0, 1, 0, 0, 0, 2, 4};
        d &= 1;
        switch (a & 7)
        {
        case 0:
            S->irq_mask = d;
            if (!d)
                z80_irq(CPU, false);
            break;
        case 1: S->wsg.enable = d; break;
        case 3: S->flip = d; break;
        case 2: case 6: case 7:
            S->bank = d ? S->bank | bank_bit[a & 7] : S->bank & ~bank_bit[a & 7];
            break;
        }
    }
}

static void out(uint16_t port, uint8_t d)
{
    port &= 0xFF;
    switch (arc.game->variant)
    {
    case V_DREMSHPR:
        if (port == 7)
            S->ay.latch = d;
        else if (port == 6)
            ay_write(&S->ay, d);
        break;
    case V_VANVAN:
        if (port == 1 || port == 2)
            sn_write(&S->sn[port - 1], d);
        break;
    default:
        if (port == 0)
            CPU->r.irq_vector = d;
    }
}

static uint8_t swap2(uint8_t v, int a, int b) // Two data lines crossed
{
    return ((v >> a ^ v >> b) & 1) ? v ^ (1 << a | 1 << b) : v;
}

// Eyes and Mr. TNT: D3 and D5 crossed on the program ROMs; D4 and D6, A0 and A2 on the graphics ROMs
static void eyes_decode(void)
{
    uint8_t *rom = arc.rom[R_CPU], *gfx = arc.rom[R_GFX], t[8];
    for (int i = 0; i < 0x4000; i++)
        rom[i] = swap2(rom[i], 3, 5);
    for (int i = 0; i < 0x2000; i += 8)
    {
        for (int j = 0; j < 8; j++)
            t[j] = swap2(gfx[i + ((j & 2) | (j >> 2 & 1) | (j & 1) << 2)], 4, 6);
        memcpy(gfx + i, t, 8);
    }
}

// Pac-Man Plus: the CPU module swaps and inverts data lines by a pattern the address picks
static void pacplus_decode(void)
{
    static const uint8_t method[6][9] = {
        {7, 6, 5, 4, 3, 2, 1, 0, 0x00}, {7, 6, 5, 4, 3, 2, 1, 0, 0x28}, {6, 1, 3, 2, 5, 7, 0, 4, 0x96},
        {6, 1, 5, 2, 3, 7, 0, 4, 0xbe}, {0, 3, 7, 6, 4, 2, 1, 5, 0xd5}, {0, 3, 4, 6, 7, 2, 1, 5, 0xdd}};
    static const uint8_t pick[32] = {0, 2, 4, 2, 4, 0, 4, 2, 2, 0, 2, 2, 4, 0, 4, 2,
                                     2, 2, 4, 0, 4, 2, 4, 0, 0, 4, 0, 4, 4, 2, 4, 2};
    uint8_t *rom = arc.rom[R_CPU];
    for (int a = 0; a < 0x4000; a++)
    {
        const uint8_t *m = method[pick[(a & 1) | (a >> 1 & 2) | (a >> 3 & 4) | (a >> 4 & 8) | (a >> 5 & 16)] ^ (a >> 11 & 1)];
        uint8_t v = 0;
        for (int b = 0; b < 8; b++)
            v = v << 1 | (rom[a] >> m[b] & 1);
        rom[a] = v ^ m[8];
    }
}

// Ponpoko: each character's two halves, and each sprite's four quarters, sit in another order in the ROMs
static void ponpoko_decode(void)
{
    uint8_t *gfx = arc.rom[R_GFX], t[8];
    for (int i = 0; i < 0x1000; i += 0x10)
        memcpy(t, gfx + i, 8), memcpy(gfx + i, gfx + i + 8, 8), memcpy(gfx + i + 8, t, 8);
    for (int i = 0x1000; i < 0x2000; i += 0x20)
        memcpy(t, gfx + i + 0x18, 8), memmove(gfx + i + 8, gfx + i, 0x18), memcpy(gfx + i, t, 8);
}

static uint8_t swap_bits(uint8_t v) // 0,4,5,7,6,3,2,1
{
    return (v & 1) << 7 | (v >> 4 & 1) << 6 | (v >> 5 & 1) << 5 | (v >> 7 & 1) << 4 | (v >> 6 & 1) << 3 |
           (v >> 3 & 1) << 2 | (v >> 2 & 1) << 1 | (v >> 1 & 1);
}

static int swap_addr(int i, const uint8_t *order, int n)
{
    int a = 0;
    while (n--)
        a = a << 1 | (i >> *order++ & 1);
    return a;
}

// The Ms. Pac-Man daughterboard: three scrambled ROMs laid over the Pac-Man program. The Pac-Man program as it was
// is kept at 4000 of the region, for while the board is off.
static bool mspacman_decode(void)
{
    static const uint8_t o12[] = {11, 3, 7, 9, 10, 8, 6, 5, 4, 2, 1, 0};
    static const uint8_t o5[] = {8, 7, 5, 9, 10, 6, 3, 4, 2, 1, 0};
    static const uint16_t patches[][2] = {
        {0x0410, 0x8008}, {0x08e0, 0x81d8}, {0x0a30, 0x8118}, {0x0bd0, 0x80d8}, {0x0c20, 0x8120}, {0x0e58, 0x8168},
        {0x0ea8, 0x8198}, {0x1000, 0x8020}, {0x1008, 0x8010}, {0x1288, 0x8098}, {0x1348, 0x8048}, {0x1688, 0x8088},
        {0x16b0, 0x8188}, {0x16d8, 0x80c8}, {0x16f8, 0x81c8}, {0x19a8, 0x80a8}, {0x19b8, 0x81a8}, {0x2060, 0x8148},
        {0x2108, 0x8018}, {0x21a0, 0x81a0}, {0x2298, 0x80a0}, {0x23e0, 0x80e8}, {0x2418, 0x8000}, {0x2448, 0x8058},
        {0x2470, 0x8140}, {0x2488, 0x8080}, {0x24b0, 0x8180}, {0x24d8, 0x80c0}, {0x24f8, 0x81c0}, {0x2748, 0x8050},
        {0x2780, 0x8090}, {0x27b8, 0x8190}, {0x2800, 0x8028}, {0x2b20, 0x8100}, {0x2b30, 0x8110}, {0x2bf0, 0x81d0},
        {0x2cc0, 0x80d0}, {0x2cd8, 0x80e0}, {0x2cf0, 0x81e0}, {0x2d60, 0x8160}};
    uint8_t *rom = arc.rom[R_CPU], *src = arc_alloc(0x4000, false);
    if (!src)
        return false;
    memcpy(src, rom + 0x8000, 0x4000);
    memcpy(rom + 0x4000, rom, 0x4000);
    for (int i = 0; i < 0x1000; i++)
        rom[0x3000 + i] = swap_bits(src[0x3000 + swap_addr(i, o12, 12)]);
    for (int i = 0; i < 0x800; i++)
    {
        rom[0x8000 + i] = swap_bits(src[0x0000 + swap_addr(i, o5, 11)]);
        rom[0x8800 + i] = swap_bits(src[0x1800 + swap_addr(i, o12 + 1, 11)]);
        rom[0x9000 + i] = swap_bits(src[0x1000 + swap_addr(i, o12 + 1, 11)]);
        rom[0x9800 + i] = rom[0x1800 + i];
    }
    memcpy(rom + 0xA000, rom + 0x2000, 0x1000);
    memcpy(rom + 0xB000, rom + 0x7000, 0x1000);
    for (size_t i = 0; i < sizeof(patches) / sizeof(patches[0]); i++)
        memcpy(rom + patches[i][0], rom + patches[i][1], 8);
    free(src);
    return true;
}

// A read or a write at one of these places turns the added board off, or on at 3ff8 (MAME mspacman_map). The start-up
// test depends on it: going through the ROMs from 0000 up it passes 0038, so it adds up the Pac-Man program, and
// carries on in Ms. Pac-Man's once it reaches 3ff8.
static uint8_t ms_mapped; // What the memory map shows now; S->plain is what it should show

static void ms_map(void)
{
    const uint8_t *rom = arc.rom[R_CPU];
    ms_mapped = S->plain;
    z80_map(CPU, 0x0000, 0x3FFF, ms_mapped ? rom + 0x4000 : rom, NULL);
    z80_map(CPU, 0x8000, 0xBFFF, ms_mapped ? rom + 0x4000 : rom + 0x8000, NULL);
    static const uint16_t watched[] = {0x0000, 0x1400, 0x2000, 0x3C00, 0x8000, 0x9400}; // The pages these places are in
    for (size_t i = 0; i < sizeof(watched) / sizeof(watched[0]); i++)
        z80_map(CPU, watched[i], watched[i], NULL, NULL);
}

static void ms_touch(uint16_t a)
{
    switch (a >> 3)
    {
    case 0x0038 >> 3: case 0x03B0 >> 3: case 0x1600 >> 3: case 0x2120 >> 3:
    case 0x3FF0 >> 3: case 0x8000 >> 3: case 0x97F0 >> 3: S->plain = 1; break;
    case 0x3FF8 >> 3: S->plain = 0; break;
    default: return;
    }
    if (S->plain != ms_mapped)
        ms_map();
}

static uint8_t ms_rd(uint16_t a)
{
    if (a & 0x4000)
        return rd(a);
    ms_touch(a);
    return arc.rom[R_CPU][S->plain ? 0x4000 | (a & 0x3FFF) : a];
}

static void ms_wr(uint16_t a, uint8_t d)
{
    if (a & 0x4000)
        wr(a, d);
    else
        ms_touch(a);
}

static void map(void)
{
    uint8_t *rom = arc.rom[R_CPU];
    int variant = arc.game->variant;
    bool high = arc.game->region_size[R_CPU] > 0x4000; // Own ROM at 8000; otherwise A15 is not decoded
    if (variant == V_PENGO)
    {
        CPU->read = pengo_rd, CPU->write = pengo_wr;
        z80_map(CPU, 0x0000, 0x7FFF, rom, NULL);
        z80_map(CPU, 0x8000, 0x83FF, S->vram, S->vram);
        z80_map(CPU, 0x8400, 0x87FF, S->vram + 0x400, S->vram + 0x400);
        z80_map(CPU, 0x8800, 0x8FFF, S->ram, S->ram);
        return;
    }
    if (variant == V_JRPACMAN)
    {
        CPU->read = jr_rd, CPU->write = jr_wr, CPU->out = out;
        z80_map(CPU, 0x0000, 0x3FFF, rom, NULL);
        z80_map(CPU, 0x4000, 0x47FF, S->vram, S->vram); // One memory for the maze, its colours and the four side columns
        z80_map(CPU, 0x4800, 0x4FFF, S->ram, S->ram);
        z80_map(CPU, 0x8000, 0xDFFF, rom + 0x8000, NULL);
        return;
    }
    CPU->read = rd, CPU->write = wr, CPU->out = out;
    z80_map(CPU, 0x0000, 0x3FFF, rom, NULL);
    z80_map(CPU, 0x8000, 0xBFFF, high ? rom + 0x8000 : rom, NULL);
    for (int m = 0; m < 4; m++)
    {
        uint16_t base = 0x4000 | (m & 1) << 13 | (m & 2) << 14;
        z80_map(CPU, base, base + 0x3FF, S->vram, S->vram);
        z80_map(CPU, base + 0x400, base + 0x7FF, S->vram + 0x400, S->vram + 0x400);
        if (SANRITSU(variant))
            z80_map(CPU, base + 0x800, base + 0xFFF, S->ram, S->ram);
        else
            z80_map(CPU, base + 0xC00, base + 0xFFF, S->ram + 0x400, S->ram + 0x400);
    }
    if (variant == V_MSPACMAN)
    {
        CPU->read = ms_rd, CPU->write = ms_wr;
        ms_map();
    }
}

static bool init(void)
{
    static arc_gfx_layout_t tile_layout = {
        8, 8, 2, 256, {0, 4}, {64, 65, 66, 67, 0, 1, 2, 3}, {0, 8, 16, 24, 32, 40, 48, 56}, 128};
    static arc_gfx_layout_t sprite_layout = {
        16, 16, 2, 64, {0, 4},
        {64, 65, 66, 67, 128, 129, 130, 131, 192, 193, 194, 195, 0, 1, 2, 3},
        {0, 8, 16, 24, 32, 40, 48, 56, 256, 264, 272, 280, 288, 296, 304, 312}, 512};
    int variant = arc.game->variant;
    if (variant == V_EYES)
        eyes_decode();
    else if (variant == V_PACPLUS)
        pacplus_decode();
    else if (variant == V_PONPOKO)
        ponpoko_decode();
    else if (variant == V_JRPACMAN)
        jrpacman_decode();
    xoff = variant == V_VANVAN ? 16 : 0;
    int sets = variant == V_PENGO || variant == V_JRPACMAN ? 2 : 1;
    if (variant == V_PENGO) // Each ROM holds one set's characters, then its sprites: put the two sets of characters first
    {
        uint8_t *gfx = arc.rom[R_GFX], t[64];
        for (int i = 0x1000; i < 0x2000; i += sizeof(t))
            memcpy(t, gfx + i, sizeof(t)), memcpy(gfx + i, gfx + i + 0x1000, sizeof(t)), memcpy(gfx + i + 0x1000, t, sizeof(t));
    }
    tile_layout.count = 256 * sets, sprite_layout.count = 64 * sets;
    if (!arc_decode_gfx(&tiles, arc.rom[R_GFX], &tile_layout) ||
        !arc_decode_gfx(&sprites, arc.rom[R_GFX] + 0x1000 * sets, &sprite_layout))
        return false;
    if (variant == V_MSPACMAN && !mspacman_decode())
        return false;
    if (variant == V_JRPACMAN) // The colours come as two four-bit PROMs
        for (int i = 0; i < 32; i++)
            arc.rom[R_PROM][i] = (arc.rom[R_PROM][0x200 + i] & 0x0F) | arc.rom[R_PROM][0x300 + i] << 4;
    for (int i = 0; i < 32; i++)
        arc.palette[i] = arc_rgb332(arc.rom[R_PROM][i]);
    for (int i = 0; i < 256; i++)
        lut[i] = arc.rom[R_PROM][0x20 + i] & 0x0F, lut[256 + i] = lut[i] | 0x10;
    map();
    return true;
}

static void reset(void)
{
    ay_reset(&S->ay);
    sn_reset(&S->sn[0]), sn_reset(&S->sn[1]);
}

// 18.432 MHz / 6 = 3.072 MHz, 264 lines of 192 cycles. The interrupt comes as the beam leaves the picture.
static void ARC_HOT frame(uint32_t buttons)
{
    static uint32_t before;
    if (buttons & ~before & ARC_COIN)
        coin_frames = 3; // Pengo's start-up test wants 2 to 9 pictures; MAME gives 2
    else if (coin_frames)
        coin_frames--;
    before = pressed = buttons;
    if (arc.game->variant == V_MSPACMAN && ms_mapped != S->plain) // After a reset or a loaded state
        ms_map();
    if (S->irq_mask)
    {
        if (SANRITSU(arc.game->variant))
            z80_nmi(CPU);
        else
            z80_irq(CPU, true);
    }
    z80_run(CPU, 264 * 192);
}

static void draw_sprites(uint8_t *fb, int pitch, const uint8_t *colours, int set, bool pengo)
{
    const state_t *s = S;
    const arc_clip_t middle = {16 - xoff, 0, 271 - xoff, 223};
    const uint8_t *code = s->ram + 0x7F0;
    for (int o = 14; o >= 0; o -= 2)
    {
        int x = 272 - xoff - s->pos[o + 1], y = s->pos[o] - 31 + (o <= 4 && !pengo); // Pac-Man boards: the first three sit one line lower
        const uint8_t *pens = colours + (code[o + 1] & 0x1F) * 4;
        for (int wrap = 0; wrap <= 256; wrap += 256)
            arc_draw_mask(fb, pitch, &middle, &sprites, code[o] >> 2 | set << 6, pens, (s->bank & 1) << 4, code[o] & 1, code[o] & 2, x - wrap, y);
    }
}

static void render(uint8_t *fb, int pitch)
{
    const state_t *s = S;
    const arc_clip_t full = {0, 0, 287 - 2 * xoff, 223};
    bool pengo = arc.game->variant == V_PENGO;
    const uint8_t *colours = lut + (s->bank & 1) * 256 + (s->bank & 2) * 64; // Always the first table on a Pac-Man board
    int set = s->bank >> 2 & 1;
    if (arc.game->variant == V_JRPACMAN)
    {
        // The maze is 54 rows long and moves under the picture; each of its columns has one colour. The two columns
        // at either end stand still and have their own colours. The maze can be put over the sprites.
        bool over = s->bank & 8;
        int chars = s->bank >> 4 & 1;
        if (over)
        {
            for (int y = 0; y < 224; y++)
                memset(fb + y * pitch, lut[0], 288);
            draw_sprites(fb, pitch, colours, s->bank >> 5 & 1, false);
        }
        for (int col = 0; col < 36; col++)
        {
            int c = col - 2;
            bool side = c & 0x20;
            for (int row = 0; row < (side ? 28 : 54); row++)
            {
                int i = side ? row + 2 + (((c & 3) | 0x38) << 5) : c + ((row + 2) << 5);
                int x = col * 8, y = row * 8;
                if (!side && (y = (y - s->scroll) % 432) < -7)
                    y += 432;
                if (y > 223)
                    continue;
                if (s->flip)
                    x = 280 - x, y = 216 - y;
                const uint8_t *pens = colours + (s->vram[side ? i + 0x80 : c] & 0x1F) * 4;
                if (over)
                    arc_draw_mask(fb, pitch, &full, &tiles, s->vram[i] | chars << 8, pens, -1, s->flip, s->flip, x, y);
                else
                    arc_draw(fb, pitch, &full, &tiles, s->vram[i] | chars << 8, pens, s->flip, s->flip, x, y);
            }
        }
        if (!over)
            draw_sprites(fb, pitch, colours, s->bank >> 5 & 1, false);
        return;
    }
    for (int row = 0; row < 28; row++)
        for (int col = 0; col < 36; col++)
        {
            int r = row + 2, c = col - 2;
            int i = (c & 0x20) ? r + ((c & 0x1F) << 5) : c + (r << 5);
            int x = col * 8, y = row * 8;
            if (s->flip)
                x = 280 - x, y = 216 - y;
            arc_draw(fb, pitch, &full, &tiles, s->vram[i] | set << 8, colours + (s->vram[0x400 + i] & 0x1F) * 4, s->flip, s->flip, x - xoff, y);
        }
    draw_sprites(fb, pitch, colours, set, pengo);
}

static void audio(int16_t *out, int count)
{
    int32_t mix[count];
    memset(mix, 0, sizeof(mix));
    if (arc.game->variant == V_DREMSHPR)
    {
        ay_mix(&S->ay, 1789750, mix, count, arc.sample_rate);
        for (int i = 0; i < count; i++)
            mix[i] = mix[i] * 3 / 4;
    }
    else if (arc.game->variant == V_VANVAN)
        sn_mix(&S->sn[0], 1789750, mix, count, arc.sample_rate), sn_mix(&S->sn[1], 1789750, mix, count, arc.sample_rate);
    else
        wsg_mix(&S->wsg, arc.rom[R_SOUND], mix, count, arc.sample_rate);
    for (int i = 0; i < count; i++)
        out[i] = mix[i] > 32767 ? 32767 : mix[i];
}

#define COINS(shift, a, b, c, d) {"Coins per game", "1|2|Two games a coin|Free play", 0, 3 << shift, {a << shift, b << shift, c << shift, d << shift}}
#define BOARD(name, w, turn, dip1, dip2, ...)                                                                   \
    static const arc_dip_t name##_dips[] = {__VA_ARGS__, {0}};                                                  \
    static const arc_board_t name##_board = {                                                                   \
        .width = w, .height = 224, .rotate = turn, .fps = 60.606f, .state_size = sizeof(state_t),               \
        .init = init, .reset = reset, .frame = frame, .render = render, .audio = audio,                         \
        .dips = name##_dips, .dip_default = {dip1, dip2}}

BOARD(pacman, 288, 90, 0xC9, 0x00,
      {"Lives", "1|2|3|5", 0, 0x0C, {0x00, 0x04, 0x08, 0x0C}},
      {"Bonus life", "10000|15000|20000|None", 0, 0x30, {0x00, 0x10, 0x20, 0x30}},
      {"Difficulty", "Normal|Hard", 0, 0x40, {0x40, 0x00}});
BOARD(crush, 288, 90, 0x31, 0x00,
      COINS(0, 1, 3, 2, 0),
      {"Lives", "3|4|5|6", 0, 0x0C, {0x00, 0x04, 0x08, 0x0C}},
      {"First pattern", "Easy|Hard", 0, 0x10, {0x10, 0x00}},
      {"Teleport holes", "Off|On", 0, 0x20, {0x20, 0x00}});
BOARD(eyes, 288, 90, 0xFB, 0x00,
      COINS(0, 3, 1, 2, 0),
      {"Lives", "2|3|4|5", 0, 0x0C, {0x0C, 0x08, 0x04, 0x00}},
      {"Bonus life", "50000|75000|100000|125000", 0, 0x30, {0x30, 0x20, 0x10, 0x00}});
BOARD(mrtnt, 288, 90, 0xFB, 0x00,
      COINS(0, 3, 1, 2, 0),
      {"Lives", "2|3|4|5", 0, 0x0C, {0x0C, 0x08, 0x04, 0x00}},
      {"Bonus life", "75000|100000|125000|150000", 0, 0x30, {0x30, 0x20, 0x10, 0x00}});
BOARD(lizwiz, 288, 90, 0xFB, 0x00,
      COINS(0, 3, 1, 2, 0),
      {"Lives", "2|3|4|5", 0, 0x0C, {0x0C, 0x08, 0x04, 0x00}},
      {"Bonus life", "75000|100000|125000|150000", 0, 0x30, {0x30, 0x20, 0x10, 0x00}},
      {"Difficulty", "Normal|Hard", 0, 0x40, {0x40, 0x00}});
BOARD(ponpoko, 288, 0, 0xE1, 0xB1,
      {"Lives", "2|3|4|5", 0, 0x30, {0x00, 0x10, 0x20, 0x30}},
      {"Bonus life", "10000|30000|50000|None", 0, 0x03, {0x01, 0x02, 0x03, 0x00}},
      {"Coins per game", "1|2|Free play", 1, 0x0F, {0x01, 0x02, 0x00}});
BOARD(dremshpr, 288, 270, 0xFF, 0x00,
      COINS(6, 3, 0, 2, 1),
      {"Lives", "3|4|5|6", 0, 0x30, {0x30, 0x20, 0x10, 0x00}},
      {"Bonus life", "30000|50000|70000|None", 0, 0x0C, {0x08, 0x04, 0x00, 0x0C}});
BOARD(vanvan, 256, 270, 0xFE, 0x00,
      COINS(6, 3, 0, 2, 1),
      {"Lives", "3|4|5|6", 0, 0x30, {0x30, 0x20, 0x10, 0x00}},
      {"Bonus life", "20000, 100000|40000, 140000|70000, 200000|None", 0, 0x0C, {0x08, 0x04, 0x00, 0x0C}});

BOARD(pengo, 288, 90, 0xB0, 0xCC,
      {"Lives", "2|3|4|5", 0, 0x18, {0x18, 0x10, 0x08, 0x00}},
      {"Bonus life", "30000|50000", 0, 0x01, {0x00, 0x01}},
      {"Difficulty", "Easy|Medium|Hard|Hardest", 0, 0xC0, {0xC0, 0x80, 0x40, 0x00}},
      {"Demo sounds", "On|Off", 0, 0x02, {0x00, 0x02}},
      {"Coins per game", "1|2|Two games a coin", 1, 0x0F, {0x0C, 0x04, 0x02}});

BOARD(jrpacman, 288, 90, 0xC9, 0x00,
      COINS(0, 1, 3, 2, 0),
      {"Lives", "1|2|3|5", 0, 0x0C, {0x00, 0x04, 0x08, 0x0C}},
      {"Bonus life", "10000|15000|20000|30000", 0, 0x30, {0x00, 0x10, 0x20, 0x30}},
      {"Difficulty", "Normal|Hard", 0, 0x40, {0x40, 0x00}});

#define PROMS(n1, n2, n3)                                                                                      \
    {n1, 0x2fc650bd, R_PROM, 0x00, 0x20}, {n2, 0x3eb3a8e4, R_PROM, 0x20, 0x100},                               \
    {n3, 0xa9cc86bf, R_SOUND, 0x00, 0x100}, {0}

static const arc_rom_t puckman_roms[] = {
    {"pm1_prg1.6e", 0xf36e88ab, R_CPU, 0x0000, 0x800}, {"pm1_prg2.6k", 0x618bd9b3, R_CPU, 0x0800, 0x800},
    {"pm1_prg3.6f", 0x7d177853, R_CPU, 0x1000, 0x800}, {"pm1_prg4.6m", 0xd3e8914c, R_CPU, 0x1800, 0x800},
    {"pm1_prg5.6h", 0x6bf4f625, R_CPU, 0x2000, 0x800}, {"pm1_prg6.6n", 0xa948ce83, R_CPU, 0x2800, 0x800},
    {"pm1_prg7.6j", 0xb6289b26, R_CPU, 0x3000, 0x800}, {"pm1_prg8.6p", 0x17a88c13, R_CPU, 0x3800, 0x800},
    {"pm1_chg1.5e", 0x2066a0b7, R_GFX, 0x0000, 0x800}, {"pm1_chg2.5h", 0x3591b89d, R_GFX, 0x0800, 0x800},
    {"pm1_chg3.5f", 0x9e39323a, R_GFX, 0x1000, 0x800}, {"pm1_chg4.5j", 0x1b1d9096, R_GFX, 0x1800, 0x800},
    PROMS("pm1-1.7f", "pm1-4.4a", "pm1-3.1m")};

static const arc_rom_t pacman_roms[] = {
    {"pacman.6e", 0xc1e6ab10, R_CPU, 0x0000, 0x1000}, {"pacman.6f", 0x1a6fb2d4, R_CPU, 0x1000, 0x1000},
    {"pacman.6h", 0xbcdd1beb, R_CPU, 0x2000, 0x1000}, {"pacman.6j", 0x817d94e3, R_CPU, 0x3000, 0x1000},
    {"pacman.5e", 0x0c944964, R_GFX, 0x0000, 0x1000}, {"pacman.5f", 0x958fedf9, R_GFX, 0x1000, 0x1000},
    PROMS("82s123.7f", "82s126.4a", "82s126.1m")};

static const arc_rom_t mspacman_roms[] = {
    {"pacman.6e", 0xc1e6ab10, R_CPU, 0x0000, 0x1000}, {"pacman.6f", 0x1a6fb2d4, R_CPU, 0x1000, 0x1000},
    {"pacman.6h", 0xbcdd1beb, R_CPU, 0x2000, 0x1000}, {"pacman.6j", 0x817d94e3, R_CPU, 0x3000, 0x1000},
    {"u5", 0xf45fbbcd, R_CPU, 0x8000, 0x0800}, {"u6", 0xa90e7000, R_CPU, 0x9000, 0x1000},
    {"u7", 0xc82cd714, R_CPU, 0xb000, 0x1000},
    {"5e", 0x5c281d01, R_GFX, 0x0000, 0x1000}, {"5f", 0x615af909, R_GFX, 0x1000, 0x1000},
    PROMS("82s123.7f", "82s126.4a", "82s126.1m")};

static const arc_rom_t mspacmab_roms[] = {
    {"boot1", 0xd16b31b7, R_CPU, 0x0000, 0x1000}, {"boot2", 0x0d32de5e, R_CPU, 0x1000, 0x1000},
    {"boot3", 0x1821ee0b, R_CPU, 0x2000, 0x1000}, {"boot4", 0x165a9dd8, R_CPU, 0x3000, 0x1000},
    {"boot5", 0x8c3e6de6, R_CPU, 0x8000, 0x1000}, {"boot6", 0x368cb165, R_CPU, 0x9000, 0x1000},
    {"5e", 0x5c281d01, R_GFX, 0x0000, 0x1000}, {"5f", 0x615af909, R_GFX, 0x1000, 0x1000},
    PROMS("82s123.7f", "82s126.4a", "82s126.1m")};

#define SIZES(cpu) {[R_CPU] = cpu, [R_GFX] = 0x2000, [R_PROM] = 0x120, [R_SOUND] = 0x100}
const arc_game_t arc_puckman = {"puckman", NULL, "Puck Man", &pacman_board, V_PACMAN, puckman_roms, SIZES(0x4000)};
const arc_game_t arc_pacman = {"pacman", "puckman", "Pac-Man", &pacman_board, V_PACMAN, pacman_roms, SIZES(0x4000)};
const arc_game_t arc_mspacman = {"mspacman", "pacman", "Ms. Pac-Man", &pacman_board, V_MSPACMAN, mspacman_roms, SIZES(0xC000)};
const arc_game_t arc_mspacmab = {"mspacmab", "mspacman", "Ms. Pac-Man (bootleg)", &pacman_board, V_MSPACMAB, mspacmab_roms, SIZES(0xC000)};

// The games below came from other makers, on Pac-Man boards or on their own copies of the design
#define SET(id, parent, title, variant, cpu, ...)                                                               \
    static const arc_rom_t id##_roms[] = {__VA_ARGS__, {0}};                                                    \
    const arc_game_t arc_##id = {#id, parent, title, &id##_board, variant, id##_roms, SIZES(cpu)}
#define P(file, crc, at) {file, crc, R_CPU, at, 0x1000}
#define G(file1, crc1, file2, crc2) {file1, crc1, R_GFX, 0x0000, 0x1000}, {file2, crc2, R_GFX, 0x1000, 0x1000}
#define C(file1, crc1, file2, crc2) {file1, crc1, R_PROM, 0x00, 0x20}, {file2, crc2, R_PROM, 0x20, 0x100}
#define W {"82s126.1m", 0xa9cc86bf, R_SOUND, 0x00, 0x100}

SET(crush, NULL, "Crush Roller", V_CRUSH, 0x4000,
    P("crushkrl.6e", 0xa8dd8f54, 0x0000), P("crushkrl.6f", 0x91387299, 0x1000), P("crushkrl.6h", 0xd4455f27, 0x2000),
    P("crushkrl.6j", 0xd59fc251, 0x3000), G("maketrax.5e", 0x91bad2da, "maketrax.5f", 0xaea79f55),
    C("82s123.7f", 0x2fc650bd, "2s140.4a", 0x63efb927), W);
SET(eyes, NULL, "Eyes", V_EYES, 0x4000,
    P("d7", 0x3b09ac89, 0x0000), P("e7", 0x97096855, 0x1000), P("f7", 0x731e294e, 0x2000), P("h7", 0x22f7a719, 0x3000),
    G("d5", 0xd6af0030, "e5", 0xa42b5201), C("82s123.7f", 0x2fc650bd, "82s129.4a", 0xd8d78829), W);
SET(mrtnt, NULL, "Mr. TNT", V_EYES, 0x4000,
    P("tnt.1", 0x0e836586, 0x0000), P("tnt.2", 0x779c4c5b, 0x1000), P("tnt.3", 0xad6fc688, 0x2000),
    P("tnt.4", 0xd77557b3, 0x3000), G("tnt.5", 0x3038cc0e, "tnt.6", 0x97634d8b),
    C("82s123.7f", 0x2fc650bd, "82s126.4a", 0x3eb3a8e4), W);
SET(lizwiz, NULL, "Lizard Wizard", V_LIZWIZ, 0xC000,
    P("6e.cpu", 0x32bc1990, 0x0000), P("6f.cpu", 0xef24b414, 0x1000), P("6h.cpu", 0x30bed83d, 0x2000),
    P("6j.cpu", 0xdd09baeb, 0x3000), P("wiza", 0xf6dea3a6, 0x8000), P("wizb", 0xf27fb5a8, 0x9000),
    G("5e.cpu", 0x45059e73, "5f.cpu", 0xd2469717), C("7f.cpu", 0x7549a947, "4a.cpu", 0x5fdca536), W);
#define pacplus_board pacman_board
SET(pacplus, NULL, "Pac-Man Plus", V_PACPLUS, 0x4000,
    P("pacplus.6e", 0xd611ef68, 0x0000), P("pacplus.6f", 0xc7207556, 0x1000), P("pacplus.6h", 0xae379430, 0x2000),
    P("pacplus.6j", 0x5a6dff7b, 0x3000), G("pacplus.5e", 0x022c35da, "pacplus.5f", 0x4de65cdd),
    C("pacplus.7f", 0x063dd53a, "pacplus.4a", 0xe271a166), W);
SET(ponpoko, NULL, "Ponpoko", V_PONPOKO, 0xC000,
    P("ppokoj1.bin", 0xffa3c004, 0x0000), P("ppokoj2.bin", 0x4a496866, 0x1000), P("ppokoj3.bin", 0x17da6ca3, 0x2000),
    P("ppokoj4.bin", 0x9d39a565, 0x3000), P("ppoko5.bin", 0x54ca3d7d, 0x8000), P("ppoko6.bin", 0x3055c7e0, 0x9000),
    P("ppoko7.bin", 0x3cbe47ca, 0xA000), P("ppokoj8.bin", 0x04b63fc6, 0xB000),
    G("ppoko9.bin", 0xb73e1a06, "ppoko10.bin", 0x62069b5d), C("82s123.7f", 0x2fc650bd, "82s126.4a", 0x3eb3a8e4), W);
SET(dremshpr, NULL, "Dream Shopper", V_DREMSHPR, 0xC000,
    P("red_1.50", 0x830c6361, 0x0000), P("red_2.51", 0xd22551cc, 0x1000), P("red_3.52", 0x0713a34a, 0x2000),
    P("red_4.53", 0xf38bcaaa, 0x3000), P("red_5.39", 0x6a382267, 0x8000), P("red_6.40", 0x4cf8b121, 0x9000),
    P("red_7.41", 0xbd4fc4ba, 0xA000), G("red-20.18", 0x2d6698dc, "red-21.19", 0x38c9ce9b),
    C("6331-1.6", 0xce1d9503, "6301-1.37", 0x39d6fb5c));
SET(vanvan, NULL, "Van-Van Car", V_VANVAN, 0xC000,
    P("van-1.50", 0xcf1b2df0, 0x0000), P("van-2.51", 0xdf58e1cb, 0x1000), P("van-3.52", 0x15571e24, 0x2000),
    P("van-4.53", 0xb724cbe0, 0x3000), P("van-5.39", 0xdb67414c, 0x8000),
    G("van-20.18", 0x60efbe66, "van-21.19", 0x5dd53723), C("6331-1.6", 0xce1d9503, "6301-1.37", 0x4b803d9f));

// Bally Midway's Jr. Pac-Man: more program, two sets of graphics, a maze longer than the screen
#define JRPACMAN(id, parent, title, first, crc)                                                                 \
    static const arc_rom_t id##_roms[] = {                                                                      \
        {first, crc, R_CPU, 0x0000, 0x2000}, {"jr.pac-man_8e_11-9-83.8e", 0xec889e94, R_CPU, 0x2000, 0x2000},  \
        {"jr.pac-man_8h_11-9-83.8h", 0x35f1fc6e, R_CPU, 0x8000, 0x2000},                                        \
        {"jr.pac-man_8j_11-9-83.8j", 0x9737099e, R_CPU, 0xA000, 0x2000},                                        \
        {"jr.pac-man_8k_11-9-83.8k", 0x5252dd97, R_CPU, 0xC000, 0x2000},                                        \
        {"jr.pac-man_2c_11-9-83.2c", 0x0527ff9b, R_GFX, 0x0000, 0x2000},                                        \
        {"jr.pac-man_2e_11-9-83.2e", 0x73477193, R_GFX, 0x2000, 0x2000},                                        \
        {"a290-27axv-bxhd.9e", 0x029d35c4, R_PROM, 0x200, 0x100}, {"a290-27axv-cxhd.9f", 0xeee34a79, R_PROM, 0x300, 0x100}, \
        {"a290-27axv-axhd.9p", 0x9f6ea9d8, R_PROM, 0x20, 0x100}, {"a290-27axv-dxhd.7p", 0xa9cc86bf, R_SOUND, 0x00, 0x100}, {0}}; \
    const arc_game_t arc_##id = {#id, parent, title, &jrpacman_board, V_JRPACMAN, id##_roms,                    \
                                 {[R_CPU] = 0xE000, [R_GFX] = 0x4000, [R_PROM] = 0x400, [R_SOUND] = 0x100}}
JRPACMAN(jrpacman, NULL, "Jr. Pac-Man", "jr.pac-man_8d_11-9-83.8d", 0xe3fa972e);
JRPACMAN(jrpacmanf, "jrpacman", "Jr. Pac-Man (speed-up)", "fast_jr.8d", 0x461e8b57);

// Sega's Pengo: the two sets that run on a plain Z80. The others need Sega's encrypted CPU modules.
#define PENGO(id, parent, title, ...)                                                                           \
    static const arc_rom_t id##_roms[] = {                                                                      \
        __VA_ARGS__,                                                                                            \
        {"epr-1640.ic92", 0xd7eec6cd, R_GFX, 0x0000, 0x2000}, {"epr-1695.ic105", 0x5bfd26e9, R_GFX, 0x2000, 0x2000}, \
        {"pr1633.ic78", 0x3a5844ec, R_PROM, 0x00, 0x20}, {"pr1634.ic88", 0x766b139b, R_PROM, 0x20, 0x400},     \
        {"pr1635.ic51", 0xc29dea27, R_SOUND, 0x00, 0x100}, {0}};                                                \
    const arc_game_t arc_##id = {#id, parent, title, &pengo_board, V_PENGO, id##_roms,                          \
                                 {[R_CPU] = 0x8000, [R_GFX] = 0x4000, [R_PROM] = 0x420, [R_SOUND] = 0x100}}
PENGO(pengo, NULL, "Pengo",
      P("epr-5128.ic8", 0x3dfeb20e, 0x0000), P("epr-5129.ic7", 0x1db341bd, 0x1000), P("epr-5130.ic15", 0x7c2842d5, 0x2000),
      P("epr-5131a.ic14", 0x6e3c1f2f, 0x3000), P("epr-5132.ic21", 0x95f354ff, 0x4000), P("epr-5133.ic20", 0x0fdb04b8, 0x5000),
      P("epr-5134.ic32", 0xe5920728, 0x6000), P("epr-5135a.ic31", 0x13de47ed, 0x7000));
PENGO(pengoj, "pengo", "Pengo (Japan)",
      P("epr-5120.ic8", 0xf01afb60, 0x0000), P("epr-5121.ic7", 0x2eb38353, 0x1000), P("epr-5122.ic15", 0xc33400d7, 0x2000),
      P("epr-5123.ic14", 0x6a85c6a2, 0x3000), P("epr-5124.ic21", 0x95f354ff, 0x4000), P("epr-5125.ic20", 0x1a42310f, 0x5000),
      P("epr-5126.ic32", 0xe5920728, 0x6000), P("epr-5127.ic31", 0xa7d3d1d6, 0x7000));
