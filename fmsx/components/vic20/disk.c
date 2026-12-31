// A disk drive as the KERNAL's serial routines see it: files and the directory of a .d64, for reading.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// There is no 1541 in here. The KERNAL's own routines for the serial bus are trapped (machine.c), the way VICE's
// virtual drives work, so programs that talk to the drive's processor by themselves cannot load.
#include <stdlib.h>
#include <string.h>
#include "internal.h"

#define D vic.c.drive
#define UNIT 8
enum {CLOSED, FILE_OPEN, LISTING, COMMAND};

static int sector_at(int track, int sector) // Place in the file, or -1
{
    if (track < 1 || track > 40)
        return -1;
    int count = track < 18 ? 21 : track < 25 ? 19 : track < 31 ? 18 : 17;
    int before = track < 18 ? (track - 1) * 21 : track < 25 ? 357 + (track - 18) * 19 : track < 31 ? 490 + (track - 25) * 18 : 598 + (track - 31) * 17;
    return sector < count ? (before + sector) * 256 : -1;
}

static const uint8_t *sector(const uint8_t *d, size_t size, int track, int s)
{
    int at = sector_at(track, s);
    return at >= 0 && (size_t)at + 256 <= size ? d + at : NULL;
}

// Goes through the directory: the entry after `index` files, or NULL
static const uint8_t *entry(const uint8_t *d, size_t size, int index)
{
    int track = 18, s = 1;
    for (int guard = 0; guard < 19 && track; guard++)
    {
        const uint8_t *p = sector(d, size, track, s);
        if (!p)
            return NULL;
        for (int i = 0; i < 8; i++)
            if (p[i * 32 + 2] && index-- == 0)
                return p + i * 32;
        track = p[0], s = p[1];
    }
    return NULL;
}

int disk_first(const uint8_t *d, size_t size, uint8_t *out, size_t room)
{
    const uint8_t *e;
    for (int i = 0; (e = entry(d, size, i)); i++)
    {
        if ((e[2] & 7) != 2)
            continue;
        size_t length = 0;
        int track = e[3], s = e[4];
        for (int guard = 0; guard < 800 && track; guard++)
        {
            const uint8_t *p = sector(d, size, track, s);
            if (!p)
                return 0;
            size_t n = p[0] ? 254 : p[1] > 1 ? p[1] - 1 : 0;
            if (n > room - length)
                n = room - length;
            memcpy(out + length, p + 2, n), length += n;
            track = p[0], s = p[1];
        }
        return length;
    }
    return 0;
}

// LOAD"$": a BASIC program whose lines are the files
void disk_list(void)
{
    static const char types[8][4] = {"DEL", "SEQ", "PRG", "USR", "REL", "???", "???", "???"};
    uint8_t *o = vic.listing;
    const uint8_t *e, *head = sector(vic.disk, vic.disk_size, 18, 0);
    if (!o || !head)
        return;
    #define PUT(v) (*o++ = (v))
    PUT(1), PUT(0x10), PUT(1), PUT(1), PUT(0), PUT(0), PUT(0x12), PUT('"');
    for (int i = 0; i < 16; i++) PUT(head[0x90 + i] == 0xA0 ? ' ' : head[0x90 + i]);
    PUT('"'), PUT(' '), PUT(head[0xA2]), PUT(head[0xA3]), PUT(0);
    for (int i = 0; i < 144 && (e = entry(vic.disk, vic.disk_size, i)); i++)
    {
        int blocks = e[30] | e[31] << 8, length = 0;
        PUT(1), PUT(1), PUT(e[30]), PUT(e[31]);
        for (int n = blocks; n < 1000; n = n ? n * 10 : 10) PUT(' ');
        PUT('"');
        while (length < 16 && e[5 + length] != 0xA0) PUT(e[5 + length]), length++;
        PUT('"');
        for (; length < 17; length++) PUT(' ');
        for (int k = 0; k < 3; k++) PUT(types[e[2] & 7][k]);
        PUT(0);
    }
    PUT(0), PUT(0);
    vic.listing_size = o - vic.listing;
}

static void set_status(const char *text)
{
    strcpy((char *)D.status, text);
    D.status_length = strlen(text), D.status_at = 0;
}

void drive_reset(void)
{
    memset(&D, 0, sizeof(D));
    set_status("73,CBM DOS V2.6 1541,00,00\r");
}

static bool matches(const uint8_t *name, int length, const uint8_t *file)
{
    for (int i = 0; i < length; i++)
    {
        if (name[i] == '*')
            return true;
        if (i >= 16 || file[i] == 0xA0 || (name[i] != file[i] && name[i] != '?'))
            return false;
    }
    return length == 16 || file[length] == 0xA0;
}

static void begin_sector(channel_t *c, int track, int s)
{
    int at = sector_at(track, s);
    if (at < 0 || (size_t)at + 256 > vic.disk_size)
    {
        c->at = c->end = 0;
        return;
    }
    const uint8_t *p = vic.disk + at;
    c->at = at + 2;
    c->end = at + (p[0] ? 256 : p[1] + 1);
    if (c->end < c->at)
        c->end = c->at;
}

static void open_file(channel_t *c, int secondary)
{
    c->kind = CLOSED;
    const uint8_t *name = c->name;
    int length = c->name_length;
    if (secondary == 15)
    {
        c->kind = COMMAND;
        if (length)
            set_status("00, OK,00,00\r");
        return;
    }
    if (!length || !vic.disk)
        return;
    if (name[0] == '$')
    {
        c->kind = LISTING, c->at = 0, c->end = vic.listing_size;
        return;
    }
    for (int i = 0; i < length; i++) // "0:NAME,P,R"
    {
        if (name[i] == ':')
            name += i + 1, length -= i + 1, i = -1;
        else if (name[i] == ',')
        {
            if (i + 3 < length + 1 && name[length - 1] == 'W')
                return set_status("26,WRITE PROTECT ON,00,00\r");
            length = i;
        }
    }
    const uint8_t *e;
    for (int i = 0; (e = entry(vic.disk, vic.disk_size, i)); i++)
    {
        if (!(e[2] & 7) || !matches(name, length, e + 5))
            continue;
        c->kind = FILE_OPEN;
        begin_sector(c, e[3], e[4]);
        set_status("00, OK,00,00\r");
        return;
    }
    set_status("62, FILE NOT FOUND,00,00\r");
}

void drive_attention(uint8_t v)
{
    channel_t *c = &D.channel[D.secondary & 15];
    if (v == 0x3F) // UNLISTEN
    {
        if (D.opening || (D.secondary == 15 && c->name_length))
            open_file(c, D.secondary);
        if (D.secondary == 15)
            c->name_length = 0;
        D.opening = 0;
        return;
    }
    if (v == 0x5F)
        return;
    switch (v & 0xF0)
    {
    case 0x60: D.secondary = v & 15; break;
    case 0xE0: D.channel[v & 15].kind = CLOSED; break;
    case 0xF0:
        D.secondary = v & 15, D.opening = 1;
        D.channel[v & 15].name_length = 0;
        break;
    }
}

void drive_send(uint8_t v)
{
    channel_t *c = &D.channel[D.secondary & 15];
    if ((D.opening || D.secondary == 15) && c->name_length < sizeof(c->name) && v != '\r')
        c->name[c->name_length++] = v;
}

#define ST vic.mem[0x90] // The KERNAL's status: 40h for the last byte, 02h for no byte at all
uint8_t drive_receive(void)
{
    channel_t *c = &D.channel[D.secondary & 15];
    if (D.secondary == 15)
    {
        uint8_t v = D.status[D.status_at++];
        if (D.status_at >= D.status_length)
            ST |= 0x40, set_status("00, OK,00,00\r");
        return v;
    }
    const uint8_t *from = c->kind == LISTING ? vic.listing : vic.disk;
    size_t size = c->kind == LISTING ? vic.listing_size : vic.disk_size;
    if (c->kind == CLOSED || !from || c->at >= c->end || c->at >= size)
    {
        ST |= 0x42;
        return 0x0D;
    }
    uint8_t v = from[c->at++];
    if (c->at < c->end)
        return v;
    const uint8_t *p = c->kind == FILE_OPEN ? vic.disk + ((c->at - 1) & ~0xFFu) : NULL;
    if (p && p[0])
        begin_sector(c, p[0], p[1]);
    else
        ST |= 0x40;
    return v;
}

bool drive_state_ok(const drive_t *d)
{
    for (int i = 0; i < 16; i++)
        if (d->channel[i].kind > COMMAND || d->channel[i].name_length > sizeof(d->channel[i].name))
            return false;
    return d->status_at < sizeof(d->status) && d->status_length <= sizeof(d->status) && d->secondary < 16;
}

bool vic_insert_disk(uint8_t *data, size_t size)
{
    if (size < 174848)
        return false;
    uint8_t *listing = vic.listing ? vic.listing : malloc(6000);
    if (!listing)
        return false;
    free(vic.disk);
    vic.listing = listing, vic.disk = data, vic.disk_size = size & ~0xFFu; // Some files have error codes behind the sectors
    disk_list();
    return true;
}

bool vic_start_disk(void)
{
    uint8_t *program = malloc(0x8002);
    int size = program && vic.disk ? disk_first(vic.disk, vic.disk_size, program, 0x8002) : 0;
    bool ok = size > 2 && vic_start_program(VIC_FILE_PRG, program, size);
    free(program);
    vic.mem[0xBA] = 8; // The device last used, which many programs ask for
    return ok;
}
#undef D
