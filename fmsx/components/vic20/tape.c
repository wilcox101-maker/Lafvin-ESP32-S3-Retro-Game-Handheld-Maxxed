// The cassette recorder: .tap files, pulse by pulse. The KERNAL and every fast loader read them as they read a tape.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <stdlib.h>
#include <string.h>
#include "internal.h"

#define T vic.c.tape
#define HEAD 20 // The file's header: 12 letters, version, machine, television, 0, size

static uint32_t pulse(void) // Cycles of this machine, 0 at the end
{
    if (!vic.tape || T.at >= vic.tape_size)
        return 0;
    const uint8_t *p = vic.tape + T.at;
    uint32_t length = p[0] * 8;
    T.at++;
    if (!p[0])
    {
        length = 256 * 8;
        if (vic.tape[12] >= 1 && T.at + 3 <= vic.tape_size)
            length = p[1] | p[2] << 8 | p[3] << 16, T.at += 3;
    }
    uint32_t clock = vic.tape[13] == 1 ? (vic.tape[14] ? 1022727 : 1108405) : vic.tape[14] ? 1022730 : 985248;
    length = (uint64_t)length * clock_rate() / clock;
    return length ? length : 1;
}

void tape_until(int cycle)
{
    while (T.moving && T.edge <= cycle)
    {
        int at = T.edge;
        uint32_t next = pulse();
        if (!next)
            T.moving = 0;
        T.edge += next;
        via_ca1(&vic.c.via[1], false, at);
        via_ca1(&vic.c.via[1], true, at);
    }
}

void tape_motor(bool on, int cycle)
{
    if (!vic.tape || on == T.moving || (on && T.at >= vic.tape_size))
        return;
    T.edge += on ? cycle : -cycle; // While it stands: what is left of the pulse
    T.moving = on;
}

bool vic_insert_tape(uint8_t *data, size_t size)
{
    if (size <= HEAD || memcmp(data, "C64-TAPE-RAW", 12) || data[12] > 1)
        return false;
    free(vic.tape);
    vic.tape = data, vic.tape_size = size;
    vic_rewind_tape();
    return true;
}

void vic_rewind_tape(void)
{
    T.at = HEAD;
    T.edge = T.moving ? vic.c.now : 0;
}

bool vic_has_tape(void) { return vic.tape != NULL; }
bool vic_tape_running(void) { return T.moving; }
void vic_start_tape(void) { vic.c.starting = 2; }
