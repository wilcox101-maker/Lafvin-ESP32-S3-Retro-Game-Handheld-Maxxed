// Snapshots: SNA and Z80 files.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Layouts: worldofspectrum.org/faq/reference/formats.htm (SNA) and z80format.htm (Z80 versions 1 to 3).
#include <string.h>
#include "internal.h"

#include <strings.h>

#define SNA_48K  49179
#define SNA_128K 131103
#define BANK(n)  (zx.ram + (n) * 0x4000)

static unsigned word(const uint8_t *p) { return p[0] | p[1] << 8; }

zx_file_t zx_file_type(const uint8_t *data, size_t size, const char *extension)
{
    if (size > 10 && !memcmp(data, "ZXTape!\x1A", 8))
        return ZX_FILE_TZX;
    if (!strcasecmp(extension, "sna"))
        return ZX_FILE_SNA;
    if (!strcasecmp(extension, "z80"))
        return ZX_FILE_Z80;
    if (!strcasecmp(extension, "tap"))
        return ZX_FILE_TAP;
    return ZX_FILE_UNKNOWN;
}

int zx_snapshot_model(zx_file_t type, const uint8_t *d, size_t size)
{
    if (type == ZX_FILE_SNA)
        return size == SNA_48K ? ZX_48K : size >= SNA_128K ? ZX_128K : -1;
    if (type != ZX_FILE_Z80 || size < 34)
        return -1;
    if (word(d + 6)) // Version 1
        return ZX_48K;
    unsigned extra = word(d + 30), hardware = d[34];
    if (extra < 23 || size < 32 + extra)
        return -1;
    if (hardware <= 1)
        return ZX_48K;
    if (extra == 23 && hardware == 3) // Version 2 counted differently
        return ZX_128K;
    if (hardware == 3) // 48K with an MGT disk interface
        return ZX_48K;
    // The 128K, +2, +3, +2A and the Pentagon: programs that use only what the 128K has run
    return (hardware >= 4 && hardware <= 9) || hardware == 12 || hardware == 13 ? ZX_128K : -1;
}

static bool load_sna(const uint8_t *d, size_t size, int model)
{
    z80_regs_t *r = &zx.cpu.r;
    int top = model == ZX_128K ? d[49181] & 7 : 0;
    r->i = d[0];
    r->hl2.w = word(d + 1), r->de2.w = word(d + 3), r->bc2.w = word(d + 5), r->af2.w = word(d + 7);
    r->hl.w = word(d + 9), r->de.w = word(d + 11), r->bc.w = word(d + 13);
    r->iy.w = word(d + 15), r->ix.w = word(d + 17);
    r->iff1 = r->iff2 = (d[19] >> 2) & 1;
    r->r = d[20], r->r7 = d[20] & 0x80;
    r->af.w = word(d + 21), r->sp.w = word(d + 23);
    r->im = d[25] & 3;
    zx.c.border = d[26] & 7;
    memcpy(BANK(5), d + 27, 0x4000);
    memcpy(BANK(2), d + 27 + 0x4000, 0x4000);
    memcpy(BANK(top), d + 27 + 0x8000, 0x4000);
    if (model == ZX_128K)
    {
        r->pc.w = word(d + 49179);
        zx.c.paging = d[49181];
        const uint8_t *p = d + 49183;
        for (int bank = 0; bank < 8; bank++)
        {
            if (bank == 5 || bank == 2 || bank == top)
                continue;
            if (p + 0x4000 > d + size)
                return false;
            memcpy(BANK(bank), p, 0x4000);
            p += 0x4000;
        }
        zx_map();
    }
    else // The 48K's was pushed on the stack
    {
        zx_map();
        for (int i = 0; i < 2; i++, r->sp.w++)
            r->pc.w = (r->pc.w >> 8) | zx.cpu.rd[r->sp.w >> 14][r->sp.w & 0x3FFF] << 8;
    }
    return true;
}

// ED ED n v stands for n times v. Returns how much came out
static size_t unpack(uint8_t *out, size_t room, const uint8_t *in, size_t size)
{
    size_t o = 0, i = 0;
    while (i < size && o < room)
    {
        if (i + 3 < size && in[i] == 0xED && in[i + 1] == 0xED)
        {
            size_t n = in[i + 2] < room - o ? in[i + 2] : room - o;
            memset(out + o, in[i + 3], n);
            o += n, i += 4;
        }
        else
            out[o++] = in[i++];
    }
    return o;
}

static bool load_z80(const uint8_t *d, size_t size, int model)
{
    z80_regs_t *r = &zx.cpu.r;
    uint8_t flags = d[12] == 0xFF ? 1 : d[12];
    r->af.b.h = d[0], r->af.b.l = d[1], r->bc.w = word(d + 2), r->hl.w = word(d + 4);
    r->pc.w = word(d + 6), r->sp.w = word(d + 8);
    r->i = d[10], r->r = d[11], r->r7 = (flags & 1) << 7;
    zx.c.border = (flags >> 1) & 7;
    r->de.w = word(d + 13), r->bc2.w = word(d + 15), r->de2.w = word(d + 17), r->hl2.w = word(d + 19);
    r->af2.b.h = d[21], r->af2.b.l = d[22], r->iy.w = word(d + 23), r->ix.w = word(d + 25);
    r->iff1 = d[27] != 0, r->iff2 = d[28] != 0, r->im = d[29] & 3;
    if (r->pc.w)
    {
        // The three banks follow each other in the file but not in our memory: bank 5, 2, 0
        const uint8_t *in = d + 30;
        size_t left = size - 30;
        if (!(flags & 0x20))
        {
            if (left < 0xC000)
                return false;
            memcpy(BANK(5), in, 0x4000), memcpy(BANK(2), in + 0x4000, 0x4000), memcpy(BANK(0), in + 0x8000, 0x4000);
            return true;
        }
        // Banks 5, 6 and 7 lie in a row and a 48K has no other use for the last two
        if (unpack(BANK(5), 0xC000, in, left) != 0xC000)
            return false;
        memcpy(BANK(2), BANK(6), 0x4000), memcpy(BANK(0), BANK(7), 0x4000);
        memset(BANK(6), 0, 0x8000);
        return true;
    }
    r->pc.w = word(d + 32);
    if (model == ZX_128K)
    {
        zx.c.paging = d[35];
        zx.c.ay.latch = d[38] & 15;
        for (int i = 0; i < 16; i++)
        {
            uint8_t latch = zx.c.ay.latch;
            zx.c.ay.latch = i, ay_write(&zx.c.ay, d[39 + i]);
            zx.c.ay.latch = latch;
        }
    }
    zx_map();
    const uint8_t *p = d + 32 + word(d + 30), *end = d + size;
    int found = 0;
    while (end - p >= 3)
    {
        size_t length = word(p);
        int page = p[2], bank = page - 3;
        bool plain = length == 0xFFFF;
        if (plain)
            length = 0x4000;
        p += 3;
        if (length > (size_t)(end - p))
            return false;
        if (model == ZX_48K)
            bank = page == 4 ? 2 : page == 5 ? 0 : page == 8 ? 5 : -1;
        if (bank >= 0 && bank < 8)
        {
            if (plain)
                memcpy(BANK(bank), p, 0x4000);
            else if (unpack(BANK(bank), 0x4000, p, length) != 0x4000)
                return false;
            found++;
        }
        p += length;
    }
    return found > 0;
}

bool zx_snapshot_load(zx_file_t type, const uint8_t *data, size_t size)
{
    int model = zx_snapshot_model(type, data, size);
    if (model < 0 || (model == ZX_128K ? !zx.have_rom[1] || !zx.have_rom[2] : !zx.have_rom[0]))
        return false;
    zx_reset(model);
    bool ok = type == ZX_FILE_SNA ? load_sna(data, size, model) : load_z80(data, size, model);
    if (!ok)
        zx_reset(model);
    return ok;
}
