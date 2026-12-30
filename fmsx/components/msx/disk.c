// Disks: images of 3.5 inch disks (.dsk), read sector by sector.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Every maker's disk ROM starts with the same table of driver entries (what they take and give: the disk ROM source
// that Konamiman publishes with Nextor, drv.mac). Two of those entries become an OUT to a port of our own and a RET,
// so any disk ROM works, at the speed of the card. Programs that talk to the controller themselves find a WD2793 where
// Philips put it, at 7FF8h (Western Digital's data sheet).
#include <stdlib.h>
#include <string.h>
#include "internal.h"

#define C (msx.c)
#define SECTOR 512

void disk_patch_rom(void)
{
    free(msx.disk_rom);
    msx.disk_rom = NULL;
    if (msx.bios_size[MSX_BIOS_DISK] < 0x4000 || !(msx.disk_rom = malloc(0x4000)))
        return;
    memcpy(msx.disk_rom, msx.bios[MSX_BIOS_DISK], 0x4000);
    static const uint8_t entry[3] = {0x10, 0x13, 0x1C}; // DSKIO, DSKCHG, DSKFMT
    for (int i = 0; i < 3; i++)
        if (msx.disk_rom[entry[i]] == 0xC3) // JP
        {
            uint8_t *p = msx.disk_rom + entry[i];
            p[0] = 0xD3, p[1] = 0x2C + i, p[2] = 0xC9;
        }
}

void msx_set_disk(void *file, uint32_t sectors, msx_disk_io_t io)
{
    msx.disk = file, msx.disk_sectors = file ? sectors : 0, msx.disk_io = io;
    C.disk_changed = 1;
}

static bool sector_io(uint32_t n, uint8_t *data, bool write)
{
    return msx.disk && n < msx.disk_sectors && msx.disk_io(msx.disk, n, data, write);
}

// The lower half of the memory shows ROMs while the driver runs. What is meant is the RAM behind them.
static uint8_t *ram_at(uint16_t a) { return msx.ram + C.ram_bank[a >> 14] * 0x4000 + (a & 0x3FFF); }
static uint8_t cpu_get(uint16_t a)
{
    if (a < 0x8000)
        return *ram_at(a);
    const uint8_t *p = msx.cpu.rd[a >> Z80_PAGE_BITS];
    return p ? p[a & ((1 << Z80_PAGE_BITS) - 1)] : msx.cpu.read(a);
}
static void cpu_put(uint16_t a, uint8_t v)
{
    if (a < 0x8000)
    {
        *ram_at(a) = v;
        return;
    }
    uint8_t *p = msx.cpu.wr[a >> Z80_PAGE_BITS];
    if (p)
        p[a & ((1 << Z80_PAGE_BITS) - 1)] = v;
    else
        msx.cpu.write(a, v);
}

void disk_call(int entry)
{
    enum { NOT_READY = 2, NOT_FOUND = 8, OTHER = 12 };
    z80_regs_t *r = &msx.cpu.r;
    int error = -1, drive = r->af.b.h;
    bool write = r->af.b.l & 1;
    if (entry == 2)
        error = OTHER; // Formatting is not offered
    else if (drive || !msx.disk)
        error = NOT_READY;
    else if (entry == 1) // B: 1 the same disk, FFh another, 0 do not know, which makes the caller look for itself
    {
        r->bc.b.h = C.disk_changed ? 0 : 1;
        C.disk_changed = 0;
    }
    else
        for (; r->bc.b.h; r->bc.b.h--, r->de.w++)
        {
            uint8_t data[SECTOR];
            if (write)
                for (int i = 0; i < SECTOR; i++)
                    data[i] = cpu_get(r->hl.w + i);
            if (!sector_io(r->de.w, data, write))
            {
                error = NOT_FOUND;
                break;
            }
            if (!write)
                for (int i = 0; i < SECTOR; i++)
                    cpu_put(r->hl.w + i, data[i]);
            r->hl.w += SECTOR;
        }
    r->af.b.l = (r->af.b.l & ~1) | (error >= 0);
    if (error >= 0)
        r->af.b.h = error;
}

// ---- WD2793 ----

enum { BUSY = 1, DRQ = 2, TRACK0 = 4, NO_RECORD = 0x10, HEAD = 0x20, NOT_READY_BIT = 0x80 };

void fdc_reset(void)
{
    C.fdc_status = C.fdc_track = C.fdc_sector = C.fdc_data = C.fdc_cmd = 0;
    C.fdc_pos = C.fdc_len = 0;
}

static uint32_t fdc_where(void)
{
    int sides = msx.disk_sectors > 720 ? 2 : 1;
    if (C.fdc_side >= sides || !C.fdc_sector || C.fdc_sector > 9)
        return UINT32_MAX;
    return (C.fdc_track * sides + C.fdc_side) * 9 + C.fdc_sector - 1;
}

static void fdc_command(uint8_t v)
{
    bool ready = msx.disk && !C.fdc_drive;
    C.fdc_cmd = v;
    C.fdc_pos = C.fdc_len = 0;
    C.fdc_status = ready ? 0 : NOT_READY_BIT;
    switch (v >> 4)
    {
    case 0x0: C.fdc_track = 0; break;           // Back to the first track
    case 0x1: C.fdc_track = C.fdc_data; break;  // Seek
    case 0x2: case 0x3: case 0x4: case 0x5: case 0x6: case 0x7: // One step: as the last one, in, or out
        if (v & 0x40)
            C.fdc_dir = (v >> 5) & 1;
        if (!C.fdc_dir)
            C.fdc_track++;
        else if (C.fdc_track)
            C.fdc_track--;
        break;
    case 0x8: case 0x9: // Read
        if (!ready || !sector_io(fdc_where(), C.fdc_buf, false))
            C.fdc_status |= NO_RECORD;
        else
            C.fdc_status = BUSY | DRQ, C.fdc_len = SECTOR;
        return;
    case 0xA: case 0xB: // Write
        if (!ready || fdc_where() >= msx.disk_sectors)
            C.fdc_status |= NO_RECORD;
        else
            C.fdc_status = BUSY | DRQ, C.fdc_len = SECTOR;
        return;
    case 0xC: // Which sector is under the head
        if (ready)
        {
            const uint8_t id[6] = {C.fdc_track, C.fdc_side, 1, 2, 0, 0};
            memcpy(C.fdc_buf, id, 6);
            C.fdc_status = BUSY | DRQ, C.fdc_len = 6;
        }
        return;
    case 0xD: // Stop
        break;
    default: // Whole tracks: only for formatting
        C.fdc_status |= NO_RECORD;
        return;
    }
    if (C.fdc_track > 79)
        C.fdc_track = 79;
    C.fdc_status |= HEAD | (C.fdc_track ? 0 : TRACK0);
}

static void fdc_next(void)
{
    if (++C.fdc_pos < C.fdc_len)
        return;
    bool write = (C.fdc_cmd >> 5) == 5, more = (C.fdc_cmd & 0x10) && (C.fdc_cmd >> 6) == 2;
    C.fdc_status = 0;
    C.fdc_pos = C.fdc_len = 0;
    if (write && !sector_io(fdc_where(), C.fdc_buf, true))
        C.fdc_status = NO_RECORD;
    else if (more)
    {
        C.fdc_sector++;
        fdc_command(C.fdc_cmd);
    }
}

uint8_t fdc_read(uint16_t a)
{
    switch (a & 0x3FFF)
    {
    case 0x3FF8: return C.fdc_status;
    case 0x3FF9: return C.fdc_track;
    case 0x3FFA: return C.fdc_sector;
    case 0x3FFB:
        if ((C.fdc_status & DRQ) && (C.fdc_cmd >> 5) != 5)
            C.fdc_data = C.fdc_buf[C.fdc_pos & 511], fdc_next();
        return C.fdc_data;
    case 0x3FFC: return C.fdc_side | 0xFE;
    case 0x3FFD: return C.fdc_drive | 0xFC;
    case 0x3FFF: return 0x3F | ((C.fdc_status & DRQ) ? 0 : 0x80) | ((C.fdc_status & BUSY) ? 0x40 : 0);
    default: return msx.disk_rom ? msx.disk_rom[a & 0x3FFF] : 0xFF;
    }
}

void fdc_write(uint16_t a, uint8_t v)
{
    switch (a & 0x3FFF)
    {
    case 0x3FF8: fdc_command(v); break;
    case 0x3FF9: C.fdc_track = v; break;
    case 0x3FFA: C.fdc_sector = v; break;
    case 0x3FFB:
        C.fdc_data = v;
        if ((C.fdc_status & DRQ) && (C.fdc_cmd >> 5) == 5)
            C.fdc_buf[C.fdc_pos & 511] = v, fdc_next();
        break;
    case 0x3FFC: C.fdc_side = v & 1; break;
    case 0x3FFD: C.fdc_drive = v & 3; break;
    }
}
