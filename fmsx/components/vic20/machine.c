// The VIC-20 around its chips: memory, ports, keyboard, cartridges, starting programs, save states.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "internal.h"

vic_t vic;
#define C vic.c

// ---- Memory ----

static uint8_t *nothing; // 1 KB of FFh: what the video chip finds where it has no memory

void map_memory(void)
{
    for (int i = 0; i < 64; i++)
        vic.rd[i] = NULL, vic.wr[i] = NULL;
    for (int i = 0; i < 48; i++)
    {
        int block = i >> 3;
        bool ram = i == 0 || (i >= 4 && i < 8) || (i < 4 && (C.ram & VIC_RAM_3K)) || (block >= 1 && block <= 3 && (C.ram >> block & 1));
        bool cart = C.cart >> block & 1;
        if (ram || cart)
            vic.rd[i] = vic.mem + i * 1024;
        if (ram && !cart)
            vic.wr[i] = vic.mem + i * 1024;
    }
    vic.wr[0x9400 >> 10] = vic.mem + 0x9400; // Colours: four bits each, so reading them needs a look
    for (int i = 0; i < 8; i++)
    {
        vic.rd[48 + i] = vic.rom[VIC_ROM_BASIC] ? vic.rom[VIC_ROM_BASIC] + i * 1024 : nothing;
        vic.rd[56 + i] = vic.rom[VIC_ROM_KERNAL] ? vic.rom[VIC_ROM_KERNAL] + i * 1024 : nothing;
    }
    for (int i = 0; i < 16; i++)
        vic.seen[i] = nothing;
    for (int i = 0; i < 4; i++)
    {
        const uint8_t *letters = vic.rom[VIC_ROM_CHARS] ? vic.rom[VIC_ROM_CHARS] + i * 1024 : nothing;
        vic.rd[32 + i] = vic.seen[i] = letters;
        vic.seen[12 + i] = vic.mem + 0x1000 + i * 1024;
    }
    vic.seen[8] = vic.mem;
    vic.seen[5] = vic.mem + 0x9400;
}

void find_event(void)
{
    int32_t a = via_next(&C.via[0]), b = via_next(&C.via[1]);
    vic.event = a < b ? a : b;
    if (C.tape.moving && C.tape.edge < vic.event)
        vic.event = C.tape.edge;
    if (vic.pixels) // The end of the line being drawn
    {
        int32_t line = (vic.drawn / vic.line_cycles + 1) * vic.line_cycles;
        if (line < vic.event)
            vic.event = line;
    }
}

void run_events(void)
{
    int cycle = C.now - 1;
    if (vic.pixels && cycle >= (vic.drawn / vic.line_cycles + 1) * vic.line_cycles)
        video_until(cycle / vic.line_cycles * vic.line_cycles);
    tape_until(cycle);
    via_catch_up(&C.via[0], cycle), via_catch_up(&C.via[1], cycle);
    find_event();
}

// ---- Ports ----

static uint8_t via1_a(void)
{
    uint8_t v = 0xFF;
    v &= ~((C.joystick & VIC_JOY_UP ? 4 : 0) | (C.joystick & VIC_JOY_DOWN ? 8 : 0) | (C.joystick & VIC_JOY_LEFT ? 16 : 0) |
           (C.joystick & VIC_JOY_FIRE ? 32 : 0));
    if (vic.tape) // PLAY is down
        v &= ~0x40;
    return v;
}

static uint8_t rows(uint8_t columns) // Port A when these columns are pulled down
{
    uint8_t v = 0xFF;
    for (int i = 0; i < 8; i++)
        if (!(columns >> i & 1))
            v &= ~C.keys[i];
    return v;
}

static uint8_t columns(uint8_t pulled) // The other way round
{
    uint8_t v = 0xFF;
    for (int i = 0; i < 8; i++)
        if (C.keys[i] & ~pulled)
            v &= ~(1 << i);
    return C.joystick & VIC_JOY_RIGHT ? v & 0x7F : v;
}

uint8_t io_read(uint16_t a)
{
    if (a >= 0x9400 && a < 0x9800)
        return (vic.mem[a] & 15) | (a >> 8 & 0xF0);
    if (a >= 0x9100 && a < 0x9400)
    {
        uint8_t v = 0xFF;
        via_t *one = &C.via[0], *two = &C.via[1];
        if (a & 0x10)
            v &= via_read(one, a & 15, via1_a(), 0xFF);
        if (a & 0x20)
            v &= via_read(two, a & 15, rows(two->orb | ~two->ddrb), columns(two->ora | ~two->ddra));
        return a & 0x30 ? v : a >> 8;
    }
    if (a >= 0x9000 && a < 0x9100)
    {
        int line = (C.now - 1) / vic.line_cycles;
        switch (a & 15)
        {
        case 3: return (C.video.regs[3] & 0x7F) | (line & 1) << 7;
        case 4: return line >> 1;
        case 6: case 7: return 0;
        case 8: case 9: return 0xFF; // No paddles
        default: return C.video.regs[a & 15];
        }
    }
    return a >> 8; // Nobody answers: the last byte that was on the bus
}

void io_write(uint16_t a, uint8_t v)
{
    int cycle = C.now - 1;
    if (a >= 0x9100 && a < 0x9400)
    {
        if (a & 0x10)
        {
            via_write(&C.via[0], a & 15, v);
            if ((a & 15) == 12)
                tape_motor(!(v & 2), cycle), find_event();
        }
        if (a & 0x20)
            via_write(&C.via[1], a & 15, v);
    }
    else if (a >= 0x9000 && a < 0x9100)
    {
        int reg = a & 15;
        if (reg >= 10 && reg <= 14)
            sound_until(cycle);
        if (reg < 10 || reg > 13)
            video_until(cycle);
        C.video.regs[reg] = v;
    }
}

// ---- The KERNAL's serial routines, answered by disk.c ----

// Places and first bytes of the KERNAL's routines, from VICE's list (vic20.c); each ends at EEB2h
static const struct {uint16_t at; uint8_t bytes[3];} traps[] = {
    {0xEE2E, {0x20, 0xA0, 0xE4}}, {0xEE40, {0x20, 0x8D, 0xEF}}, {0xEE49, {0x78, 0x20, 0xA0}},
    {0xEF19, {0x78, 0xA9, 0x00}}, {0xE4B2, {0xAD, 0x1F, 0x91}},
};

uint8_t trap_original(uint16_t a)
{
    const uint8_t *p = vic.rd[a >> 10];
    uint8_t v = p ? p[a & 0x3FF] : 2;
    for (size_t i = 0; v == 2 && a >= 0xE000 && i < sizeof(traps) / sizeof(*traps); i++)
        if (a == traps[i].at)
            return traps[i].bytes[0];
    return v;
}

bool rom_trap(uint16_t a)
{
    uint8_t sent = vic.mem[0x95];
    if ((a == traps[0].at || a == traps[1].at) && ((sent & 0xE0) == 0x20 || (sent & 0xE0) == 0x40) && (sent & 31) != 31)
        C.drive.device = sent & 31;
    if (C.drive.device != 8 || !vic.disk)
        return false;
    if (a == traps[0].at || a == traps[1].at)
        drive_attention(sent);
    else if (a == traps[2].at)
        drive_send(sent);
    else
    {
        C.a = a == traps[3].at ? vic.mem[0xA4] = drive_receive() : 1;
        C.p = (C.p & ~0x82) | (C.a & 0x80) | (C.a ? 0 : 2);
    }
    C.p &= ~(1 | 4); // Carry clear: no fault. Interrupts on
    C.pc = 0xEEB2;
    C.now += 20;
    return true;
}

// ---- Keys ----

int vic_key_of(char c)
{
    static const char keys[8][9] = {
        "13579+\\\1", "_WRYIP*\1", "\1ADGJL;\1", "\1\1XVN,/\1", " ZCBM.\1\1", "\1SFHK:=\1", "QETUO@^\1", "24680-\1\1"};
    for (int column = 0; column < 8; column++)
        for (int row = 0; row < 8; row++)
            if (keys[column][row] == c && c != 1)
                return VIC_KEY(column, row);
    return -1;
}

void vic_keys_release(void) { memset(C.keys, 0, sizeof(C.keys)); C.restore = 0; }
void vic_key(int key, bool down)
{
    if (key == VIC_KEY_RESTORE)
        C.restore = down;
    else if (key >= 0 && key < 64)
        C.keys[key >> 3] = down ? C.keys[key >> 3] | 1 << (key & 7) : C.keys[key >> 3] & ~(1 << (key & 7));
}
void vic_joystick(int buttons) { C.joystick = buttons & 31; }

// ---- Programs ----

static unsigned word(const uint8_t *p) { return p[0] | p[1] << 8; }

static int cart_address(const uint8_t *d, size_t size, const char *extension, size_t *skip)
{
    static const struct {const char *name; uint16_t at;} blocks[] = {
        {"20", 0x2000}, {"40", 0x4000}, {"60", 0x6000}, {"70", 0x7000}, {"a0", 0xA000}, {"b0", 0xB000}};
    *skip = size % 1024 == 2 ? 2 : 0;
    for (size_t i = 0; i < sizeof(blocks) / sizeof(*blocks); i++)
        if (!strcasecmp(extension, blocks[i].name))
            return blocks[i].at;
    if (size >= 11 && !memcmp(d + 6, "A0\xC3\xC2\xCD", 5))
        return *skip = 2, 0xA000;
    if (size >= 9 && size <= 0x2000 && !memcmp(d + 4, "A0\xC3\xC2\xCD", 5))
        return *skip = 0, 0xA000;
    if (*skip == 2 && size >= 2050)
        for (size_t i = 0; i < sizeof(blocks) / sizeof(*blocks); i++)
            if (word(d) == blocks[i].at)
                return blocks[i].at;
    return -1;
}

vic_file_t vic_file_type(const uint8_t *data, size_t size, const char *extension)
{
    size_t skip;
    if (size > 20 && !memcmp(data, "C64-TAPE-RAW", 12))
        return VIC_FILE_TAP;
    if (size > 96 && !memcmp(data, "C64", 3) && !strcasecmp(extension, "t64"))
        return VIC_FILE_T64;
    if (!strcasecmp(extension, "d64"))
        return VIC_FILE_D64;
    if (cart_address(data, size, extension, &skip) >= 0)
        return VIC_FILE_CART;
    return !strcasecmp(extension, "prg") && size > 2 ? VIC_FILE_PRG : VIC_FILE_UNKNOWN;
}

int vic_file_ram(vic_file_t type, const uint8_t *data, size_t size)
{
    uint8_t *program = NULL;
    unsigned at = 0;
    if (type == VIC_FILE_PRG && size > 2)
        at = word(data);
    else if (type == VIC_FILE_T64 && size > 96)
        at = word(data + 66);
    else if (type == VIC_FILE_D64 && (program = malloc(0x8002)))
    {
        if (disk_first(data, size, program, 0x8002) > 2)
            at = word(program);
        free(program);
    }
    else if (type == VIC_FILE_CART)
        return 0;
    // Where BASIC starts tells: 1001h without more memory, 0401h with 3 KB, 1201h with 8 KB and up. Programs saved with
    // a monitor may begin one place earlier, with the zero that has to stand there
    at |= 1;
    return at == 0x1001 ? 0 : at == 0x0401 ? VIC_RAM_3K : at == 0x1201 ? VIC_RAM_24K : -1;
}

bool vic_insert_cart(const uint8_t *data, size_t size, const char *extension)
{
    size_t skip;
    int at = cart_address(data, size, extension, &skip);
    if (at < 0 || size <= skip)
        return false;
    size -= skip, data += skip;
    size_t room = at < 0x8000 ? 0x8000 - at : 0xC000 - at;
    if (size > room)
        return false;
    for (int block = at >> 13; block <= (int)(at + size - 1) >> 13; block++)
    {
        if (!(C.cart >> block & 1))
            memset(vic.mem + block * 0x2000, 0xFF, 0x2000);
        C.cart |= 1 << block;
    }
    memcpy(vic.mem + at, data, size);
    map_memory();
    int now = C.now;
    cpu_reset();
    C.now = now;
    return true;
}

bool vic_start_program(vic_file_t type, const uint8_t *data, size_t size)
{
    unsigned at, length;
    const uint8_t *from;
    if (type == VIC_FILE_T64) // The first file in it
    {
        unsigned offset = size > 96 ? word(data + 72) | word(data + 74) << 16 : 0;
        at = size > 96 ? word(data + 66) : 0, length = size > 96 ? (uint16_t)(word(data + 68) - at) : 0;
        if (offset < 64 || offset >= size)
            return false;
        if (length > size - offset || !length)
            length = size - offset; // Many of these files give a wrong end
        from = data + offset;
    }
    else if (type == VIC_FILE_PRG && size > 2)
        at = word(data), length = size - 2, from = data + 2;
    else
        return false;
    if (at < 0x200 || at + length > 0x8000)
        return false;
    uint8_t *copy = malloc(length + 2);
    if (!copy)
        return false;
    copy[0] = at, copy[1] = at >> 8;
    memcpy(copy + 2, from, length);
    free(vic.program);
    vic.program = copy, vic.program_size = length + 2;
    C.starting = 1;
    return true;
}

static void type_text(const char *text) // Into the KERNAL's buffer of keys pressed
{
    int n = strlen(text);
    memcpy(vic.mem + 0x277, text, n);
    vic.mem[0xC6] = n;
}

static void start_step(void)
{
    // BASIC waits for a line when the cursor blinks (CCh is 0), no key is in the buffer and READY. stands above the
    // cursor's line, whose place is in D1h: the same signs that VICE waits for
    static const uint8_t ready[] = {18, 5, 1, 4, 25, '.'};
    unsigned above = word(vic.mem + 0xD1) - 22;
    if (!C.starting || vic.mem[0xCC] || vic.mem[0xC6] || above > 0x8000 - sizeof(ready) || memcmp(vic.mem + above, ready, sizeof(ready)))
        return;
    if (C.starting == 2)
        type_text("LOAD\rRUN\r");
    else if (vic.program)
    {
        unsigned at = word(vic.program), basic = word(vic.mem + 0x2B);
        bool early = !(at & 1), is_basic = (at | 1) == 0x1001 || (at | 1) == 0x0401 || (at | 1) == 0x1201;
        if (is_basic) // BASIC programs go where BASIC is, as LOAD does it
            at = basic - early;
        unsigned end = at + vic.program_size - 2;
        if (end > 0x8000)
            end = 0x8000;
        for (unsigned i = at; i < end; i++)
            if (vic.wr[i >> 10])
                vic.mem[i] = vic.program[2 + i - at];
        if (is_basic || at == basic)
        {
            for (unsigned line = basic; line + 4 < end && word(vic.mem + line);) // Each line starts with the next one's place
            {
                unsigned next = line + 4;
                while (next < end && vic.mem[next])
                    next++;
                next++;
                vic.mem[line] = next, vic.mem[line + 1] = next >> 8;
                line = next;
            }
            for (int i = 0x2D; i < 0x33; i += 2) // Where the program ends and its variables start
                vic.mem[i] = end, vic.mem[i + 1] = end >> 8;
            type_text("RUN\r");
        }
        else
        {
            char text[12];
            snprintf(text, sizeof(text), "SYS%u\r", at);
            type_text(text);
        }
        vic.mem[0xAE] = end, vic.mem[0xAF] = end >> 8;
        if (vic.disk)
            vic.mem[0xBA] = 8; // The device last used, from which many programs load their next part
        free(vic.program), vic.program = NULL;
    }
    C.starting = 0;
}

bool vic_starting(void) { return C.starting != 0; }

// ---- Running ----

static void set_standard(int standard)
{
    C.standard = standard;
    vic.line_cycles = standard == VIC_NTSC ? 65 : 71;
    vic.lines = standard == VIC_NTSC ? 261 : 312;
    vic.left = standard == VIC_NTSC ? 0 : 28; // The KERNAL's picture is then near the middle; multiples of 4
    video_window(true);
}

void vic_run_frame(uint8_t *pixels)
{
    int frame = vic.line_cycles * vic.lines;
    vic.pixels = pixels;
    video_frame();
    start_step();
    via_ca1(&C.via[0], !C.restore, C.now);
    find_event();
    cpu_run(frame);
    run_events();
    video_until(frame);
    sound_until(frame);
    C.now -= frame, C.nmi_from -= frame, vic.heard -= frame;
    C.tape.edge -= C.tape.moving ? frame : 0;
    for (int i = 0; i < 2; i++)
    {
        via_t *v = &C.via[i];
        v->t1_start -= frame, v->t2_start -= frame;
        v->irq_from = v->irq_from < 0 ? -1000 : v->irq_from - frame;
        if (!v->t2_armed && v->t2_start < -0x10000)
            v->t2_start += 0x10000; // It counts on, but nobody waits for it
    }
    video_window(false);
    vic.pixels = NULL;
}

int vic_frame_rate(void) { return C.standard == VIC_NTSC ? 60 : 50; }
int vic_standard(void) { return C.standard; }
int vic_ram(void) { return C.ram; }
const uint8_t *vic_font(void) { return vic.rom[VIC_ROM_CHARS]; }

void vic_reset(int standard, int ram)
{
    tape_t tape = C.tape;
    memset(&C, 0, sizeof(C));
    memset(vic.mem, 0, 0x10000);
    C.tape.at = vic.tape ? 20 : tape.at;
    C.ram = ram;
    C.video.noise = 0xFFFF;
    set_standard(standard);
    via_reset(&C.via[0]), via_reset(&C.via[1]);
    drive_reset();
    map_memory();
    cpu_reset();
    vic.heard = 0, vic.fraction = vic.weight = vic.sum = 0;
    free(vic.program), vic.program = NULL;
    find_event();
}

bool vic_set_rom(int which, const uint8_t *data, size_t size)
{
    size_t want = which == VIC_ROM_CHARS ? 0x1000 : 0x2000;
    if (size != want || (!vic.rom[which] && !(vic.rom[which] = malloc(want))))
        return false;
    uint8_t *rom = memcpy(vic.rom[which], data, want);
    for (size_t i = 0; which == VIC_ROM_KERNAL && i < sizeof(traps) / sizeof(*traps); i++)
        if (!memcmp(rom + traps[i].at - 0xE000, traps[i].bytes, 3))
            rom[traps[i].at - 0xE000] = 2;
    map_memory();
    return true;
}

bool vic_have_roms(void) { return vic.rom[0] && vic.rom[1] && vic.rom[2]; }

int vic_rom_standard(void) // The KERNAL holds the video chip's first settings: where the picture starts, 22 columns, 23 rows
{
    const uint8_t *k = vic.rom[VIC_ROM_KERNAL];
    for (int i = 0; k && i < 0x1FF0; i++)
        if ((k[i + 2] & 0x7F) == 22 && (k[i + 3] & 0x7F) == 46)
        {
            if (k[i] == 5 && k[i + 1] == 25)
                return VIC_NTSC;
            if (k[i] == 12 && k[i + 1] == 38)
                return VIC_PAL;
        }
    return VIC_PAL;
}

bool vic_init(int sample_rate)
{
    memset(&vic, 0, sizeof(vic));
    vic.rate = sample_rate;
    vic.mix_max = sample_rate / 50 * 2;
    vic.mem = malloc(0x10000), vic.mix = malloc(vic.mix_max * sizeof(*vic.mix)), vic.volts = malloc(436 * sizeof(*vic.volts));
    nothing = malloc(1024);
    if (!vic.mem || !vic.mix || !vic.volts || !nothing)
        return false;
    memset(nothing, 0xFF, 1024);
    sound_init();
    vic_reset(VIC_PAL, 0);
    return true;
}

void vic_free(void)
{
    free(vic.mem), free(vic.mix), free(vic.volts), free(vic.program), free(vic.disk), free(vic.tape), free(vic.listing), free(nothing);
    for (int i = 0; i < VIC_ROM_COUNT; i++)
        free(vic.rom[i]);
    memset(&vic, 0, sizeof(vic)), nothing = NULL;
}

// ---- Save states ----

#define STATE_MAGIC 0x31303256 // "V201": the last digit goes up when a structure in here changes
typedef struct {uint32_t magic, size, tape_size, disk_size; core_t core;} state_t;

size_t vic_state_size(void) { return sizeof(state_t) + 0x10000; }

void vic_state_save(uint8_t *out)
{
    static state_t s; // Not on the stack: it is small
    memset(&s, 0, sizeof(s));
    s.magic = STATE_MAGIC, s.size = vic_state_size(), s.tape_size = vic.tape_size, s.disk_size = vic.disk_size;
    s.core = C;
    memcpy(out, &s, sizeof(s));
    memcpy(out + sizeof(s), vic.mem, 0x10000);
}

static bool state_ok(const state_t *s)
{
    const core_t *c = &s->core;
    if (c->standard > VIC_NTSC || c->starting > 2 || c->now < 0 || c->now > 1000 || !drive_state_ok(&c->drive) || c->tape.moving > 1 ||
        c->tape.edge < -100000000 || c->tape.edge > 100000000)
        return false;
    for (int i = 0; i < 2; i++)
        if (c->via[i].t1_start < -200000 || c->via[i].t1_start > 200000 || c->via[i].t2_start < -200000 || c->via[i].t2_start > 200000)
            return false;
    for (int i = 0; i < 4; i++)
        if (c->video.left[i] < 0 || c->video.left[i] > 4096)
            return false;
    return true;
}

bool vic_state_load(const uint8_t *in, size_t size)
{
    static state_t s;
    if (size != vic_state_size())
        return false;
    memcpy(&s, in, sizeof(s));
    if (s.magic != STATE_MAGIC || s.size != size || !state_ok(&s))
        return false;
    C = s.core;
    memcpy(vic.mem, in + sizeof(s), 0x10000);
    if (s.tape_size != vic.tape_size || !vic.tape) // Another tape, or none
        C.tape.at = 20, C.tape.moving = 0, C.tape.edge = 0;
    if (s.disk_size != vic.disk_size)
        drive_reset();
    if (C.starting == 1 && !vic.program)
        C.starting = 0;
    set_standard(C.standard);
    map_memory();
    vic.heard = C.now, vic.fraction = vic.weight = vic.sum = 0, vic.mixed = 0;
    find_event();
    return true;
}
