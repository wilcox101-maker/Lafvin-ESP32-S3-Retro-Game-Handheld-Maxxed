// Cartridges: plain ROMs, the memory mappers of the big ones, battery memory, and Konami's sound chip (SCC).
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Mappers from the MSX Wiki's "MegaROM Mappers", the sound chip from BiFi's "Konami SCC Sound Chip".
// Cross Blaim's and Harry Fox's own boards as Enen measured them (notes in openMSX's sources).
#include <string.h>
#include "internal.h"

#define C (msx.c)
const char *const msx_mapper_names[MSX_MAPPER_COUNT] = {"Auto", "Plain", "Konami", "Konami SCC", "ASCII 8K", "ASCII 16K", "R-Type",
                                                          "Cross Blaim", "Harry Fox", "Majutsushi"};

static uint32_t bank_mask(int bank_size) // Banks, rounded up to a power of two, less one
{
    uint32_t n = 1;
    while (n * bank_size < msx.cart_size)
        n <<= 1;
    return n - 1;
}

static int word(uint32_t offset) { return msx.cart[offset] | (msx.cart[offset + 1] << 8); }
static bool mark(uint32_t offset) { return msx.cart_size > offset + 16 && msx.cart[offset] == 'A' && msx.cart[offset + 1] == 'B'; }

// Where the CPU sees the start of a ROM without a mapper. The start-up mark "AB" must land on 4000h or 8000h, and the
// addresses behind it (the program's start, or a BASIC program's text) tell which.
static int plain_base(void)
{
    if (msx.cart_size > 0xC000)
        return 0;
    for (uint32_t offset = 0; offset <= 0x4000; offset += 0x4000)
    {
        if (!mark(offset))
            continue;
        int address = word(offset + 2) ? word(offset + 2) : word(offset + 8);
        if (offset == 0 && address && address < 0x4000) // Runs below 4000h: a ROM that shows up everywhere
            return 0;
        if (address >= 0x8000 && address < 0xC000 && (offset || msx.cart_size <= 0x4000))
            return 0x8000 - offset;
        return offset ? 0 : 0x4000;
    }
    return 0x4000;
}

// Programs that look like something else
static const struct { uint32_t size, sum; msx_mapper_t mapper; } known[] = {
    {0x20000, 0xFBDFD15C, MSX_MAPPER_MAJUTSUSHI}, // Hai no Majutsushi: Konami's mapper and an 8-bit sound output
    {0x0C000, 0x26F60F63, MSX_MAPPER_KONAMI},     // Spy vs Spy II
};

// A program for a mapper switches banks with LD (address),A. Count which addresses it uses.
static msx_mapper_t detect(void)
{
    const uint8_t *p = msx.cart;
    size_t size = msx.cart_size;
    for (int i = 0; i < sizeof(known) / sizeof(*known); i++)
    {
        uint32_t sum = 2166136261u; // FNV-1a
        for (size_t k = 0; size == known[i].size && k < size; k++)
            sum = (sum ^ p[k]) * 16777619u;
        if (sum == known[i].sum)
            return known[i].mapper;
    }
    if (size <= 0xC000)
        return MSX_MAPPER_PLAIN;
    int ascii8 = 0, at_6000 = 0, at_7000 = 0, at_8000 = 0, at_9000 = 0, at_a000 = 0, at_b000 = 0, at_77ff = 0, at_4045 = 0;
    for (size_t i = 0; i + 2 < size; i++)
    {
        if (p[i] != 0x32)
            continue;
        switch (word(i + 1))
        {
        case 0x6800: case 0x7800: ascii8++; break;
        case 0x6000: at_6000++; break;
        case 0x7000: at_7000++; break;
        case 0x8000: at_8000++; break;
        case 0x9000: at_9000++; break;
        case 0xA000: at_a000++; break;
        case 0xB000: at_b000++; break;
        case 0x77FF: case 0x7FFF: at_77ff++; break;
        case 0x4045: at_4045++; break;
        }
    }
    if (size == 0x10000)
    {
        if (at_4045)
            return MSX_MAPPER_CROSS_BLAIM;
        if (mark(0) && mark(0x4000) && word(0x4002) >= 0x8000 && at_6000 && at_7000)
            return MSX_MAPPER_HARRY_FOX;
        if (mark(0x4000) || !mark(0))
            return MSX_MAPPER_PLAIN;
    }
    if (size == 0x60000 && at_7000 && !ascii8 && !at_9000) // The only one of this size
        return MSX_MAPPER_RTYPE;
    // 6000h and 7000h belong to several mappers, so the others decide. Stray hits are common; both halves of a pair
    // are not. (Rules checked against 90 cartridges with mappers.)
    if (ascii8)
        return MSX_MAPPER_ASCII8;
    if (at_9000 && at_b000)
        return MSX_MAPPER_SCC;
    if (at_8000 && at_a000)
        return MSX_MAPPER_KONAMI;
    if (!at_7000 && !at_77ff && at_6000 < 2) // No sign at all: these programs use LD (HL),A
        return MSX_MAPPER_ASCII8;
    return MSX_MAPPER_ASCII16;
}

void msx_set_cart(const uint8_t *data, size_t size, msx_mapper_t mapper)
{
    msx.cart = data, msx.cart_size = data ? size : 0;
    msx.mapper = mapper != MSX_MAPPER_AUTO ? mapper : detect();
    msx.cart_base = data ? plain_base() : 0;
    msx.sram_used = msx.sram_dirty = false;
}

msx_mapper_t msx_cart_mapper(void) { return msx.mapper; }

static int sram_blocks(void) // The very big ASCII 8K cartridges, Koei's, have 32 KB of battery memory; the bank's low bits pick
{
    return msx.mapper == MSX_MAPPER_ASCII8 && msx.cart_size >= 0x80000 ? 4 : 1;
}

uint8_t *msx_sram(size_t *size)
{
    *size = 0x2000 * sram_blocks();
    return msx.mapper == MSX_MAPPER_ASCII8 || msx.mapper == MSX_MAPPER_ASCII16 ? msx.sram : NULL;
}

bool msx_sram_changed(void)
{
    bool changed = msx.sram_dirty;
    msx.sram_dirty = false;
    return changed;
}

void cart_reset(void)
{
    for (int i = 0; i < 4; i++)
        C.cart_bank[i] = msx.mapper == MSX_MAPPER_KONAMI || msx.mapper == MSX_MAPPER_SCC || msx.mapper == MSX_MAPPER_MAJUTSUSHI ? i : 0;
}

// The battery memory answers to one bit above the ROM's: the next one, or the highest. Several at once are just a
// number that is too large, which shows the ROM again.
static bool is_sram(int window)
{
    unsigned extra = 0;
    if (msx.mapper == MSX_MAPPER_ASCII8)
        extra = C.cart_bank[window] & ~bank_mask(0x2000);
    else if (msx.mapper == MSX_MAPPER_ASCII16)
        extra = C.cart_bank[window >> 1] & ~bank_mask(0x4000);
    return extra && !(extra & (extra - 1));
}

static const uint8_t *piece(uint32_t offset) // 8 KB of the ROM
{
    return offset + 0x2000 <= msx.cart_size ? msx.cart + offset : NULL;
}

static const uint8_t *plain(int window) // 8 KB window 0-7 of the CPU's 64 KB
{
    int at = window * 0x2000 - msx.cart_base;
    if (msx.cart_size <= 0x4000 && msx.cart_base <= 0x4000 && at >= 0x4000 && at < 0x8000)
        at -= 0x4000; // 16 KB and less show up twice, as on the real boards
    if (msx.cart_size <= 0x2000 && at >= 0 && at < 0x4000)
        at = 0;
    return at < 0 ? NULL : piece(at);
}

void cart_map(int page)
{
    if (!msx.cart || msx.cart_size < 16)
        return;
    for (int half = 0; half < 2; half++)
    {
        int at = page * 0x4000 + half * 0x2000, window = (at - 0x4000) >> 13;
        const uint8_t *rd = NULL;
        if (msx.mapper == MSX_MAPPER_PLAIN)
            rd = plain(at >> 13);
        else if (page == 1 || page == 2)
        {
            int bank = C.cart_bank[window];
            switch (msx.mapper)
            {
            case MSX_MAPPER_ASCII16:
                bank = (C.cart_bank[window >> 1] & bank_mask(0x4000)) * 2 + half;
                break;
            case MSX_MAPPER_RTYPE:
                bank = C.cart_bank[1];
                bank = (page == 1 ? 0x17 : (bank & 0x10) ? bank & 0x17 : bank & 0x0F) * 2 + half;
                break;
            case MSX_MAPPER_CROSS_BLAIM: // 4000h stays, 8000h shows 1, 1, 2 or 3
                bank = (page == 1 ? 0 : (C.cart_bank[0] & 3) ? C.cart_bank[0] & 3 : 1) * 2 + half;
                break;
            case MSX_MAPPER_HARRY_FOX: // 0 or 2 at 4000h, 1 or 3 at 8000h
                bank = ((C.cart_bank[page - 1] & 1) * 2 + page - 1) * 2 + half;
                break;
            default:
                bank &= bank_mask(0x2000);
            }
            if (is_sram(window))
            {
                uint8_t *ram = msx.sram + (C.cart_bank[window] & (sram_blocks() - 1)) * 0x2000;
                msx.sram_used = true;
                for (int k = 0; k < 8; k++) // Writable in the upper half only; the 2 KB of a 16K board repeat
                {
                    uint8_t *kb = ram + (msx.mapper == MSX_MAPPER_ASCII16 ? k & 1 : k) * 0x400;
                    z80_map(&msx.cpu, at + k * 0x400, at + k * 0x400 + 0x3FF, kb, NULL);
                }
                continue;
            }
            rd = piece(bank * 0x2000);
        }
        if (rd)
            z80_map(&msx.cpu, at, at + 0x1FFF, rd, NULL);
        if (msx.mapper == MSX_MAPPER_SCC && window == 2 && (C.cart_bank[2] & 0x3F) == 0x3F)
            z80_map(&msx.cpu, 0x9800, 0x9FFF, NULL, NULL);
    }
}

uint8_t cart_read(uint16_t a) // Only the sound chip's 2 KB come here
{
    a &= 0xFF;
    return a < 0x80 ? C.scc.wave[a >> 5][a & 31] : 0xFF;
}

static void scc_write(int a, uint8_t v)
{
    scc_t *s = &C.scc;
    audio_catch_up();
    if (a < 0x80)
    {
        s->wave[a >> 5][a & 31] = v;
        if (a >= 0x60) // Two voices share the last one
            s->wave[4][a & 31] = v;
        return;
    }
    if (a >= 0xA0)
        return;
    a &= 15;
    if (a < 10)
    {
        uint16_t *p = &s->period[a >> 1];
        *p = (a & 1) ? (*p & 0xFF) | ((v & 15) << 8) : (*p & 0xF00) | v;
    }
    else if (a < 15)
        s->volume[a - 10] = v & 15;
    else
        s->enable = v;
}

static void set_bank(int i, uint8_t v)
{
    if (C.cart_bank[i] == v)
        return;
    C.cart_bank[i] = v;
    if (msx.mapper >= MSX_MAPPER_ASCII16 && msx.mapper <= MSX_MAPPER_HARRY_FOX)
        i = msx.mapper == MSX_MAPPER_CROSS_BLAIM ? 2 : i * 2;
    if (((C.slots >> (i < 2 ? 2 : 4)) & 3) == 1) // Shown at this moment?
        cart_map(i < 2 ? 1 : 2);
}

void cart_write(uint16_t a, uint8_t v)
{
    if (a < 0x4000 || a >= 0xC000)
        return;
    int window = (a - 0x4000) >> 13;
    if ((window >= 2 || (window == 0 && sram_blocks() > 1)) && is_sram(window))
    {
        msx.sram[(C.cart_bank[window] & (sram_blocks() - 1)) * 0x2000 + (a & (msx.mapper == MSX_MAPPER_ASCII16 ? 0x7FF : 0x1FFF))] = v;
        msx.sram_dirty = true;
        return;
    }
    switch (msx.mapper)
    {
    case MSX_MAPPER_MAJUTSUSHI:
        if (a >= 0x5000 && a < 0x6000)
        {
            audio_catch_up();
            C.dac = v;
        }
        // fall through
    case MSX_MAPPER_KONAMI:
        if (window)
            set_bank(window, v);
        break;
    case MSX_MAPPER_SCC:
        if ((a & 0x1800) == 0x1000)
            set_bank(window, v);
        else if (a >= 0x9800 && a < 0xA000 && (C.cart_bank[2] & 0x3F) == 0x3F)
            scc_write(a & 0xFF, v);
        break;
    case MSX_MAPPER_ASCII8:
        if (window == 1)
            set_bank((a >> 11) & 3, v);
        break;
    case MSX_MAPPER_ASCII16:
        if (window == 1 && !(a & 0x0800))
            set_bank((a >> 12) & 1, v);
        break;
    case MSX_MAPPER_RTYPE:
        if (a >= 0x7000 && a < 0x8000)
            set_bank(1, v);
        break;
    case MSX_MAPPER_CROSS_BLAIM:
        set_bank(0, v);
        break;
    case MSX_MAPPER_HARRY_FOX:
        if (window == 1)
            set_bank((a >> 12) & 1, v);
        break;
    default:
        break;
    }
}

void ARC_HOT scc_mix(scc_t *s, int32_t *mix, int count, int rate)
{
    for (int ch = 0; ch < 5; ch++)
    {
        int volume = s->volume[ch];
        if (!(s->enable & (1 << ch)) || !volume || s->period[ch] < 9) // The chip stops below 9
            continue;
        // A step of the 32 takes period + 1 clocks. count is where in the wave it is, 5.27.
        uint32_t step = ((uint64_t)MSX_CLOCK << 27) / ((uint32_t)rate * (s->period[ch] + 1));
        uint32_t pos = s->count[ch];
        const int8_t *wave = (const int8_t *)s->wave[ch];
        for (int i = 0; i < count; i++, pos += step)
            mix[i] += (wave[pos >> 27] * volume * 7) >> 1; // Five voices at full scale: about 33000
        s->count[ch] = pos;
    }
}
