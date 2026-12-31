// Tapes: TAP and TZX.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// Block layouts and timings: the TZX format's specification 1.20 (worldofspectrum.net/TZXformat.html). A TAP file is
// treated as a TZX file of nothing but standard blocks.
#include <stdlib.h>
#include <string.h>
#include "internal.h"

#define T zx.c.tape
#define MS 3500 // T-states: the format counts all its times at 3.5 MHz

enum {BEGIN, PILOT, SYNC1, SYNC2, DATA, PAUSE, SILENCE, PULSES, DIRECT};

static uint32_t byte_at(uint32_t o) { return o < zx.tape_size ? zx.tape_data[o] : 0; }
static uint32_t word_at(uint32_t o) { return byte_at(o) | byte_at(o + 1) << 8; }
static uint32_t long_at(uint32_t o) { return word_at(o) | word_at(o + 2) << 16; }

// Where the block after this one starts
static uint32_t after(uint32_t o)
{
    uint64_t size;
    if (!zx.tape_is_tzx)
        size = 2 + word_at(o);
    else
    {
        uint32_t p = o + 1;
        switch (byte_at(o))
        {
        case 0x10: size = 4 + word_at(p + 2); break;
        case 0x11: size = 0x12 + (long_at(p + 0x0F) & 0xFFFFFF); break;
        case 0x12: size = 4; break;
        case 0x13: size = 1 + 2 * byte_at(p); break;
        case 0x14: size = 0x0A + (long_at(p + 7) & 0xFFFFFF); break;
        case 0x15: size = 8 + (long_at(p + 5) & 0xFFFFFF); break;
        case 0x20: case 0x23: case 0x24: size = 2; break;
        case 0x21: case 0x30: size = 1 + byte_at(p); break;
        case 0x22: case 0x25: case 0x27: size = 0; break;
        case 0x26: size = 2 + 2 * word_at(p); break;
        case 0x28: case 0x32: size = 2 + word_at(p); break;
        case 0x31: size = 2 + byte_at(p + 1); break;
        case 0x33: size = 1 + 3 * byte_at(p); break;
        case 0x34: size = 8; break;
        case 0x35: size = 0x14 + long_at(p + 0x10); break;
        case 0x40: size = 4 + (long_at(p + 1) & 0xFFFFFF); break;
        case 0x5A: size = 9; break;
        default: size = 4 + (uint64_t)long_at(p); break; // The rule for blocks to come
        }
        size++;
    }
    return o + size < zx.tape_size ? o + size : zx.tape_size;
}

static uint32_t first_block(void) { return zx.tape_is_tzx ? 10 : 0; }

static uint32_t block_away(uint32_t from, int distance) // Jumps and calls count in blocks
{
    int index = 0;
    uint32_t o = first_block();
    while (o < from)
        o = after(o), index++;
    index += distance;
    if (index < 0)
        return zx.tape_size;
    for (o = first_block(); index > 0 && o < zx.tape_size; index--)
        o = after(o);
    return o;
}

static void standard_block(uint32_t data, uint32_t size, uint32_t pause)
{
    T.data = data, T.left = size;
    if (T.left > zx.tape_size - data)
        T.left = data < zx.tape_size ? zx.tape_size - data : 0;
    T.pilot = 2168, T.sync1 = 667, T.sync2 = 735, T.zero = 855, T.one = 1710;
    T.count = byte_at(data) < 128 ? 8063 : 3223;
    T.last_bits = 8, T.pause = pause;
    T.bit = T.half = 0;
    T.stage = PILOT;
}

static void stop(void) { T.playing = 0, zx.in_row = zx.silence = 0; }

// Reads the block at T.next. False: it holds no signal
static bool begin_block(void)
{
    uint32_t o = T.block = T.next, p = o + 1;
    T.next = after(o);
    T.pilot = T.sync1 = T.sync2 = T.pause = 0;
    T.count = T.left = 0;
    T.bit = T.half = 0, T.last_bits = 8;
    if (!zx.tape_is_tzx)
        return standard_block(o + 2, word_at(o), 1000), true;
    switch (byte_at(o))
    {
    case 0x10:
        standard_block(p + 4, word_at(p + 2), word_at(p));
        return true;
    case 0x11:
        T.pilot = word_at(p), T.sync1 = word_at(p + 2), T.sync2 = word_at(p + 4);
        T.zero = word_at(p + 6), T.one = word_at(p + 8), T.count = word_at(p + 10);
        T.last_bits = byte_at(p + 12), T.pause = word_at(p + 13);
        T.left = long_at(p + 15) & 0xFFFFFF, T.data = p + 18;
        T.stage = PILOT;
        return true;
    case 0x12:
        T.pilot = word_at(p), T.count = word_at(p + 2);
        T.stage = PILOT;
        return true;
    case 0x13:
        T.count = byte_at(p), T.data = p + 1;
        T.stage = PULSES;
        return true;
    case 0x14:
        T.zero = word_at(p), T.one = word_at(p + 2), T.last_bits = byte_at(p + 4), T.pause = word_at(p + 5);
        T.left = long_at(p + 7) & 0xFFFFFF, T.data = p + 10;
        T.stage = DATA;
        return true;
    case 0x15:
        T.zero = word_at(p), T.pause = word_at(p + 2), T.last_bits = byte_at(p + 4);
        T.left = long_at(p + 5) & 0xFFFFFF, T.data = p + 8;
        T.stage = DIRECT;
        return true;
    case 0x20:
        T.pause = word_at(p);
        if (!T.pause)
            stop(); // Until a program listens again
        T.stage = PAUSE;
        return true;
    case 0x2A:
        if (zx.c.model == ZX_48K)
            stop();
        return false;
    case 0x2B:
        T.level = byte_at(p + 4) & 1;
        return false;
    case 0x23:
        T.next = block_away(o, (int16_t)word_at(p));
        return false;
    case 0x24:
        T.loop_count = word_at(p), T.loop_block = T.next;
        return false;
    case 0x25:
        if (T.loop_count > 1)
            T.loop_count--, T.next = T.loop_block;
        return false;
    case 0x26:
        T.call_block = o, T.call_index = 0;
        // fallthrough
    case 0x27:
        o = T.call_block;
        if (byte_at(o) != 0x26)
            return false;
        if (T.call_index < word_at(o + 1))
        {
            T.next = block_away(o, (int16_t)word_at(o + 3 + 2 * T.call_index));
            T.call_index++;
        }
        else
            T.next = after(o);
        return false;
    case 0x18: case 0x19:
        zx.tape_problem = byte_at(o) == 0x18 ? "CSW" : "GDB";
        return false;
    default:
        return false;
    }
}

// Sets the level and says for how long. 0: the tape has stopped
static uint32_t next_pulse(void)
{
    for (int guard = 0; guard < 2000 && T.playing; guard++)
    {
        switch (T.stage)
        {
        case BEGIN:
            if (T.next >= zx.tape_size)
                stop();
            else
                begin_block();
            break;
        case PILOT:
            if (T.count)
            {
                T.count--, T.level ^= 1;
                if (T.pilot)
                    return T.pilot;
                break;
            }
            T.stage = SYNC1;
            break;
        case SYNC1:
            T.stage = SYNC2;
            if (T.sync1)
                return T.level ^= 1, T.sync1;
            break;
        case SYNC2:
            T.stage = DATA;
            if (T.sync2)
                return T.level ^= 1, T.sync2;
            break;
        case DATA:
        case DIRECT:
        {
            int bits = T.left == 1 && T.last_bits && T.last_bits < 8 ? T.last_bits : 8;
            if (T.bit >= bits)
                T.bit = 0, T.data++, T.left--;
            if (!T.left)
            {
                T.stage = PAUSE;
                break;
            }
            bool one = (byte_at(T.data) << T.bit) & 0x80;
            if (T.stage == DIRECT)
            {
                T.level = one, T.bit++;
                if (T.zero)
                    return T.zero;
                break;
            }
            T.level ^= 1, T.bit += T.half, T.half ^= 1;
            if (one ? T.one : T.zero)
                return one ? T.one : T.zero;
            break;
        }
        case PAUSE: // One more edge, to end the last bit, then silence
            T.stage = BEGIN;
            if (!T.pause)
                break;
            T.stage = SILENCE, T.level ^= 1;
            return MS;
        case SILENCE:
            T.stage = BEGIN, T.level = 0;
            if (T.pause > 1)
                return (T.pause - 1) * MS;
            break;
        case PULSES:
            if (!T.count)
            {
                T.stage = BEGIN;
                break;
            }
            T.count--, T.level ^= 1, T.data += 2;
            if (word_at(T.data - 2))
                return word_at(T.data - 2);
            break;
        default:
            stop();
        }
    }
    stop();
    return 0;
}

void tape_start(void)
{
    if (!zx.tape_data || T.playing)
        return;
    if (T.stage == BEGIN && T.next >= zx.tape_size) // At its end: a game in parts wants the start again
        zx_tape_rewind();
    T.playing = 1;
    T.edge += zx_now();
    zx.silence = 0;
}

void tape_advance(int now)
{
    while (T.playing && T.edge <= now)
    {
        if (zx.tape_sound)
            zx_audio_catch_up(T.edge);
        uint32_t length = next_pulse();
        T.edge = length ? T.edge + (int32_t)length : 0;
    }
}

// A loader reads the port in a tight loop and counts in B until the level changes. The test is that of the Fuse
// emulator (loader.c): nothing but a loader reads ten times in a row like this.
void tape_heard(int now)
{
    if (!zx.tape_data)
        return;
    int step = (uint8_t)(zx.cpu.r.bc.b.h - zx.last_b);
    bool like = now - zx.last_read < 500 && (step == 1 || step == 255);
    zx.last_read = now, zx.last_b = zx.cpu.r.bc.b.h;
    zx.in_row = !like ? 0 : zx.in_row < 255 ? zx.in_row + 1 : 255;
    if (like)
        zx.polls++;
    if (T.playing)
        tape_advance(now);
    else if (zx.in_row >= 10)
        tape_start();
}

void tape_frame_end(void)
{
    zx.last_read -= zx.frame_cycles;
    if (T.playing)
    {
        tape_advance(zx.frame_cycles);
        T.edge -= T.playing ? zx.frame_cycles : 0;
        // Nobody listens: hold the tape, or the next part has gone by when the program wants it
        zx.silence = zx.polls >= 10 ? 0 : zx.silence + 1;
        if (T.playing && zx.silence > 2)
            stop();
    }
    zx.polls = 0;
}

static bool standard_timing(void)
{
    #define NEAR(v, want) ((v) > (want) * 9 / 10 && (v) < (want) * 11 / 10)
    return T.stage == PILOT && T.left && T.last_bits == 8 && T.count > 256 && NEAR(T.pilot, 2168) &&
           NEAR(T.zero, 855) && NEAR(T.one, 1710);
}

// At the start of the ROM's LD-BYTES, once it has set itself up: A' is the kind of block it wants, IX where to, DE how
// much, the carry of F' set to load and clear to compare. Does what the routine does, in no time
bool tape_trap(void)
{
    z80_regs_t *r = &zx.cpu.r;
    if (!zx.tape_data)
        return false;
    if (T.stage != BEGIN && T.stage != PAUSE && T.stage != SILENCE && !standard_timing())
        return tape_start(), false; // In the middle of something
    if (T.stage != PILOT && T.next >= zx.tape_size)
        zx_tape_rewind();
    bool was_playing = T.playing;
    for (int guard = 0; T.stage != PILOT; guard++)
    {
        T.playing = 1, T.stage = BEGIN;
        if (T.next >= zx.tape_size || guard > 1000)
            return stop(), true; // Nothing there: RET, with the carry clear as after a fault
        if (begin_block() && T.stage != PILOT && T.stage != PAUSE)
            break;
    }
    if (!was_playing)
        T.edge = 0;
    T.playing = 0;
    if (!standard_timing())
        return tape_start(), false;

    const uint8_t *in = zx.tape_data + T.data;
    uint32_t left = T.left < zx.tape_size - T.data ? T.left : zx.tape_size - T.data;
    uint8_t parity = *in, last = *in;
    bool good = *in++ == r->af2.b.h, load = r->af2.b.l & 1;
    left--;
    if (good)
    {
        for (; r->de.w && left; left--, r->de.w--, r->ix.w++)
        {
            uint8_t *page = zx.cpu.wr[r->ix.w >> 14];
            parity ^= last = *in++;
            if (load && page)
                page[r->ix.w & 0x3FFF] = last;
            else if (!load && zx.cpu.rd[r->ix.w >> 14][r->ix.w & 0x3FFF] != last)
            {
                good = false;
                break;
            }
        }
        if (good && (r->de.w || !left))
            good = false;
        else if (good)
            parity ^= last = *in;
    }
    r->hl.b.h = parity, r->hl.b.l = last;
    r->af.b.h = parity;
    r->af.b.l = good && !parity ? 0x93 : 0x00; // CP 1 of a parity of 0 sets the carry
    r->bc.b.h = 0xB0;
    uint16_t sp = r->sp.w;
    r->pc.w = zx.cpu.rd[sp >> 14][sp & 0x3FFF];
    sp++;
    r->pc.w |= zx.cpu.rd[sp >> 14][sp & 0x3FFF] << 8;
    r->sp.w = sp + 1;
    T.stage = BEGIN, T.edge = 0;
    return true;
}

// ---- Outside ----

bool zx_tape_insert(zx_file_t type, uint8_t *data, size_t size)
{
    if ((type != ZX_FILE_TAP && type != ZX_FILE_TZX) || size < (type == ZX_FILE_TZX ? 11 : 3) || size > 0x7FFFFFFF)
        return false;
    free(zx.tape_data);
    zx.tape_data = data, zx.tape_size = size, zx.tape_is_tzx = type == ZX_FILE_TZX;
    zx.tape_problem = NULL;
    zx_tape_rewind();
    return true;
}

void zx_tape_rewind(void)
{
    memset(&T, 0, sizeof(T));
    T.next = first_block();
}

bool zx_tape_inserted(void) { return zx.tape_data != NULL; }
bool zx_tape_playing(void) { return T.playing; }
void zx_set_tape_sound(bool on) { zx.tape_sound = on; }

const char *zx_tape_problem(void)
{
    const char *problem = zx.tape_problem;
    zx.tape_problem = NULL;
    return problem;
}

// Offsets past the end read as zero; only what would never end has to be refused
bool tape_state_ok(tape_t *t)
{
    return t->stage <= DIRECT && t->bit <= 8 && t->half <= 1 && t->level <= 1 && t->playing <= 1 &&
           t->edge > -10000000 && t->edge < 300000000;
}
#undef T
