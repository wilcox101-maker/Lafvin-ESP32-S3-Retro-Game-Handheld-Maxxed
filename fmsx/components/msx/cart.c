// Cartridges: plain ROMs, the memory mappers of the big ones, battery memory, and Konami's sound chip (SCC).
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Mappers from the MSX Wiki's "MegaROM Mappers", the sound chip from BiFi's "Konami SCC Sound Chip".
#include <string.h>
#include "internal.h"

#define C (msx.c)
const char *const msx_mapper_names[MSX_MAPPER_COUNT] = {"Auto", "Plain", "Konami", "Konami SCC", "ASCII 8K", "ASCII 16K", "R-Type"};

static uint32_t bank_mask(int bank_size) // Banks, rounded up to a power of two, less one
{
    uint32_t n = 1;
    while (n * bank_size < msx.cart_size)
        n <<= 1;
    return n - 1;
}

// A program for a mapper switches banks with LD (address),A. Count which addresses it uses.
static msx_mapper_t detect(void)
{
    const uint8_t *p = msx.cart;
    size_t size = msx.cart_size;
    bool low = size > 0 && p[0] == 'A' && p[1] == 'B', high = size > 0x4001 && p[0x4000] == 'A' && p[0x4001] == 'B';
    if (size <= 0xC000 || (size <= 0x10000 && (high || !low)))
        return MSX_MAPPER_PLAIN;
    int konami = 0, scc = 0, ascii8 = 0, ascii16 = 0;
    for (size_t i = 0; i + 2 < size; i++)
    {
        if (p[i] != 0x32)
            continue;
        switch (p[i + 1] | (p[i + 2] << 8))
        {
        case 0x5000: case 0x9000: case 0xB000: scc++; break;
        case 0x4000: case 0x8000: case 0xA000: konami++; break;
        case 0x6800: case 0x7800: ascii8++; break;
        case 0x6000: konami++, ascii8++, ascii16++; break;
        case 0x7000: scc++, ascii8++, ascii16++; break;
        case 0x77FF: case 0x7FFF: ascii16++; break;
        }
    }
    msx_mapper_t best = MSX_MAPPER_ASCII16;
    int most = ascii16;
    if (ascii8 > most) best = MSX_MAPPER_ASCII8, most = ascii8;
    if (scc > most) best = MSX_MAPPER_SCC, most = scc;
    if (konami > most) best = MSX_MAPPER_KONAMI, most = konami;
    if (!most)
        best = size == 0x10000 ? MSX_MAPPER_PLAIN : MSX_MAPPER_SCC;
    if (best == MSX_MAPPER_ASCII16 && size == 0x60000) // The only one of this size
        best = MSX_MAPPER_RTYPE;
    return best;
}

void msx_set_cart(const uint8_t *data, size_t size, msx_mapper_t mapper)
{
    msx.cart = data, msx.cart_size = data ? size : 0;
    msx.mapper = mapper != MSX_MAPPER_AUTO ? mapper : detect();
    msx.sram_used = msx.sram_dirty = false;
}

msx_mapper_t msx_cart_mapper(void) { return msx.mapper; }

uint8_t *msx_sram(size_t *size)
{
    *size = SRAM_SIZE;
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
        C.cart_bank[i] = msx.mapper == MSX_MAPPER_KONAMI || msx.mapper == MSX_MAPPER_SCC ? i : 0;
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
    size_t size = msx.cart_size;
    const uint8_t *p = msx.cart;
    int at = window * 0x2000;
    if (size <= 0x4000)
    {
        // A program in BASIC, or one that starts there, belongs at 8000h; the others show up twice, as on the real boards
        int start = p[2] | (p[3] << 8), text = p[8] | (p[9] << 8);
        bool upper = p[0] == 'A' && p[1] == 'B' && ((!start && text >= 0x8000) || (start >= 0x8000 && start < 0xC000));
        if (at < 0x4000 || at >= 0xC000 || (upper && at < 0x8000))
            return NULL;
        return piece(size <= 0x2000 ? 0 : at & 0x2000);
    }
    if (size > 0x8000 || !(p[0] == 'A' && p[1] == 'B')) // From address 0 on, the start-up mark at 4000h
        if (size > 0xC000 || (size > 0x4001 && p[0x4000] == 'A' && p[0x4001] == 'B'))
            return piece(at);
    return at < 0x4000 ? NULL : piece(at - 0x4000);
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
            default:
                bank &= bank_mask(0x2000);
            }
            if (is_sram(window))
            {
                uint8_t *ram = msx.sram;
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
    if (msx.mapper == MSX_MAPPER_ASCII16 || msx.mapper == MSX_MAPPER_RTYPE)
        i *= 2;
    if (((C.slots >> (i < 2 ? 2 : 4)) & 3) == 1) // Shown at this moment?
        cart_map(i < 2 ? 1 : 2);
}

void cart_write(uint16_t a, uint8_t v)
{
    if (a < 0x4000 || a >= 0xC000)
        return;
    int window = (a - 0x4000) >> 13;
    if (window >= 2 && is_sram(window))
    {
        msx.sram[a & (msx.mapper == MSX_MAPPER_ASCII16 ? 0x7FF : 0x1FFF)] = v;
        msx.sram_dirty = true;
        return;
    }
    switch (msx.mapper)
    {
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
