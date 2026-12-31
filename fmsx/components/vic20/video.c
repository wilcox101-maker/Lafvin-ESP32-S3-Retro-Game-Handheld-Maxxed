// The 6560 and 6561: picture and sound.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <string.h>
#include "internal.h"

// The colours measured by "Mike" on a PAL machine, as VICE ships them in mike-pal.vpl
const uint8_t vic_colours[16][3] = {
    {0x00, 0x00, 0x00}, {0xFF, 0xFF, 0xFF}, {0xB6, 0x1F, 0x21}, {0x4D, 0xF0, 0xFF}, {0xB4, 0x3F, 0xFF}, {0x44, 0xE2, 0x37},
    {0x1A, 0x34, 0xFF}, {0xDC, 0xD7, 0x1B}, {0xCA, 0x54, 0x00}, {0xE9, 0xB0, 0x72}, {0xE7, 0x92, 0x93}, {0x9A, 0xF7, 0xFD},
    {0xE0, 0x9F, 0xFF}, {0x8F, 0xE4, 0x93}, {0x82, 0x90, 0xFF}, {0xE5, 0xDE, 0x85},
};

#define DELAY 4 // Cycles from the start of the picture's line to its first point
#define V vic.c.video
#define TOP_PAL 48
#define TOP_NTSC 21
#define TOP_TALL 50
enum {ABOVE, SHOWN, BELOW};

void video_frame(void)
{
    vic.drawn = 0;
    vic.area = ABOVE, vic.row = vic.y = 0, vic.pointer = 0, vic.open = 0, vic.blank = true;
    vic.rows = (V.regs[3] >> 1) & 0x3F;
}

// A European machine sends lines 28 to 311 to the television (VICE's visible lines). Shown are the 240 of them that hold
// the usual pictures. A game with more rows of characters, such as Bomb Jack Revisited with 31, gets 256, which the
// display then fits to the screen. The part shown stays still when a game moves its picture up and down.
void video_window(bool restart)
{
    bool pal = vic.c.standard == VIC_PAL;
    bool tall = pal && !restart && ((V.regs[3] >> 1) & 0x3F) * ((V.regs[3] & 1) ? 16 : 8) > VIC_HEIGHT;
    vic.misfit = tall == (vic.height == VIC_TALL) ? 0 : vic.misfit + 1;
    if (!restart && vic.misfit < 10)
        return;
    vic.misfit = 0;
    vic.height = tall ? VIC_TALL : VIC_HEIGHT;
    vic.top = tall ? TOP_TALL : pal ? TOP_PAL : TOP_NTSC;
}

int vic_height(void) { return vic.height; }

static void paint(int line, int cycle, int count, uint8_t colour) // Four points a cycle
{
    int y = line - vic.top, x = (cycle - DELAY) * 4 - vic.left, end = x + count * 4;
    if (y < 0 || y >= vic.height || !vic.pixels)
        return;
    x = x < 0 ? 0 : x, end = end > VIC_WIDTH ? VIC_WIDTH : end;
    if (x < end)
        memset(vic.pixels + y * VIC_WIDTH + x, colour, end - x);
}

// Four points at once: which bytes of a word the bits of half a letter's line fill, first point in the lowest byte
static const uint32_t spread[16] = {
    0x00000000, 0xFF000000, 0x00FF0000, 0xFFFF0000, 0x0000FF00, 0xFF00FF00, 0x00FFFF00, 0xFFFFFF00,
    0x000000FF, 0xFF0000FF, 0x00FF00FF, 0xFFFF00FF, 0x0000FFFF, 0xFF00FFFF, 0x00FFFFFF, 0xFFFFFFFF,
};

static void draw_characters(int line, int cycle, int column, int count)
{
    const uint8_t *r = V.regs, *colours = vic.mem + 0x9400;
    int y = line - vic.top, x = (cycle - DELAY) * 4 - vic.left, height = (r[3] & 1) ? 16 : 8; // x is a multiple of 4
    if (y < 0 || y >= vic.height)
        return;
    unsigned place = (((r[5] & 0xF0) << 6) | ((r[2] & 0x80) << 2)) + vic.pointer + column;
    unsigned letters = ((r[5] & 15) << 10) + (vic.y & (height - 1));
    uint8_t inverse = r[15] & 8 ? 0 : 0xFF;
    uint32_t back = (r[15] >> 4) * 0x01010101u, border = (r[15] & 7) * 0x0101u, extra = (r[14] >> 4) * 0x0101u;
    uint32_t *out = (uint32_t *)(vic.pixels + y * VIC_WIDTH) + x / 4;
    for (; count; count--, place++, x += 8, out += 2)
    {
        uint8_t colour = colours[place & 0x3FF] & 15;
        unsigned a = letters + vic.seen[(place >> 10) & 15][place & 0x3FF] * height;
        uint8_t bits = vic.seen[(a >> 10) & 15][a & 0x3FF];
        uint32_t left, right;
        if (colour & 8)
        {
            const uint32_t four[4] = {back & 0xFFFF, border, (colour & 7) * 0x0101u, extra};
            left = four[bits >> 6] | four[(bits >> 4) & 3] << 16, right = four[(bits >> 2) & 3] | four[bits & 3] << 16;
        }
        else
        {
            uint32_t change = back ^ colour * 0x01010101u; // Turns the paper's colour into the ink's
            bits ^= inverse;
            left = back ^ (change & spread[bits >> 4]), right = back ^ (change & spread[bits & 15]);
        }
        if (x >= 0 && x < VIC_WIDTH)
            out[0] = left;
        if (x >= -4 && x < VIC_WIDTH - 4)
            out[1] = right;
    }
}

// Draws what the beam has passed up to this cycle, with the registers as they are. Called before one changes and at
// the end of each line. The order of things follows VICE's vic-cycle.c.
void video_until(int cycle)
{
    if (!vic.pixels)
        return;
    while (vic.drawn < cycle)
    {
        int line = vic.drawn / vic.line_cycles, start = line * vic.line_cycles, at = vic.drawn - start;
        int end = cycle - start < vic.line_cycles ? cycle - start : vic.line_cycles;
        if (at == 0)
        {
            int height = (V.regs[3] & 1) ? 16 : 8;
            if (vic.area == SHOWN && line > 0)
            {
                vic.y++;
                if (vic.y == height || vic.y == 2 * height)
                {
                    vic.y = 0;
                    vic.pointer += vic.blank ? 0 : vic.columns;
                    if (++vic.row == vic.rows)
                        vic.area = BELOW;
                }
            }
            vic.open = 0, vic.blank = true;
            vic.columns = V.regs[2] & 0x7F;
            if (vic.columns > 32)
                vic.columns = 32;
        }
        if (vic.area == ABOVE && V.regs[1] == line >> 1)
            vic.area = vic.rows ? SHOWN : BELOW, vic.y = 0;

        uint8_t border = V.regs[15] & 7;
        while (at < end)
        {
            int origin = V.regs[0] & 0x7F;
            if (!vic.open)
            {
                int stop = vic.area == SHOWN && origin >= at && origin < end ? origin : end;
                if (stop > at)
                    paint(line, at, stop - at, border), at = stop;
                if (at < end) // Here the picture opens
                    vic.open = 1, vic.fetch_from = at + DELAY, vic.column = 0;
            }
            else if (at < vic.fetch_from)
            {
                int stop = vic.fetch_from < end ? vic.fetch_from : end;
                paint(line, at, stop - at, border), at = stop;
            }
            else if (vic.column < vic.columns)
            {
                // A character takes two cycles and is drawn with its first
                bool half = (at - vic.fetch_from) & 1;
                int count = (end - at) / 2;
                if (half)
                    vic.column++, at++;
                else if (count == 0)
                    draw_characters(line, at, vic.column, 1), at++;
                else
                {
                    if (count > vic.columns - vic.column)
                        count = vic.columns - vic.column;
                    draw_characters(line, at, vic.column, count);
                    vic.column += count, at += count * 2;
                }
                vic.blank = false;
            }
            else
                paint(line, at, end - at, border), at = end;
        }
        vic.drawn = start + at;
    }
}

// ---- Sound ----

// How the four voices, each on or off, and the volume add up is not a straight line. The points between these are from
// VICE's measured table (vic20sound.c): the place is (voices x 7 + 1) x volume
void sound_init(void)
{
    static const int16_t place[] = {0, 15, 45, 75, 120, 180, 255, 435}, volt[] = {0, 3189, 7810, 12285, 19400, 25200, 27700, 29491};
    for (int i = 0, k = 0; i < 436; i++)
    {
        if (i > place[k + 1])
            k++;
        vic.volts[i] = volt[k] + (volt[k + 1] - volt[k]) * (i - place[k]) / (place[k + 1] - place[k]);
    }
}

static void voice_step(int n) // An eight bit ring that turns its last bit over: a square wave while the voice is on
{
    bool on = V.regs[10 + n] & 0x80;
    int period = ~V.regs[10 + n] & 127;
    V.left[n] += (period ? period : 128) << (4 - n);
    bool turn = true;
    if (n == 3) // The noise voice turns only when a random bit goes up
    {
        unsigned r = V.noise;
        turn = (r & 1) && !V.noise_before;
        V.noise_before = r & 1;
        unsigned next = ((r >> 3) ^ (r >> 12) ^ (r >> 14) ^ (r >> 15) ^ 1) & 1;
        V.noise = r << 1 | !(next && on);
    }
    if (turn)
        V.shift[n] = V.shift[n] << 1 | (on && !(V.shift[n] & 0x80));
    V.out[n] = V.shift[n] & 1 && (n < 3 || on);
}

void sound_until(int cycle)
{
    int todo = cycle - vic.heard, clock = clock_rate();
    if (todo <= 0)
        return;
    vic.heard = cycle;
    while (todo > 0)
    {
        int need = (clock - vic.fraction + vic.rate - 1) / vic.rate, n = need < todo ? need : todo;
        for (int v = 0; v < 4; v++)
        {
            int rest = n;
            while (V.left[v] <= rest)
            {
                int run = V.left[v];
                vic.sum += V.out[v] * run, rest -= run, V.left[v] = 0;
                voice_step(v);
            }
            vic.sum += V.out[v] * rest, V.left[v] -= rest;
        }
        vic.weight += n, vic.fraction += n * vic.rate, todo -= n;
        if (vic.fraction < (uint32_t)clock)
            continue;
        vic.fraction -= clock;
        int level = vic.volts[(vic.sum * 7 / (int)vic.weight + 1) * (V.regs[14] & 15)] << 12;
        vic.sum = vic.weight = 0;
        // Two filters stand behind the chip: 0.1 ms and 1 ms
        V.low += (int64_t)(level - V.low) * 10000 / (vic.rate + 10000);
        V.high += (int64_t)(V.low - V.high) * 1000 / (vic.rate + 1000);
        if (vic.mixed < vic.mix_max)
            vic.mix[vic.mixed++] = (V.low - V.high) >> 12;
    }
}

int vic_audio(int16_t *out, int max)
{
    int count = vic.mixed < max ? vic.mixed : max;
    memcpy(out, vic.mix, count * sizeof(*out));
    vic.mixed -= count;
    memmove(vic.mix, vic.mix + count, vic.mixed * sizeof(*vic.mix));
    return count;
}
